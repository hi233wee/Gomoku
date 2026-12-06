# 五子棋 AI —— 课程设计实验报告

15×15 无禁手棋盘，SFML 图形界面，C++20。全部代码为 header-only，唯一编译单元是 `main_game.cpp`。

## 摘要

本程序实现了一个 15×15 五子棋 AI。棋盘用**每行一个 64 位字的位棋盘**表示；局面评估按 4 个方向、11 格窗口查表得到棋型等级，再查组合分表；搜索采用 **Negamax + PVS + 迭代加深 + Zobrist 置换表**，候选点由 5 格模板掩码圈出后按落点分数排序取前 `limit` 手。

在不做任何并行的情况下，单步 777 ms 预算内稳定搜索到 **12 层**（6 个局面的自对弈测试，固定深度 12 共 412,640 个搜索节点耗时 471.6 ms）。性能分析显示**评估增量的更新（`update_point`）占 58%**，是当前最主要的瓶颈。

## 1. 实验环境

| 项 | 值 |
|---|---|
| CPU | Intel Core i7-14650HX（16 核 24 线程） |
| 内存 | 16 GB |
| 系统 | Windows 11 26100（x64） |
| 编译器 | MSVC 19.52（Visual Studio 2026），C++20 |
| 图形库 | SFML 3.1.0（x64，`D:\Program Files\SFML-3.1.0`） |
| 构建 | `Gomoku.vcxproj`（VS 工程）或 `CMakeLists.txt`（CMake ≥ 3.21） |
| 产物 | `dist/win-x64/`（exe 205 KB + 3 个 SFML 3.1.0 DLL + 字体 11.8 MB）、`dist/win-x86/`（exe 203 KB + x86 DLL）、`web/Gomoku-Web.html`（153 KB 单文件，WASM 内联） |

## 2. 数据结构

### 2.1 位棋盘

```cpp
ui64 board[2][SIZE];      // board[色][行]，每行低 15 位有效
```

一行 15 格正好放进一个 64 位字，取子/落子都是单次位运算：

```cpp
inline ui8 bit_at(i16 x, i16 y) { ui64 m = 1ull << x; ... }   // 两行掩码相减判色
inline void bit_put(i16 x, i16 y, ui8 c) { board[c][y] |= 1ull << x; }
inline void bit_del(i16 x, i16 y) { board[0][y] &= ~(1ull << x); board[1][y] &= ~(1ull << x); }
```

候选点生成时"只留空格"是一次 `~(board[0][y] | board[1][y])`，而不是逐格判断。

### 2.2 增量维护的缓存

位棋盘（`board[2][15]`）之外，评估相关的增量状态是这五组数组：

| 数组 | 维度 | 含义 |
|---|---|---|
| `point_levels` | `[225][4]` | 每个**已有子**的点在某方向上的棋型等级 |
| `empty_levels` | `[2][225][4]` | 每个**空点**假想落黑/白后在某方向上的等级 |
| `point_val` | `[225]` | `point_levels` 查组合分的结果 |
| `empty_val` | `[2][225]` | `empty_levels` 查组合分的结果 |
| `board_val` | `[2]` | 双方总分，即 `Σ point_val` |

落一个子只需重算它 4 条线上 ±4 范围内的点，不必全盘重扫。这就是"增量维护"的全部内容。

### 2.3 撤销栈

`do_move` 在改动任何缓存之前，先把将被覆盖的旧值压进 `UndoRec` 栈；`undo_move` 逆序弹栈还原。因此搜索树里"落子—递归—撤销"三步的开销是**对称**的，不需要在回溯时重算窗口。

```cpp
struct UndoRec { ui16 place; ui8 d, kind; Level lv; i64 v; };
constexpr ui16 UNDO_MAX = AI_DEPTH * 64;   // 77 × 64 = 4928
```

`undo_base[depth]` 记录每层进入时的栈顶，`undo_move` 只弹到该位置，保证层间不串。

## 3. 局面评估

### 3.1 棋型等级

沿每个方向取以目标点为中心的 **11 格窗口**（自身 + 左右各 5 格），把"该色 / 对方 / 空"编码成 2 位一格共 22 位，直接索引查表得到等级：

```
LV_NONE → LV_JJO2 → LV_JO2 → LV_CO2 → LV_S3 → LV_JO3 → LV_CO3 → LV_S4 → LV_O4 → LV_5
```

四个方向的等级组成 4 元组，再查 `combo_score` 得到该点的总分（考虑双活三、四三等组合），这就是 `point_val` / `empty_val`。

### 3.2 双方视角的分工

