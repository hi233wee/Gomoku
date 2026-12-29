# 开发时间线

历史数据，按时间顺序保留。当前状态见 ../README.md。文档由 AI 辅助整理。

## 1. 时间线

| 时间 | 阶段 | 关键变化 |
|---|---|---|
| 10-27 | 初始工程 | VS 工程与 `main_game.cpp`：SFML 棋盘、落子与判胜，无 AI |
| 11-11 | 界面与初始 AI | 新增 `GUI.hpp`、`TEXT.hpp`、`AI.hpp`（51 行初版） |
| 11-18 | 计时与哈希 | 新增 `TIME.hpp`、`hash.hpp`（Zobrist），`AI`/`board_score`/`gen_moves` 调整 |
| 11-21 | 搜索与置换表 | `search.hpp`、`tt.hpp` 重写 |
| 11-22 | 棋型分表 | `point_score.hpp` 大改（120 行），`AI`/`search` 同步调整 |
| 11-25 | 数组棋盘 | `board_score.hpp` 扩充（92 行），数组棋盘与逐格评估成形 |
| 11-29 | 增量缓存 | 落子后只重算受影响 4 条线；撤销扣分 + 重算；`search.hpp` 重写 |
| 12-02 | 位棋盘 | 新增 `DEF.hpp` / `GLOBAL.hpp`，`ui64 board[2][15]` + 位掩码候选，GUI 重构 |
| 12-04 | QS / VCF 实验 | 独立目录，未并入主程序 |
| 12-04 | 撤销快照 | UndoRec 引入，撤销从重算改弹栈 |
| 12-05 | 类型与结构重构 | `DEF` / `GLOBAL` / `AI` 与 GUI 重构，类型别名统一，`tt.hpp` 调整 |
| 12-06 | gen_moves 全套与工程化 | 12 组候选/排序变体；新增 `CMakeLists.txt` 与初版 `README.md`，目录分组 |
| 12-07 | 三端统一 | Android/Web 工程、图标脚本与初版文档体系；交互对齐、单文件 exe、状态卡 |
| 12-10 | 撤销缓存 bug | 分数漂移查出并修复；QS 重做；对局数据重测 |
| 12-15 | 底层重构 | 九格窗口表、行掩码、2 路 TT；700 ms 均深 +0.53 层 |
| 12-15 晚 | 结构整理 | ai.hpp → root.hpp，搜索单手法拆出 |
| 12-17 | 窄 QS 合入 | QS_Node，depth==1 进 QS；不清置换表 |
| 12-17 晚 | 六档预算对局 | 新旧 QS 对照、0.1～37 s 六档预算对局 |
| 12-24 | 威胁位图 + 绝对手数 + QS 复用位图 | 增量位图、TT 代际老化；QS 加宽实测负收益（两段分支 −1.26 层 / 6:18，三段分支+参数传递 −0.63 层 / 8:16），待继续收缩 |
| 12-25 | lmrG / qs_depth 下限 / tbmp_mask 落盘 | 采纳 lmrG（去对手 TK_4 守卫，自对弈 30-6）与 `qs_depth=max(7,d>>1)`；`tbmp_kind`→`tbmp_mask` + 双掩码 fix 落盘（定深 12 −6～7%）；增量候选 `move_cand` 净负（+23.8%）后弃；七项优化组合全无稳定正收益，`openings6` 新开局证实旧打平是定局噪声 |
| 12-26 | 条件压栈 / 威胁计数 / 分层与 depth 下标重构 | 全天十余方向均无对外胜率收益；仅纯提速落盘：do/undo 1288→785 cyc、gen_moves 183→85 cyc、NPS 1.41→2.01 M、均深 11.67→12.33；`point_score`→`eval`、`board_score`→`incr`、新建 `ai_init`、`try_move` 删除；qs/negamax 改 depth 下标 |
| 12-27 | 线窗整条存 / 递归判型表 | 保留 1bit 位棋盘，`g_line[2][88]` 按线整条存 2bit 线窗；`g_enlevel` 改递归按成五点分类，补齐旧 6 格窗口 max 漏判的活四 34 码、活三 27 码；统一 2bit 棋盘与 ui8 线存储均负收益，半径 3 候选 6-18 更差 |
| 12-28 | 空点分 / 全员循环赛 / 校验 | `sum_empty[2]` 增量维护并计入 QS 叶值 1/4；候选排序改 7/8 整数权重；全员 700 ms 12 局、100 ms 24 局循环赛；全量重建独立校验与查表对照全过；迭代步长、统计预测、候选宽度与预算系数等实验均无稳定收益，未落盘 |
| 12-28 晚 | UI 异步化 / 降耗 / 代码风格 | AI 搜索移入 worker 线程，搜索临时子画虚影，撤销/重开立即取消；帧首快照握手消除撕裂；`over_time`→`tick()`、`time.hpp`→`tick.hpp`；Text 池化、VSync、脏标记重绘、可操作区与顶层窗口判断、至少 12 ms 空闲等事件；全仓 C++ TAB→空格与指针/别名风格统一，bench 探针同步 |
| 12-29 | 历史合并与提交信息统一 | 10-27～12-07 共 26 笔早期提交从旧分支合并回主线，时间线按原提交日期连续排列；全仓提交信息统一为「7」 |
| 12-29 | 网页版行为对齐 exe | WASM 移入 Web Worker，新增 `GOMOKU_WEB_HOOK` 实时快照/统计与代次作废；搜索期放行撤销/重开、清空统计、空盘显示 0；保留 toast 结果提示与 602 封顶 |

