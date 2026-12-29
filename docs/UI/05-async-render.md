# 异步渲染与空闲降耗

桌面版与网页版都把 AI 搜索移到 worker 线程，界面线程持续刷新；搜索过程中的临时落子以虚影显示，真实棋盘只在落子/撤销/重开时变化。本文记录当前实现与实测数据，版面与缩放见 [01-layout-scaling.md](01-layout-scaling.md)。

## 1. 线程模型与取消

| 位置 | 职责 |
|---|---|
| `core/GLOBAL.hpp` | `g_ai_busy`、`g_abort`、`g_search_active`、`g_ui_req/ack/done` 跨线程原子量 |
| `main_game.cpp` | `ai_thread`、`ai_done`、`ai_move` 仅主程序使用；`cancel_ai()` 置 `g_abort` 并 `join()` |
| `engine/AI_OPEN.hpp` | `ai_think()` 转发 `root()` |
| `engine/tick.hpp` | `tick()` 统一检查点，`SearchScope` 在 `root()` 入口置搜索中 |

主循环在 `g_ai_busy && ai_done` 时回收线程并落子；点击撤销或重开先调 `cancel_ai()`，搜索线程在下一次 `tick()` 检查点退出，`join()` 实测约 0.3 ms。起线程前先置 `g_search_active`，避免线程启动到进入 `root()` 之间的窗口让 UI 抄到半改的棋盘。

搜索期间 `hover()` 不生效；AI 按钮等交互在 `g_ai_busy` 时禁用，撤销/重开仍放行。

## 2. 帧首快照与握手

搜索会反复改写全局 `board` 与 `g_step_count` / `g_last_depth` / `g_last_score` / `g_last_ms`，一帧内多次读会读到不同时刻的状态。做法：

- `ui/ui_global.hpp` 保存真实盘 `g_real_board`（play/undo/reset 后由 `ui_sync_real()` 同步）与帧快照 `g_snap_board`、`g_fs_steps/depth/score/ms`。
- `draw_screen()` 帧首调用 `ui_copy_begin()`，等搜索线程停在检查点后一次 `memcpy` 抄盘与标量，随即 `ui_copy_end()` 放行；`ui_copy_begin/end` 只在 UI 侧调用，配对使用。
- `tick()` 每 `TIME_CHECK + 1` 次访问查时钟与 `g_abort`，每 `UI_CHECK + 1` 次访问响应 `g_ui_req`（阻塞让路，让 UI 完成快照）。常量 `TIME_CHECK = 1023`、`UI_CHECK = 1048575` 定义在 `engine/ai_def.hpp`。
- 绘制棋子时：真实盘有子画实子，快照有而真实盘无（搜索临时子）画 `draw_hover_stone()` 虚影。

握手保证抄盘期间搜索停在检查点；实测画面撕裂为 0，搜索期间真实盘变化为 0。

## 3. 绘制降耗

| 措施 | 位置 | 效果 |
|---|---|---|
| `sf::Text` 常驻池 | `ui/gui.hpp` `text_obj()` | SFML 3 按字号缓存字形页，最后一个 `Text` 析构即回收；常驻池下整屏约 0.6 ms，`text_size()` / `text_center()` / `text()` 共用 |
| 垂直同步 | `ui/ui.hpp` `get_window()` | 建窗后 `setVerticalSyncEnabled(true)`，避免无上限刷新拉满 GPU |
| 脏标记重绘 | `ui_global.hpp` `g_dirty`、`event.hpp` `poll_ui()`、`UI_OPEN.hpp` `need_draw()` | 无事件/落子/缩放时不重绘；`g_ai_busy` 时仍逐帧画搜索虚影与统计 |
| 可操作区判断 | `ui_global.hpp` `cursor_over_ui()` | 鼠标不在棋盘/面板内，或最上层窗口不是本窗口（`GetCursorPos` + `WindowFromPoint` + `GetAncestor(GA_ROOT)`）时不触发重绘；离开时补一帧清掉旧悬停 |
| 空闲等事件 | `event.hpp` `wait_ui_event()`、`UI_OPEN.hpp` `idle_wait()`、`ui_def.hpp` `IDLE_WAIT_MS = 12` | 空闲阻塞等事件，提前返回也补足到至少 12 ms；事件暂存 `g_pending_event`，下次 `poll_ui()` 优先取出 |

## 4. 实测

MSVC + 静态 SFML，窗口 1163×798，DPI 1.25，关闭 vsync 时 120 帧平均：

