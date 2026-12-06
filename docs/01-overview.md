# 项目总览

15×15 无禁手五子棋，C++20 + SFML 3.1.0。全部引擎代码 header-only，唯一编译单元是 `main_game.cpp`。

项目从一份课程设计起步，后来陆续做了算法调优、工程重构和多平台发布，现在是一个能在 Windows（x64 / x86）、浏览器（WASM）、Android 四个环境运行的完整程序。

## 技术栈

| 项 | 值 |
|---|---|
| 语言 | C++20（MSVC 19.52 / VS 2026，GCC 16.2 交叉验证） |
| 图形 | SFML 3.1.0（x64 与 x86 各一份） |
| 桌面构建 | `Gomoku.vcxproj`（VS 工程）或 `CMakeLists.txt`（CMake ≥ 3.21） |
| 网页构建 | Emscripten（`em++`，单文件 WASM 内联） |
| 安卓构建 | Android SDK build-tools 35.0.0 + JDK 21，不用 Gradle / AndroidX |
| 开发机 | i7-14650HX / 16 GB / Windows 11 26100 |

## 交付形态

| 平台 | 产物 | 说明 |
|---|---|---|
| Windows x64 | `release/win-x64/` | `Gomoku.exe` + 3 个 SFML DLL + 字体 |
| Windows x86 | `release/win-x86/` | 同上，32 位 |
| 浏览器 | `release/Gomoku-Web.html` | 单文件，WASM 已内联，双击即玩 |
| Android | `release/gomoku.apk` | WebView 套壳，内置同一份 HTML |

## 核心设计

- **位棋盘**：`ui64 board[2][15]`，一行 15 格正好一个 64 位字，取子/落子/找空格都是单次位运算。
- **增量评估**：每个有子点、每个空点（分黑白两套）在 4 个方向上的棋型等级与组合分都缓存起来，落一子只重算 4 条线上 ±4 的范围。
- **搜索**：Negamax + PVS + 迭代加深 + Zobrist 置换表，候选点由 5 格模板掩码圈出后插入排序取 top-`limit`。
- **层间解耦**：界面层只用 `bit_put` / `bit_del` / `bit_at` / `check_win`，不碰评估缓存；缓存的唯一同步点是 `AI()` 入口。

## 文档索引

| 文件 | 内容 |
|---|---|
| [02-architecture.md](02-architecture.md) | 数据结构、评估、搜索的完整说明 |
| [03-optimizations.md](03-optimizations.md) | **优化历程与实验记录**（含所有负收益尝试） |
| [04-performance.md](04-performance.md) | 性能实测数据与热点分布 |
| [05-validation.md](05-validation.md) | 正确性验证与对局测试 |
| [06-build-release.md](06-build-release.md) | 构建流程、三平台打包、发布目录约定 |
| [07-open-issues.md](07-open-issues.md) | 已知短板与后续方向 |
| [08-history.md](08-history.md) | **开发历程与踩坑记录**（按时间顺序） |

> 性能与对局数据标注了采集时间。标「2026-12-06」的是当年实测原值，之后代码有若干不影响热路径的改动（目录重构、交互拆分、局部数组 `static`、`enlevel` 签名），未重新测过，但行为已验证一致。