## 2. 评估体系三阶段

1. **逐格现算（11-25）**：25 格邻域 + 每候选两次评估，选择排序取 top-limit。瓶颈在候选筛选和重复评估。
2. **增量缓存（11-29）**：落子只重算受影响 4 条线，撤销扣分 + 清等级 + 重算。空点值当时还没进缓存。
3. **撤销快照（12-04）**：撤销从「重算」改「弹栈还原」，快照覆盖所有会被改动的位置（±4），且必须和落子用同一套边界。

## 3. QS / VCF 历史实验（均未合入）

早期（12-04～12-05）QS / VCF 用宏开关在独立目录做，结论作废——老实现漏了虚拟落子，测的「QS」不是 QS。三个致命 bug：吃子（没滤已占格）、VCF 假必胜（缺对手成五点前置检查）、段错误（常量溢出成 0 越界写）。

12-10 重做 QS（读缓存、统一 INF-ply、补活四/双眠四判赢、候选滤空格）：正确性 600 组全同、6 个杀棋判定全对。但 700 ms A/B 为 11:12、3 秒 9:15，高预算更差，不合入。

12-15 在新引擎上复测：QS 节点占 81.6%、总节点 ×1.55、700 ms 均深 −1.37、24 局 29.2%；3000 ms 16 局 37.5%。深度税更重，仍不合入。QS 加速尝试（QS 专用 TT 快 48%、空点强制手位图快 42% 但主搜索慢 14%）改不了棋力结论。

12-17 换窄实现路线并合入主线，当前收益未证（见 ../04-open-issues.md 1.1）。12-24 在工作区把 QS 改为复用威胁位图、上限 37→64 并纳入对手威胁点：首轮两段分支 700 ms 均深 −1.26 层、24 局 6:18；拆成三段分支并将 `Node`/`QS_Node` 字段改参数传递后复测为 −0.63 层、24 局 8:16，仍是负收益；QS 关时主搜索中性，故应继续收缩 QS、保留位图与全局手数改造。VCF 始终未合并：12-25 在独立副本实现根层 VCF 与轻量增量线型 VCF，700 ms / 100 ms 对外部基准 1、外部基准 2 及自对弈 A/B 全部在噪声内，根层 VCF 占比小，未落盘，现状文档不再列为后续方向。

12-24 深夜～12-25 逐组件定位（见 03-match-data.md §9）：QS 改回旧单边分支即追平 HEAD（均深 13.79、24 局 15:8）；关 QS + 清 TT 时 OLD 20:4 NEW，NEW 换回 HEAD 的 `gen_moves.hpp` 即 12:12 → 差异全在候选生成。曾提「对手 O4 提前判负」，`check_o4.cpp` 反例证明无保证；23:03 改「只搜自己冲四」后追平。`check_sp.cpp` 证明 stand-pat 非严格下界。25 个 QS 变体与 QS 独立 TT（节点 −21%、棋力持平）均无收益；22:00 落超深 `me - (opp>>2)`。

## 4. 置换表清 / 不清

对照版只差一行（换局时是否清表）。12-10 修复分数 bug 后 60 局：清 30 : 29 保留（1 和），差异在噪声内。当时保留清表是为分数可比性；12-17 主线改为不清表（g_clear_tt_each_move = false），理由是加窄 QS 后同一步分数更可比。