| 帧状态 | 整帧 | CPU 提交 | display | GPU 完成 |
|---|---:|---:|---:|---:|
| 空闲，20 子 | 1.60 ms | 0.394 ms | 0.196 ms | 1.013 ms |
| 空闲，60 子 | 1.81 ms | 0.528 ms | 0.215 ms | 1.071 ms |
| AI 思考，20 子 + 5 虚影 | 1.63 ms | 0.408 ms | 0.244 ms | 0.975 ms |
| 终局，20 子 + 结果卡 | 1.62 ms | 0.426 ms | 0.220 ms | 0.972 ms |

20 子时 CPU 提交分项：`draw_buttons` 0.077、`stones` 0.067、`draw_board_bg` 0.061、`draw_slider` 0.040、`draw_stats` 0.035、网格 0.028、`clear` 0.025、`draw_title` 0.022 ms，其余均低于 0.015 ms；60 子时 `stones` 0.188 ms 为最大项，结果卡额外约 0.020 ms。文字不是瓶颈。

空闲 3 秒 CPU 时间约 47 ms（单核 1.6%）。`g++ -Wall -Wextra` 与 MSVC `/W3 /utf-8` 均为 0 警告。

## 5. 网页版对齐

网页版与桌面版保持相同的搜索/交互行为，保留两处有意差异：**胜负提示用 toast 而非结果卡**、**canvas 与面板封顶 602 不随大窗线性放大**。

| 位置 | 职责 |
|---|---|
| `platform/web/api.cpp` | `GOMOKU_WEB_HOOK` 下导出 `gomoku_web_hook()`（经 `EM_JS` 回调 worker），另导出 `gomoku_snapshot`、`gomoku_live_*`、`gomoku_abort` |
| `src/engine/tick.hpp` | 仅网页构建（`-DGOMOKU_WEB_HOOK`）每 65536 节点调用一次 `gomoku_web_hook()` |
| `platform/web/worker_boot.js` | worker 侧入口：初始化 WASM，接收 `search` 命令，通过 `__gomokuTick` 回传临时盘与实时统计 |
| `platform/web/index.template.html` | 主线程： Worker 消息处理、搜索虚影与实时统计绘制、代次作废、取消时重建 worker |

- 单文件 `Gomoku.web.html` 把 Emscripten glue + `worker_boot.js` 放在 `type="text/plain"` 的 `engine-js` 节点里，启动时用 `Blob` URL 建 worker，双击 `file://` 打开也能跑；外链 `index.html` 用 `dist/gomoku_worker.js`，需经 HTTP 服务打开。
- 每次搜索带 `gen` 代次；思考期撤销/重开直接 `worker.terminate()` 掐掉 worker 里同步跑的 WASM 搜索（worker 跑搜索时收不到新 `postMessage`，只有 terminate 能真正中止），再用同一 worker 地址新建 worker、`ready` 后恢复按钮；`gen` 自增作兜底丢弃过期消息。不这样做的话旧搜索会继续占着 worker，新搜索排在消息队列后面，高预算下思考期实时统计与虚影会长时间不刷新。
- 空盘（0 子）非思考期撤销禁用；空盘时点 AI 先行搜索，思考期撤销同样放行，点击只取消搜索并清零统计（没有可撤的手，与桌面版一致）。
- 思考期滑条与 AI 按钮禁用、悬停预览关闭，但撤销/重开放行；统计与搜索虚影每 65536 节点更新一次。
- 空盘（0 子）非思考期撤销禁用；空盘时点 AI 先行搜索，思考期撤销同样放行，点击只取消搜索并清零统计（没有可撤的手，与桌面版一致）。
- 浏览器/环境不支持 Worker 时（如部分 `file://` 策略、CSP 或禁用多线程的环境），自动降级为主线程同步搜索：统计与虚影不再实时刷新，思考期禁用撤销/重开，功能仍可用。
- 浏览器实测（Edge headless，`file://` 单文件版，700 ms）：思考期主线程可立即响应撤销/重开，实时统计随之刷新，过期结果 0 落子，控制台 0 错误；禁用 Worker 的降级路径同样跑通。
- 高预算实测（13 s 档）：反复 AI→撤销/重开、空盘与有子两种局面、连续秒点，每次新搜索 1～85 ms 内就出现实时统计与虚影，取消后统计立即回零且无过期落子，随后低预算正常对局仍可下完，控制台 0 错误。