- **已有子**的点：等级是客观的，一份 `point_levels` 供双方共用；
- **空点**：同一空点对黑、白两方意义不同，因此 `empty_levels` 分两套，`empty_val[0]` / `empty_val[1]` 分别计算。

这也解释了为什么 `AI_check_win` 能直接读 `empty_val[me][place] >= S_5` 判胜——它本来就是"我落这里能不能成五"。

### 3.3 权重常量

`DEF.hpp` 里 19 个常量，按棋型强弱排开：

| 棋型 | 值 | 棋型 | 值 |
|---|---:|---|---:|
| `S_5` | 77,777,777,777 | `S_O3S3` | 37,777 |
| `S_O4` / `S_S4S4` | 7,777,777,777 | `S_O3O2` | 17,777 |
| `S_S4O3` | 77,777,777 | `S_CO3` | 17,777 |
| `S_O3O3` | 7,777,777 | `S_JO3` | 12,777 |
| `S_S4S3` | 1,777,777 | `S_S3S3` | 1,777 |
| `S_S4O2` | 777,777 | `S_S3O2` | 1,277 |
| `S_S4` | 177,777 | `S_S3` | 777 |
|  |  | `S_O2O2` | 177 |
|  |  | `S_CO2` | 37 |
|  |  | `S_JO2` | 17 |
|  |  | `S_JJO2` | 7 |

排序用 `Mine_W = 1.0`、`Opp_W = 0.9`：同一落点，我方成型的价值略高于破坏对方成型。

## 4. 搜索

### 4.1 Negamax + PVS

```cpp
i16 n = gen_moves(nd.me, nd.depth + 2, nd.list);
if (n <= 0) { return board_val[nd.me] - board_val[nd.me ^ 1]; }
```

根节点先 `AI_check_win` 检查"一手成五"，命中直接返回；其余手依次 `do_move` → 递归 → `undo_move`。第一手用全窗口，之后用零窗口试探，失败再补搜（PVS）。

`negamax` 结尾有 `if (!intime()) { return nd.best.score; }`：超时就直接返回当前最好分，**不写置换表**——因为这一层是被打断的不完整搜索，存进去会污染下次迭代。

搜索参数封装在 `Node` 结构体里（`alpha` / `beta` / `tt` / `list` / `bigger` / `pvs` / `cut`），随递归层往下传，避免十几个形参来回搬。

### 4.2 迭代加深

```cpp
for (ui8 d = 2; d <= AI_DEPTH; d += 2)
```

只搜偶数深度。奇数深度在五子棋里几乎全是"我方落子"节点，收益低而代价高。时间到（`intime()` 为假）即中断，用上一轮的完整结果。

### 4.3 Zobrist 置换表

- 每个 `(色, 格)` 一个 64 位随机数，`g_key` 随落子异或；
- 表按 `key & mask` 直接寻址，条目存 `深度 / 分数 / 最佳手 / 边界类型`；
- 只覆盖不比自己更深的条目。

**每步开头清表**（`tt_clear`）。实测稳态耗时 **0.16 ms**，占 777 ms 预算的 0.02%。清表的原因是：根节点每个候选手的分数，一部分来自上一步遗留的深条目、一部分来自本步的新搜索，`tmpv` 拿这两种数比大小不是同一把尺子；清表后同一步内所有分数都来自同一轮迭代，比较才自洽。

早期 60 局对照（固定 (7,7) 开局、777 ms）：每步清表 18:10，跨步保留 15:12。但后续多次复测发现**清和不清有时好有时坏**，差异始终落在噪声内，不能断言清表更优。当前代码保留清表（`AI.hpp:54` 注释）。

### 4.4 候选生成与排序

只用 **5 格模板掩码**圈出"离已有子足够近"的点：

```cpp
gen_cand(cand);                                   // 每行一个 ui64 位图
ui64 bits = cand[y] & ~(board[0][y] | board[1][y]);   // 只留空格
```

然后按落点分数插入维护 top-`limit`（`limit` 根节点 17，深层为 `depth + 2`）。

## 5. 性能分析

### 5.1 搜索速度

6 个局面的自对弈测试，22～42 子，固定深度：

| 深度 | 耗时 | `gen_moves` 调用次数 | 平均每节点 |
|---|---:|---:|---:|
| 12 | **471.6 ms** | 412,640 | 1.14 µs |
| 14 | **1787 ms** | 未统计 | 未统计 |

每节点约 5,527 个 TSC 周期。777 ms 的预算是深度 12 有余、深度 14 不足。

### 5.2 热点分布

深度 12，`__rdtsc` 打点：

