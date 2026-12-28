# 更新与修复记录

历史修复记录，按问题逐条。由 AI 辅助定位与验证。

## 撤销后 board_val 单向漂移（2026-12-10）

| 项 | 内容 |
|---|---|
| 现象 | 同一局面白方 1000 ms：无残留 4,495,019，有残留 −3,264,981；表现为「白搜出必输、黑没搜出必赢，几手过后又都没有」 |
| 根因 | eval_board() 只重算有子的点，不清空点的 point_val。界面撤销/重置只动棋盘，被删子那格旧分留在空点上；下次落回那里 board_val 减的是残留值，undo_move 不还账 |
| 修法 | eval_board() 同时清 point_val[p] = 0。只清 point_levels 实测数字完全不变 |
| 验证 | 42 局面 × 最多 450 组合四项检查全 0 差异；修复后全盘 69 个 (点, 色) 组合增量 = 全量 |

## 窄 QS 合入（2026-12-17）

头文件全部改显式 include，29 个头逐个自包含编译通过，enlevel / qs_depth 补 inline。

## 其他修复

| 时间 | 修复 |
|---|---|
| 12-07 | 网页/APK 去掉落子后和重开/换边后的自动应手，三端统一操作节奏 |
| 12-08 | 节点计数：删掉 over_time() 里的 g_nodes = 0（否则计数在 0～1023 循环） |
| 12-10 | 满盘返回值从 0 改成局面分差 |
| 12-10 | 超时不写置换表（被打断的层不完整，会污染下一轮迭代） |
| 12-11 | DPI 取整从 cast_<ui32>（截断）改成 lround，启动路径与 DPI 变更路径不再差 1px |
| 12-12 | 矢量棋盘取代 602² 纹理，大窗不糊；网格线与星位像素吸附（见 UI/03-grid-star.md） |
| 12-15 | THINK_MAX / g_think_ms / timer_start / 滑条 / 网页端 cast 统一改 ui32 |
| 12-24 | 工具/适配层同步 `g_step_count`：`perf_cli.cpp` 去掉已迁走的 step_x/step_y/step_count/winner，`api.cpp` 同步 |
| 12-28 | `bench.py` 探针锚点按 `tick()` / 新 `gen_moves` / `qs_score` 签名与空格缩进重写；`perf_cli.cpp` 增 `rebuild_all()` 保证输入局面后全量重建；`tt_clear()` 的 memset 改 `static_cast<void*>` 消除 `-Wclass-memaccess` |

## 必败条件误判与非法手（2026-12-26）

临时副本反例验证，未动用户源文件。

| 项 | 内容 |
|---|---|
| 误判 1 | `tbmp_count(me^1,TK_O4)>=2 && !tbmp_any(me,TK_4) -> -INF`：单个活三两端即 2 个 O4 点；反例 A 黑跳活三 (5..7,7)、黑 (3,3)(4,3) 轮黑，count=2、TK_4=0、基线 qs=-53257，堵 (4,7) 后白 O4=0、qs=+2257，改后 -INF+5 错。TK_O4 还含 S4S4 |
| 误判 2 | `tbmp_any(me^1,TK_5) && tbmp_any(me^1,TK_O4) [&& !TK_4] -> -INF`：加 `!TK_4` 修反例 C，但反例 D 仍错——白 (5,6,7)+(9..12,7)、黑 (13,7)，白 TK_5=(8,7)、TK_O4=(4,7)、黑 TK_4=0 触发 -INF；黑堵 (8,7) 同时降级白 (4,7) 活四，不死。正确版须「堵五点后再看对方是否仍有 O4 点」 |
| 非法手 bug | `gen_moves` 与 `find_move` 阈值不一致（≥2 vs ≥3）→ root 返回残留候选走在已有子上；96 局中 52 局 invalid，相关实验作废。修法：阈值统一或由 `find_move` 写合法堵点 |

## 全量重建独立校验（2026-12-27～12-28）

- `check_state` 在 SIZE=13/15/17/27 下随机 do/undo 与全量重建逐项一致；`line_level` 与棋盘逐格直算表下标一致；`gen_cand` 邻域与 `gen_moves` 坐标合法无重复；`tbmp_del` 计数与重建一致。
- `full_check`：600 步随机 do/undo 每步与 `eval_board` + `hash_board` + `tbmp_rebuild` 逐项一致（含 `sum_empty`），162 次 `gen_moves` 只读与候选合法，`ai_think` 2 局无崩溃，全 undo 回初态且 `undo_top=0`。
- `rebuild_check`：不依赖增量路径，独立按 9 格窗口与线几何重算全部评估数组，先灌随机垃圾再重建；10 个种子各 413 盘 + 300 增量步全部一致。
- `verify_tables.py`：独立实现对照 `g_enlevel` 65536 项、`g_combo` 10000 项，0 不一致。

## UI 搜索期冻结与画面撕裂（2026-12-28）

| 项 | 内容 |
|---|---|
| 现象 | AI 搜索在主线程同步执行，思考期界面冻结；改 worker 线程后搜索临时改写全局 `board` 与 `g_step_count`，一帧内读到不同时期的棋盘与统计 |
| 修法 | 搜索移入 `ai_thread`，撤销/重开置 `g_abort` 并 `join()`；`draw_screen()` 帧首在 `ui_copy_begin/end` 握手保护下抄 `g_snap_board` 与统计快照，真子画实子、搜索临时子画虚影；起线程前先置 `g_search_active` 封住启动窗口 |
| 验证 | 高频握手探针（`UI_CHECK = 4095`，平均等 ack 约 1.8 ms，拉长抄盘窗口至 200 µs）347 次撕裂为 0；命中取消后 `join()` 约 0.3 ms、棋盘复原；`g++ -Wall -Wextra` 与 MSVC `/W3` 0 警告。详见 [../UI/05-async-render.md](../UI/05-async-render.md) |

## UI 绘制降耗实测（2026-12-28）

MSVC + 静态 SFML，窗口 1163×798，DPI 1.25：整屏 22.3 ms → 常驻 `sf::Text` 池后 0.6 ms（根因是 SFML 3 字形缓存随 `Text` 析构回收）。关闭 vsync 时 120 帧分段平均：整帧 1.60～1.81 ms，CPU 提交 0.394～0.528 ms、GPU 完成约 1.0 ms；20 子时 `draw_buttons` 0.077 ms、`stones` 0.067 ms、`board_bg` 0.061 ms、滑条 0.040 ms、统计 0.035 ms，60 子时 `stones` 0.188 ms。空闲 3 秒 CPU 时间：8 ms sleep 空转 78 ms（单核 2.6%）→ `waitEvent(12ms)` 加补足下限 47 ms（单核 1.6%）。
