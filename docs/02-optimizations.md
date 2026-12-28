# 当前优化实现

只描述现行方案。历次对局与实验结论见 [history/03-match-data.md](history/03-match-data.md)，历史性能实测见 [history/05-perf-data.md](history/05-perf-data.md)，修复记录见 [history/02-fixes.md](history/02-fixes.md)。

## 1. 候选生成与排序

- 行掩码圈出「距已有子列差 ≤2 且行差 ≤2」的点，再按位与清掉已占格，不逐格判断。
- 按落点分数用单趟插入排序维护 top-limit：小 limit 下位移只有个位数元素、连续地址、L1 命中。
- 落点分数 `empty_val[me] + empty_val[me^1] - (empty_val[me^1] >> 3)`（整数权重 1.0 / 7/8），我方成型价值略高于破坏对方。
- 胜负与威胁早返直接读 `g_tbmp` / `g_tcnt`：`g_tcnt[me][TK_5]` 判成五、`g_tcnt[me^1][TK_5] >= 2` 判双五必败、`g_tcnt[me][TK_O4]` 判活四等，均为 O(1)。
- 当前口径：根节点候选池一次生成到 `MAX_DEPTH`，每轮取 `d + ui8log2(d)` 手；子节点取 `depth + ui8log2(depth)`。

## 2. 增量评估与威胁计数

- `engine/eval.hpp` 用 `g_line[2][88]` 按线整条存 2bit 线窗，`g_line_pos[4][225]` 定位；`engine/incr.hpp` 的 `update_line` 对一条线一次扫出两套 17 格窗口，内点查 9 格线窗判型表与 `g_combo`，一次循环同时更新两色，并同步加减 `sum_empty[2]`（空点分总和，供 QS 叶值用）。
- `engine/threat_bmp.hpp` 把 `empty_val` 按 `tbmp_mask` 映射到 4 类威胁（`TK_4` / `TK_O3O3` / `TK_O4` / `TK_5`），行位图 `g_tbmp[4][15]` 与计数 `g_tcnt[2][4]` 同步维护：`tbmp_del` 清位前减计数、`tbmp_fix` 按旧/新掩码差加减、`tbmp_rebuild` 全量重建。外部直接用 `g_tcnt` 判有无与计数，不再逐行扫位图。
- 局面初始化只在 `root()` 入口执行：`eval_board()` + `hash_board()` + `tbmp_rebuild()`，都在 `engine/ai_init.hpp`。

## 3. 条件压栈

`do_move` 不预压周围点，由 `update_line` 在方向等级 `nl` 真的变化时把旧值压进 `UndoRec` 栈（落子点 `p == 0` 由 `undo_move` 单独重置、不压栈）；`undo_move` 弹栈还原，回溯无需重算窗口。`UndoRec` 与栈定义都在 `engine/incr.hpp`，`UNDO_DEPTH = MAX_DEPTH * 2 + 7 = 161`，`UNDO_MAX = 10304`。

## 4. 查表与小优化

- `engine/eval.hpp` 中 `g_enlevel` 为 65536 项运行期表（64 KB，由 `EnlevelSolver` 递归按成五点个数分类并 memo 缓存），`g_combo` 为 10000 项编译期表；运行期建表避免超编译器 constexpr 步数上限，一次约 0.2 ms、搜索零开销。
- `update_line` 与 `line_level` 的窗口数组用 `static` 省栈分配；`gen_cand` 的 `cand` 数组因用 `|=` 累积，不能用 `static`。

## 5. 搜索与置换表要点

- `qs_score(QS_Node&, ui8 me, ui8 d)` 按剩余深度递归、`d == 0` 返回静态加权分差，只沿威胁位图延伸并带 stand-pat。
- `negamax(Node&, ui8 me, ui8 depth)` 用 PVS 空窗 + LMR 减深（`depth >= 3 && i >= 3 && !g_tcnt[me][TK_4]`），`node` 数组按深度下标：`node[sd]` 用于减深/空窗，`node[cd]` 用于全窗全深重搜。
- 4 路 bucket 置换表（`1<<21` 条目 / `1<<19` bucket × 4），`tt_store` 按 `gen` 代际淘汰最旧（同代换深度较浅），超时层不写表。