| 段 | 周期/节点 | 占比 |
|---|---:|---:|
| `gen_moves` | 1,403 | 25.4% |
| `do_move` | 3,669 | **66.4%** |
| └ 快照压栈 | 448 | 8.1% |
| └ 落子 + Zobrist | 27 | 0.5% |
| └ **`update_point`** | **3,196** | **57.8%** |
| `undo_move` | 416 | 7.5% |

每步固定开销可以忽略：`tt_clear` 稳态 0.16 ms、`eval_board + hash_board` 23 µs。

### 5.3 候选生成的实现选择

当前用 **5 格模板掩码 + 插入排序维护 top-`limit`**（`gen_moves.hpp`）。插入排序在这里占优的原因是：真实节点 `limit = depth + 2` 集中在 3～6，每次新点的位移只有 1～3 个元素，连续地址、`movups` 一条指令就能搬；而 `nth_element` / quickselect 要跑完整趟划分，双向链表要付指针追逐，最小堆要付 `log limit` 加全部弹出，按 `limit` 模板特化则撑爆 I-cache。

跳零分（`if (!mine && !opp) continue`）在选择排序下有用，但在插入排序下反而慢 4～6%：零分点被一次比较就挡住了，省不下什么，多一个分支纯亏。

### 5.4 其他做过但无收益的改动

| 改动 | 结果 |
|---|---|
| `Node.list` 225 → 81 项 | −3%（签名改指针后编译器认为可能与 `score[]` 别名） |
| 栈上 `score[225]` → `score[81]` | −2.5%（栈和缓存不是瓶颈） |
| 掩码候选加 `if (!mine && !opp) continue` 省乘法 | −2%（掩码里几乎不存在零分点） |
| `combo_score` 只在等级真变了才重算 | **−8.7%**（存 `old` 值再比较，比省下的查表还贵） |

规律很清楚：**这套代码在 MSVC 下已经优化到位，任何"手动指示编译器"的写法都在帮倒忙。**

## 6. 工程实现

### 6.1 文件结构

头文件按职责分三个子目录，include 统一从项目根写起（如 `engine/search.hpp`）：

| 目录 | 文件 | 职责 |
|---|---|---|
| `core/` | `TYPE.hpp` / `DEF.hpp` | 整型别名、棋盘尺寸、搜索参数、19 个权重常量 |
| | `GLOBAL.hpp` | 位棋盘、方向表、五组缓存数组、`check_win` / `AI_check_win` |
| `engine/` | `point_score.hpp` | 11 格窗口 → 棋型等级查表 |
| | `board_score.hpp` | `update_line` / `update_point` / `eval_board` / `eval_empty` |
| | `gen_moves.hpp` | 5 格模板掩码 + 插入排序维护 top-`limit` |
| | `hash.hpp` / `tt.hpp` | Zobrist 与置换表 |
| | `try_move.hpp` | `do_move` / `undo_move` 与撤销栈 |
| | `time.hpp` | 限时（每 1024 个节点查一次时钟） |
| | `search.hpp` | `Node` 参数结构、`negamax`、`search_move`、`put_first` |
| | `AI.hpp` | 根节点：开表、迭代加深、取最佳手 |
| `ui/` | `GUI.hpp` / `TEXT.hpp` / `WINDOW.hpp` | SFML 渲染 |
| | `EVENT.hpp` | 交互访问函数：`poll_ui()` / `poll_hover()`，返回 `UIEvent` |
| 顶层 | `main_game.cpp` | 事件消费、落子/撤销/让 AI 走 |

界面：格子 38 px、棋盘 7 + 14×38 像素、右侧 77 px 功能栏三个按钮（重置 / 撤销 / 让 AI 走），棋子用 `CircleShape`，线条用 `Vertex` 一次画完。

### 6.2 界面与引擎的分离

`main_game.cpp` 只用 `bit_put` / `bit_del` / `bit_at` / `check_win` 四个接口操作棋盘，**不碰任何评估缓存**。缓存的唯一同步点是 `AI()` 入口：

```cpp
eval_board();
hash_board();
```

这样人类落子、撤销都不需要维护增量状态，也不会因为"撤销只删了子、没回滚缓存"而污染后续搜索。`check_win` 特意写成扫描版（不读 `empty_val`），就是为了让界面层不依赖 AI 的缓存。

交互也单独封了一层：`ui/EVENT.hpp` 用 `UIEvent` 结构体（`type` + 棋盘格坐标 `x/y`）存事件，两个访问函数 `poll_ui()`（事件：下子 / 重置 / 撤销 / AI / 关窗）和 `poll_hover()`（每帧悬停预览）把 SFML 的 `pollEvent` / `getPosition` / 坐标换算全包住。`main_game.cpp` 只消费事件、不直接碰 SFML 交互接口，人类落子和 AI 落子共用 `play(x, y)`。

