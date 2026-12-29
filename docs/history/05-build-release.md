# 构建与发布历史记录

按时间保留的 release 重建记录。当前构建流程与产物口径见 [../05-build-release.md](../05-build-release.md)。

## 2026-12-17 窄 QS 合入后的 release 重建

本轮 src/engine/ 与 platform/web/api.cpp 都变了，按 ../05-build-release.md §6 的完整顺序重跑（不上传）：x64/x86 单文件 exe → WASM 单文件 HTML → 同步 APK assets 重建 → 重打五个 zip。构建成功。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| Gomoku.win64.exe | 8 089 088 | eb586f8239faba1e363288120c57e040733fdf74feef62cba09790bf7e94136b |
| Gomoku.win32.exe | 7 203 328 | 229180fa44b7c337f99c6c0f60199ec9a14c4c4d2d015168529c6a67ca2ce435 |
| Gomoku.web.html | 158 463 | 3558491fdf90b89812fe008b8a6325f3d62d656e95a15a04be98055aecd24e9a |
| gomoku.apk | 70 504 | 36f0e1d800ef46f57ff0c6fd34a5b2a369cdfc62a57d6b1f9a65f722155a586c |
| Gomoku.zip | 6 232 536 | aaab52116df1616560d4e7bedcbe61405107daf04279a0fe20644855d4f3cc1f |

复验：两个 exe 的 PE machine 为 0x8664 / 0x014c；APK 内 assets/index.html 与单文件 HTML 逐字节相同；apksigner 报 v2/v3 签名有效。本轮没改 UI 版面代码，未重跑版面与 DPI 回归。

## 2026-12-18 源码更新后的 release 重建

src/engine/qs.hpp 与 src/engine/root.hpp 有更新，VS 工程路径和 ps1 编码也一并修好。按 ../05-build-release.md §6 的完整顺序重跑（不上传），构建成功；em++ 的 binaryen 版本提示（134/133）与 javac 的 -source 11 模块路径警告未影响产物。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| Gomoku.win64.exe | 8 089 088 | 96a1aa439a52c5c09477deeadb57e7ed06c50f8628c6b088cd0f1f082eb6245e |
| Gomoku.win32.exe | 7 203 328 | 21e1ac8a2ac3ea81036e91f43298fe05984f952a05261b31dfc2b276c26a68ef |
| Gomoku.web.html | 158 497 | ceebcff517da223b225f73f0ddfff4ac9906c4256d9b3d1e5b6b322a8430cdd1 |
| gomoku.apk | 70 504 | e2657cbf988a456a49f5a71b4497d41f04742767957644f45d88dbb49a4c7d44 |
| Gomoku.zip | 6 232 536 | 630486ffdbe76f850446bf15b541c0107ce307c66d6d61d0f9db83a602515ff4 |

复验：两个 exe 的 PE machine 为 0x8664 / 0x014c；APK 内 assets/index.html 与单文件 HTML 逐字节相同；apksigner 报 v2/v3 签名有效；VS 工程 XML 可解析，所有实际文件引用均存在。本轮没改 UI 版面代码，未重跑版面与 DPI 回归。

## 2026-12-28 UI 异步化与降耗后的 release 重建

本轮改动涉及 UI 异步渲染、快照握手、绘制降耗与代码风格，引擎搜索入口 `platform/web/api.cpp` 未改，仍按 ../05-build-release.md §6 的完整顺序重跑（不上传），构建成功。em++ 的 binaryen 版本提示（134/133）与 javac 的 -source 11 模块路径警告未影响产物。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| Gomoku.win64.exe | 8 095 232 | c451c2ebf764d09c68b6303d675e3f3c857fd7e5e212371683237cebab26b2b8 |
| Gomoku.win32.exe | 7 206 400 | cf579c25a50d4c751ffe1ae47d7529baee1ad4871ba442a8b4ba6401147cff17 |
| Gomoku.web.html | 167 971 | f5cd832097f21574c5c16d6bcbc10c9526c01d7db3c8c875b9e06c835364228f |
| gomoku.apk | 70 504 | c049592d5b287e2140d826a0f44af7312d3d235dfe8f637b5466d56bd3039a31 |
| Gomoku.zip | 6 244 036 | 5ba9d44a7ac9e8f3d4e62d8a3fc51b04ac2bb2120f255c986f543fc86e236f6d |

