# 架构与实现

引擎核心（位棋盘、评估、搜索、置换表）由作者实现并决策，AI 辅助诊断与等价性验证。界面相关内容全部在 [UI/](UI/README.md)（界面代码实现与实测由 AI 辅助），本文只讲引擎与分层。

## 1. 位棋盘

```
board[色][行]   // ui64 board[2][15]，每行低 15 位有效
```

一行 15 格正好放进一个 64 位字，取子、落子、删除、找空格全是单次位运算。候选点生成时「只留空格」是一次按位取反与或运算，不逐格判断。

## 2. 增量维护的六组缓存

六组都在 engine/ai_global.hpp 的 _ai_ 命名空间里（core/GLOBAL.hpp 只留位棋盘和走子，不沾评估）；落子/撤销时的增量维护与撤销栈集中在 engine/incr.hpp：

| 数组 | 维度 | 含义 |
|---|---|---|
| point_levels | [225][4] | 每个已有子在 4 个方向上的棋型等级 |
| empty_levels | [2][225][4] | 每个空点假想落黑/白后各方向的等级 |
| point_val | [225] | point_levels 查组合分表的结果 |
| empty_val | [2][225] | empty_levels 查组合分表的结果 |
| board_val | [3] | 双方总分，即 Σ point_val |
| sum_empty | [2] | 双方空点分总和，即 Σ empty_val，供 QS 叶值使用 |

空点分两套的原因：同一个空点，黑落和白落的意义不同，等级与组合分也不同。这让胜负判断能直接读 empty_val[me][place] ≥ S_5。

线型另按「整条线」存储（engine/eval.hpp）：`g_line[2][SIZE*6-2]` 为两方视角的 2bit 位字，每格 2bit、线首 4 格守卫；`g_line_pos[4][225]` 给出每个点在 4 条线上的线号与位置。落子/删子只改 4 条线，落子的 ±4 邻域内点由其 17 格线窗查判型表，一次循环同时更新两色；`sum_empty` 随空点值变化在同一次循环里加减维护。

另有一组威胁位图（`engine/threat_bmp.hpp`）：把 `empty_val` 按 `tbmp_mask` 映射到 4 类威胁（`TK_4` 冲四 / `TK_O3O3` 双活三含冲四活三 / `TK_O4` 活四双四 / `TK_5` 成五），按行存两色 2bit 位图 `g_tbmp[4][15]`，同时维护计数 `g_tcnt[2][4]`。落子 `tbmp_del` 清位、空点值变化 `tbmp_fix` 按位差同步计数，`root()` 入口 `tbmp_rebuild` 全量重建。候选生成与搜索直接读 `g_tcnt[me][t]` 和 `g_tbmp`，判有无与计数都是 O(1)，不再逐行扫位图。

## 3. 撤销栈

搜索树里「落子—递归—撤销」反复执行，各步开销必须对称。当前采用**条件压栈**：do_move 不再预先压入周围点，改由 update_line 在方向等级 `nl` 真的变化时把旧值压进 UndoRec 栈（落子点 `p == 0` 由 undo_move 单独重置，不压栈）；undo_move 逆序弹栈还原，回溯时无需重算窗口。

```
UndoRec{ v, x, y, d, kind, lv }
UNDO_DEPTH = MAX_DEPTH * 2 + 7 = 161 层（含 QS 的绝对 ply 上限）
UNDO_MAX   = 161 × 64 = 10304 条
```

UndoRec 与栈定义都放在 engine/incr.hpp；undo_base[undo_depth] 记录每层进入时的栈顶，undo_move 只弹到该位置，保证层间不串。

## 4. 局面评估

### 4.1 9 格线窗判型表

每个点的方向等级 = 以该点为中心的 9 格线窗查表结果，中心格恒按己方算，其余 8 格各 2 位（0 空 / 1 己 / 2 敌或界外），跳过去中心后拼成 16 位下标（`line_idx`）。

`g_enlevel` 是 65536 项（64 KB）的运行期表，表值由 `EnlevelSolver` 递归按窗口内「成五点个数」分类得到并 memo 缓存：≥2 个成五点判活四，1 个判冲四，其余按活四/冲四/活三/眠三/活二逐层降级。