### 6.3 构建

```powershell
# 方式一：Visual Studio 打开 Gomoku.slnx，Ctrl+Shift+B
# 方式二：CMake
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
```

CMake 会在构建后自动把 SFML 的 DLL 和 `simkai.ttf` 拷到输出目录。字体必须和 exe 同目录（代码里是相对路径 `"simkai.ttf"`）。

三个平台的产物各自独立构建：

- **桌面版**：`cmake -S . -B build -G "Visual Studio 18 2026" -A x64`（32 位改 `-A Win32`）。
- **网页版**：`web/build.bat`（需 Emscripten）生成 WASM，再 `python web/pack.py` 拼成 `web/Gomoku-Web.html` 单文件。
- **安卓版**：`android/build_apk.ps1`（需 JDK + Android SDK build-tools 35.0.0，SDK 装在 `.workbuddy/tools/android-sdk`）用 WebView 套壳 `Gomoku-Web.html`，产出 `dist/gomoku.apk`。不依赖 Gradle / AndroidX，直接调 `aapt2` → `javac` → `d8` → `apksigner`。

## 7. 正确性验证

| 检查 | 方法 | 结果 |
|---|---|---|
| Zobrist 碰撞 | 20 万随机局面统计 key 重复 | **0 次**不同局面撞 key |
| 置换表命中 | 统计命中 / 槽被异 key 占用 | 命中 14.6%，异 key 占用 **0 次** |
| 候选是否漏手 | 400 个随机局面（2～72 子）× 黑白，对比 top-12 分数多重集 | **0 次**不同 |
| 界面层与 AI 层一致性 | 300 局面，"全 `bit_put`"与"全 `do_move`"经 `eval_board` 后逐项比较 | `point_val`/`board_val` **全同**；`empty_val` 差异只在已占点（无人读取） |
| 撤销栈是否归零 | 59 手真实对局，每手检查 `undo_top`/`undo_depth` | **0 次**异常 |

## 8. 对局测试

固定 (7,7) 开局、双方各 777 ms、同引擎自我对弈：

| 配置 | 战绩 |
|---|---|
| 每步清置换表，60 局 | 18 胜 10 负（2 平） |
| 跨步保留置换表，60 局 | 15 胜 12 负（3 平） |

清表在早期 60 局里略好，但后续复测结论不稳定——清与不清各有胜负，差异始终在噪声内。两种配置都表现出**强烈的先手依赖**：

| 配置 | 执黑 | 执白 |
|---|---|---|
| 清表 | **14 胜 0 负** | 4 胜 10 负 |
| 保留 | 13 胜 1 负 | 2 胜 11 负 |

同引擎执黑几乎必胜，说明评估与搜索对"先动手"的权重偏高，防守侧的判断偏弱。这是当前最值得改进的地方。

## 9. 已知问题与改进方向

### 9.1 性能

1. `update_point` 占 58%，是唯一的真实瓶颈。它每手要做 4 个方向 × 8 格的窗口构造（17 次 `bit_at`）与等级重算。可试的方向：黑白两色共用一次窗口遍历、把"清旧值 + 算新值"合并成一次循环。
2. 已试过的分治、链表、堆、模板特化、dirty 标记全部为负收益，不建议重复。

### 9.2 棋力

1. **无 VCF（连续冲四）**：深度 12 到不了"冲四 → 必应 → 冲四"的 20～30 步强制线，这是最容易补的短板。
2. **无静止搜索（QS）**：叶子节点在"还在打"的局面直接硬评估，会低估正在形成的威胁。
3. **无 LMR**：排序靠后的手先减深度搜，可省 20～30% 节点。
4. **执白明显弱**（4:10）：评估里 `Mine_W`/`Opp_W` 是固定 1.0/0.9，没有考虑轮到谁走。

### 9.3 工程

1. 桌面版已打包 x64 / x86 两份（`dist/win-x64/`、`dist/win-x86/`），两者都带齐 SFML DLL 与字体；网页版走 WASM 路线（`web/api.cpp` 直接接引擎，不 include SFML），单文件 HTML 在 `web/Gomoku-Web.html`；安卓版 `dist/gomoku.apk`。
2. 无开局库。实测加入常见开局定式反而变弱，暂时不做。

## 10. 参考

- 五子棋 AI 算法系列（lihongxun945）—— 棋型与 VCF 思路
- [Rapfi](https://github.com/dhbloo/rapfi) —— 对照对象