复验：两个 exe 的 PE machine 为 0x8664 / 0x014c，无 sfml-graphics-3.dll 字符串；APK 内 assets/index.html 与单文件 HTML 逐字节相同；apksigner 报 v2/v3 签名有效。本轮未改布局口径，未重跑版面与 DPI 回归。

## 2026-12-28 APK 版本号改为 v7.7

`platform/android/AndroidManifest.xml` 的 `versionCode` 改 77、`versionName` 改 `v7.7`，其余源码未变；按完整顺序重跑 release.ps1（不上传）。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| Gomoku.win64.exe | 8 095 232 | fc245c8e79d4ff4524793c7e880d3a2f53b6396b8a6268727128a13896a26010 |
| Gomoku.win32.exe | 7 206 400 | 03c9555246fe690792b6b4f591ba2e1c7ead992c9029ecea3137708bf4708891 |
| Gomoku.web.html | 167 971 | f5cd832097f21574c5c16d6bcbc10c9526c01d7db3c8c875b9e06c835364228f |
| gomoku.apk | 70 504 | cd353f86f18a87b8b4c58d26c27c4770537ee6e070280cd7b1857617f36cb172 |
| Gomoku.zip | 6 244 032 | 1ff960f683b551eadbd84ec850d380bbeba15bae4024cfc7d88f2935e43ebe9 |

复验：`aapt2 dump badging` 报 `versionCode='77' versionName='v7.7'`；两个 exe 的 PE machine 为 0x8664 / 0x014c；APK 内 assets/index.html 与单文件 HTML 逐字节相同；apksigner 报 v2/v3 签名有效。

## 2026-12-29 网页版行为对齐 exe

仅网页前端/WASM 入口与 `tick.hpp` 的 `GOMOKU_WEB_HOOK` 变化，桌面引擎逻辑未变；两个 Windows exe 沿用上一轮产物，只重建 Web / APK / zip。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| Gomoku.web.html | 174 178 | a1ca3ca9e9c0c4410dba9d4fda7c47c10916f40cbbc4abdc614dcd42c4d80c36 |
| gomoku.apk | 74 600 | 1d702504bcf0fbd914d4fca1dfbd1eabd83f5519558529f1f76712dc85ec2cb2 |

复验：Edge headless `file://` 打开单文件 HTML，Worker 启动、思考期实时统计/虚影、撤销/重开取消与过期结果丢弃全部通过，禁用 Worker 的降级路径同样跑通，控制台 0 错误；`apksigner verify` 通过。保留 toast 胜负提示与 canvas 602 封顶两项既有差异。

## 2026-12-29 四端全量重建（统一 v7.7）

网页版对齐后补做全量重建：按 ../05-build-release.md §6 完整顺序重跑 release.ps1（不上传），x64/x86 exe、Web、APK 与五个 zip 全部由当前 v7.7 源码重新生成，不再沿用旧 exe。APK manifest 仍为 `versionCode=77` / `versionName=v7.7`；exe 与网页没有内置版本字段，版本号体现在 APK manifest 与发布记录中。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| Gomoku.win64.exe | 8 095 232 | 9771ce23d0e4ac68b30b2c39f75f486bd0a1f863c16007ee5fbf789eda42b7a9 |
| Gomoku.win32.exe | 7 206 400 | 571194bd8b6cbe686d252bbeadc7c322cf4c2d29fbb3c65b75457bdde6580767 |
| Gomoku.web.html | 174 178 | a1ca3ca9e9c0c4410dba9d4fda7c47c10916f40cbbc4abdc614dcd42c4d80c36 |
| gomoku.apk | 74 600 | 3e34d9f33f671e720f9cef5a721e9caf0a2b4de6f2d153c5e44ced98813375bc |
| Gomoku.zip | 6 247 492 | b497d1b88e15f6fc089dca4f1d74baf598dcbb0f8bbd644a48ba0d51b3c4590a |