运行期建表只做一次，不是 constexpr（会超编译器 constexpr 步数上限），对搜索零开销。判型表与组合分表在 `engine/eval.hpp`；初始化函数 `eval_board` / `tbmp_rebuild` / `hash_board` 集中在 `engine/ai_init.hpp`。

等级序：

```
LV_NONE → LV_JJO2 → LV_JO2 → LV_CO2 → LV_S3 → LV_JO3 → LV_CO3 → LV_S4 → LV_O4 → LV_5
```

四个方向的等级组成 4 元组，查 g_combo（10000 项编译期表）得到该点总分，能识别双活三、四三等组合。

### 4.2 权重常量

engine/ai_def.hpp 里 19 个组合分常量按棋型强弱排开：

| 棋型 | 值 | 棋型 | 值 |
|---|---:|---|---:|
| S_5 | 77,777,777,777 | S_O3S3 | 37,777 |
| S_O4 / S_S4S4 | 7,777,777,777 | S_O3O2 | 17,777 |
| S_S4O3 | 77,777,777 | S_CO3 | 17,777 |
| S_O3O3 | 7,777,777 | S_JO3 | 12,777 |
| S_S4S3 | 1,777,777 | S_S3S3 | 1,777 |
| S_S4O2 | 777,777 | S_S3O2 | 1,277 |
| S_S4 | 177,777 | S_S3 | 777 |
| | | S_O2O2 | 177 |
| | | S_CO2 | 37 |
| | | S_JO2 | 17 |
| | | S_JJO2 | 7 |

候选排序按整数权重 `empty_val[me] + empty_val[me^1] - (empty_val[me^1] >> 3)`（我方 1.0 / 对方 7/8）：同一落点，我方成型价值略高于破坏对方。QS 叶值用对方 9/8 加权并加空点潜力 1/4，见 §5.1。

## 5. 搜索

### 5.1 Negamax + PVS

```
n = gen_moves(me, depth + ui8log2(depth), list)
if (n <= 0) { return board_val[me] - board_val[me^1]; }
```

根搜索在 root.hpp 的 root()（迭代加深 + 根节点胜负早返 + 根层表手优先），递归在 search.hpp 的 negamax()：gen_moves 后走 put_first（查置换表表手），主循环用 search_move()（拆出的单手法：PVS 空窗、LMR 减深、落子/撤销、更新最优）。第一手全窗口，之后零窗口试探，超出再补搜。

超时与取消：`engine/tick.hpp` 的 `tick()` 在 negamax 与 qs_score 内按访问次数做统一检查，每 1024 次查真实时钟与 `g_abort`（TIME_CHECK = 1023），每 1048576 次配合 UI 快照握手（UI_CHECK = 1048575），命中超时后按静态估值返回；被打断的这层不完整，**不写置换表**，避免污染下一轮迭代。

Node 只保留 best / alpha / beta / tt / list，pvs、cut、bigger 改由函数参数传递；node 数组按 `depth` 下标（空窗/减深用 `node[sd]`，全窗全深重搜用 `node[cd]`），不再带 ply。QS 在 engine/qs.hpp 的 `qs_score(QS_Node&, ui8 me, ui8 d)`：按剩余 qs 深度 d 递归，`d == 0` 返回 `board_val[me] - (board_val[me^1] + (board_val[me^1] >> 3)) + ((sum_empty[me] - sum_empty[me^1]) >> 2)`，只沿威胁位图延伸并带 stand-pat。

### 5.2 迭代加深

```
for (d = 2; d <= MAX_DEPTH; d += 2)
```

只搜偶数深度——奇数层几乎全是「我方落子」节点，收益低代价高。时间到即中断，保留上一轮完整结果。

### 5.3 Zobrist 置换表