## 5. 其他踩过的坑

| 坑 | 说明 |
|---|---|
| 时间型搜索让对局不可比 | 同一局面两次落子可能不同，优化前后必须同一预算 |
| 微基准会骗人 | 单局面重复 5 万次测出「快 10%」，放进真实搜索慢 45%/节点 |
| 总手数溢出 | THINK_MAX = 77000 塞进 ui16 溢出成 11464，相关变量一起改 ui32 |
| 代理环境变量 | http_proxy/https_proxy 大小写并存让 MSBuild 报 MSB6001 |
| 置换表手硬插 | 过期表手可能在候选掩码外，破坏排序假设；现 put_first 只在表手仍为空点时才插 |
| 并行抢资源 | 12-25 首轮 14/12 workers 结果作废，统一 4～6 workers 并看 CPU 占用 |
| 100 ms 时 sweep 休眠 | sweep 有 `g_think_ms >= 250` 门槛，100 ms 下与 BASE 同路径；单轮 12 局噪声 ±1～3 局 |
| 确定性重复盘 | 12-24 空开局 12 局 6:6 实为 2 盘棋各重复 6 次，需多样化开局 |
| depth 下标与搜索内扩展冲突 | `node` / `qs_node` 按剩余深度下标，搜索内 `depth += 1` 扩展会与父节点同槽覆盖 `nd.list`/`alpha`；只能做叶子层 `qs_depth + 2` 加深 |

## 6. 结构与目录改动

- 12-15：ai.hpp → root.hpp、AI() → root()、search_move() 从 negamax 主循环拆出、put_first() 独立、over_time() 挪到 negamax 入口。整理后 3 个固定局面输出与整理前逐项一致。
- 12-15：15 个头文件从平铺改 core/engine/ui 三组，后整体挪进 src/，构建工具挪进 tools/。
- 12-10：事件轮询、坐标换算、按钮判定搬进 ui/event.hpp；人类落子与 AI 落子合并成 play()。
- 12-25：`tbmp_kind` → `tbmp_mask`、双掩码 `tbmp_fix` 落盘（定深 12 −6～7%，40000 步不变量与 20/20 一致）；`move_cand` 增量候选位图曾加入后弃（gen_moves 省 22 ns，do/undo 多 171 ns，定深 12 +23.8%）。
- 12-26：`point_score.hpp` → `eval.hpp`（判型/组合分/线型），`board_score.hpp` → `incr.hpp`（增量维护、撤销栈、`do_move`/`undo_move`），`try_move.hpp` 删除；新建 `ai_init.hpp` 收拢 `eval_point`/`eval_empty`/`eval_board`/`tbmp_rebuild`/`hash_board`；`threat_bmp.hpp` 去 `tbmp_rebuild`、`hash.hpp` 去 `hash_board`；`Gomoku.vcxproj`/`.filters` 同步。
- 12-27：`eval.hpp` 增 `g_line[2][SIZE*6-2]` 与 `g_line_pos[4][SIZE*SIZE]`（线窗整条存），`g_enlevel` 改 `EnlevelSolver` 递归分类；`ai_def.hpp` 增 `LOW`；`ai_init.hpp`/`incr.hpp`/`threat_bmp.hpp`/`gen_moves.hpp` 同步线窗增量与空点值维护。
- 12-28：`ai_global.hpp` 增 `sum_empty[2]`，`ai_init.hpp`/`incr.hpp` 增量维护，`qs.hpp` 叶值加 `(sum_empty[me]-sum_empty[me^1])>>2` 与对方 9/8 权重；`gen_moves.hpp` 排序改整数 7/8；`root.hpp` 的 `init_ai` 清 `g_last_depth/score/ms`。
- 12-28 晚：`engine/time.hpp` → `engine/tick.hpp`，`over_time()` → `tick()`，跨线程原子量收进 `core/GLOBAL.hpp`、UI 抄盘握手 `ui_copy_begin/end` 放 `ui/ui_global.hpp`；`main_game.cpp` 的 `ai_thread/ai_done/ai_move` 去 `g_`；全仓 C++ 源码 TAB 按 4 列展开为空格，变量/参数 `&`/`*` 紧贴变量名、返回类型紧贴类型，能用类型别名处用别名；`tools/bench/bench.py` 探针锚点与 `perf_cli.cpp` 全量重建同步；UI 异步与降耗见 [../UI/05-async-render.md](../UI/05-async-render.md)。