复验：`aapt2 dump badging` 报 `versionCode='77' versionName='v7.7'`；两个 exe 的 PE machine 为 0x8664 / 0x014c；APK 内 assets/index.html 与单文件 HTML 逐字节一致，Gomoku.zip 内 gomoku.apk 与单独产物一致；`apksigner verify` 报 v2/v3 签名有效。本轮未改 UI 布局，未重跑版面与 DPI 回归。

## 2026-12-29 修复空盘思考期撤销禁用

网页 `index.template.html`：撤销按钮禁用条件由 `history.length === 0 || (fallback && busy)` 改为 `(fallback && busy) || (!busy && history.length === 0)`，撤销点击允许在 `busy` 且 0 子时只作废搜索并清零统计（与桌面版一致）。全量重跑 release.ps1（exe 源码未变，随全量流程重打）。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| Gomoku.win64.exe | 8 095 232 | e3f40039e03b248b547009d55178ffc3dceda0ebe3f62345ebd95c9db8841ef0 |
| Gomoku.win32.exe | 7 206 400 | c548e1fa773314fbda07b2006754808ea9319f5d328cdf1f975b83f4a1dc6447 |
| Gomoku.web.html | 174 414 | 91343639535ee8bbb465b20fc2c70091dbc02c8a27be93e175027238182102f7 |
| gomoku.apk | 74 600 | e97da27a2329b842f6fe09f129cf30e2ed4800b6fb1b35a748bd1f6eacfea48d |
| Gomoku.zip | 6 247 655 | b8eedc0e2e94b7cb9f033ed6d0739798193d5a928ba1064fe63a7585178a2411 |

复验：Edge headless 单文件 HTML 新增空盘场景——0 子点 AI 后撤销按钮放行，点击即取消搜索，统计回 `0 / 0 / 0 ms`、提示回 `7777777`，等待 900 ms 无过期落子，随后正常对局仍可完成；其余场景与禁用 Worker 降级路径全部通过，控制台 0 错误。`aapt2 dump badging` 仍为 `versionCode='77' versionName='v7.7'`；APK 内 assets/index.html 与单文件 HTML 逐字节一致；`apksigner verify` 通过。

## 2026-12-29 取消搜索改为终止并重建 worker

高预算下反复 AI 与撤销/重开，思考期的实时统计与虚影会消失：撤销只是 `gen+1` 丢弃结果，worker 里同步跑的旧 WASM 搜索仍在继续，新 `search` 消息只能排在旧搜索之后，等待期间所有 `tick` 都因代次不匹配被丢弃。改为思考期撤销/重开时 `worker.terminate()` 真正中止旧搜索，再用同一 `workerUrl` 新建 worker，`ready` 后恢复按钮；`gen` 保留作兜底。全量重跑 release.ps1。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| Gomoku.win64.exe | 8 095 232 | 7d9afc4dbf25e59f37633646e799484a9dab29787b1dc8df4c78c4a4c3d6d5ea |
| Gomoku.win32.exe | 7 206 400 | 481e71129ea630d18be1ad452ddc71e4733a318f06cf09cbdef27de45ef5abd5 |
| Gomoku.web.html | 175 198 | 88163ec0727f0b63a71871a91c0b896620addee9d57ad2caacb6c6460271cf09 |
| gomoku.apk | 74 600 | 088593a01ae5ce980f65154485b2cb7352cd816bdb4422b0dec2bffada88043b |
| Gomoku.zip | 6 248 162 | e0802d9f7057830c1c23247b19246e26eb416d830e3c68b35da7e15dd76ef95f |

复验：Edge headless 单文件 HTML，预算 13 s 档反复 AI→撤销/重开（空盘与有子）、连续秒点，每次新搜索 1～85 ms 内出现实时统计与虚影，取消后统计回零、无过期落子，随后 700 ms 对局正常下完；原有空盘/取消/降级测试全部通过，控制台 0 错误。APK manifest 仍为 `versionCode='77' versionName='v7.7'`，APK 内 assets/index.html 与单文件 HTML 逐字节一致，`apksigner verify` 通过。