| 项 | 实现 |
|---|---|
| 键 | 每个 (色, 格) 一个 64 位随机数，g_key 随落子异或 |
| 结构 | 4 路 bucket：1<<21 条目分成 1<<19 个 bucket × 4 槽 |
| 条目 | TTEntry{ key, score, mx, my, gen(ui16), depth(ui8), flag } |
| 查找 | tt_probe 扫 bucket 4 槽找同 key |
| 写入 | tt_store 空槽直写、同 key 不覆盖更深的、都满按 gen 代际换最旧的（同代换 depth 较浅的） |

置换表跨手保留（`g_clear_tt_each_move = false`），加窄 QS 后同一步分数更可比。`ai_init()` 开头先 `timer_start(g_think_ms)`，故置换表清理（当前不执行）、局面初始化与根节点候选生成都计入搜索预算；九格判型表 `g_enlevel` 在静态初始化阶段只建一次，不计入单步预算。清与不清的对照见 [history/03-match-data.md](history/03-match-data.md) §1。

### 5.4 候选生成与排序

行掩码圈出「距已有子列差 ≤2 且行差 ≤2」的点：每行先算本行所有子的 ±2 列掩码，再 OR 到上下 5 行。

按落点分数用单趟插入排序维护 top-limit：小 limit 下每次位移只有个位数元素、L1 命中，比选择排序和分治都快（实验数据见 02-optimizations.md）。行掩码圈点、胜负与威胁早返都直接读 `g_tbmp` / `g_tcnt`。

当前口径：根节点候选池一次生成到 MAX_DEPTH，每层迭代取 d + ui8log2(d) 手；子节点取 depth + ui8log2(depth)。

## 6. 分层

```
src/main_game.cpp            唯一编译单元
src/core/    TYPE.hpp  DEF.hpp  GLOBAL.hpp
src/engine/  AI_OPEN.hpp  root.hpp  ai_def.hpp  ai_global.hpp  ai_init.hpp
             eval.hpp  incr.hpp  threat_bmp.hpp  gen_moves.hpp  hash.hpp  tt.hpp
             tick.hpp  search.hpp  qs.hpp
src/ui/      UI_OPEN.hpp  FONT_EMBED.hpp  gui.hpp  ui.hpp  layout.hpp  art.hpp
             ui_type.hpp  ui_def.hpp  ui_global.hpp  font.hpp  event.hpp
             icon.hpp  icon_data.hpp  font_data.hpp(生成)
tools/       构建工具与图标资源
platform/web/       api.cpp（WASM 入口）+ 模板 + 产物
platform/android/   套壳工程
platform/build/     构建中间目录（忽略）
```

命名空间按「谁用」分四层：

| 命名空间 | 用途 |
|---|---|
| _app_ | 只有主程序用（AI_OPEN.hpp / UI_OPEN.hpp 的转发壳） |
| _ui_ | 只有界面用 |
| _ai_ | 只有引擎用 |
| core | 主程序 / AI / UI 任意两方共用（TYPE / DEF / GLOBAL，无命名空间） |

AI_OPEN.hpp 和 UI_OPEN.hpp 只放 _app_ 命名空间的转发函数，主程序只调用这些壳，不直接碰 _ui:: / _ai::。条件编译、字体内嵌、窗口/DPI 初始化全收在 UI_OPEN.hpp，main_game.cpp 里一个条件编译都没有。

include 一律从 src/ 写起（如 engine/search.hpp、ui/gui.hpp），编译时 include 根是 src。

共享状态：棋盘与走子操作放 core/GLOBAL.hpp；g_think_ms 由界面滑条写、引擎读；g_last_depth/score/ms 由引擎写、界面读；g_ai_busy、g_abort、g_search_active 与 g_ui_req/ack/done 是主线程与搜索线程之间的原子量。这些都放全局，所以 ui/ui.hpp 不 include 任何 engine/ 头。

界面层与引擎层解耦：main_game.cpp 只用位操作棋盘，不碰任何评估缓存。缓存的唯一同步点是 root() 入口的 eval_board() + hash_board() + tbmp_rebuild()（都在 ai_init.hpp）。check_win 特意写成扫描版（不读 empty_val），网页入口也能复用。

界面细节（版面、缩放、DPI、网格线/星位）见 [UI/](UI/README.md)。
