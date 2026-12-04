# 00 准备报告（Preparation Report）

> 生成时间：2026-11-18 · 阶段：M0 准备
> 结论标记：**[已验证]** 本机命令/代码核实 · **[未验证]** 有依据但未实测 · **[待确认]** 需用户拍板

---

## 0. 一页结论

| 项 | 状态 | 说明 |
|---|---|---|
| 源码基座 PvZ-Portable | ✅ 已就位 | `third_party/PvZ-Portable`（main @ `730dbce`，2026-11-14），C++20 / SDL3 / GLES2，LGPL-3.0-or-later |
| Windows 工具链 | ✅ 齐备 | MSVC 14.51、CMake 4.2.1、Ninja 1.13.2、vcpkg、Python 3.15、Node 24；依赖已装（`x64-windows-static`） |
| Windows 可执行文件 | ✅ **已构建 + 冒烟通过** | `build\windows\dist\pvz-portable.exe`（8.3 MB 静态链接，SHA256 `1798C5…`）；启动弹出 `FATAL ERROR`（缺素材，预期行为），未崩溃。见 `10-build-windows.md` |
| Android 工具链 | ❌ 缺 | 只有 `adb`；缺 Android SDK（compileSdk 36）、NDK、Gradle 8.12 所需的 JDK 17+。预计 1-2 天配置 + 2-4 GB 下载 |
| HarmonyOS 工具链 | ✅ **意外地完整** | DevEco Studio 26.0.0 + HarmonyOS SDK API 26（含 native NDK：llvm/sysroot/build-tools/ohos.toolchain.cmake），hvigor/ohpm/node 齐全 |
| 鸿蒙可行性 | ✅ **风险大幅下降**，但有 3 个硬约束 | SDL3 `main` 已有**完整 OHOS 后端**（`src/video/openharmony/` + `src/audio/ohaudio/`，commit `a24429c192`，Outfit7 赞助，真机 Mate 80 验证），但**未进任何 release tag**，必须 pin commit；本机 NDK 已实测编出 `.so`；风险见 §2.4 |
| 原版素材 | ✅ **已到位并实机跑通** | `officialArchive\中文年度加强版完整版\main.pak`（171 MB，中文 GOTY）；用我们的 Windows 构建启动后**已进入中文主界面**（截图见 `build/logs/screen-cn-title-20261119-004804.png`），非 FATAL。见 `05-official-archive-inventory.md` |
| TV 版 / HD 版素材 | ✅ 已盘点（结论修正） | **TV 版 = 散装 png/jpg + XML（不是 `.TEX`）**，图片可直接用，但清单比引擎少 300 个 id → 只挑图给自研前端，不整树替换；**HD 版资源在 `main.rsb`（RSB v3，118 MB）**，需解包器才能验证卡片分辨率 |
| 宽屏方案 | ✅ 已出方案 | 现状是 800×600 + 4:3 硬裁；TV 版 16:9 图不能直接套，需三层改造 + 重排布局，见 `02-widescreen.md` |
| 主界面方案 | ✅ 已出方案 | **自研重写 TV 版布局的全前端**（标题/主菜单/模式选择/选卡/商店/图鉴/结算/成就/Credits，C 档），引擎与玩法继续 fork；约 8-10 周，见 `03-frontend-rewrite.md` |
| 玩法设计 | ✅ 已结构化 | 45 植物 + 14 僵尸 + 4 新系统，1345 行规格，含 50 个待确认问题，见 `design/30-gameplay-design.md` |
| 素材注入机制 | ⚠️ **原假设被推翻，但已找到更好的路** | "同名散文件覆盖 pak"不成立；主线 = 清单重定向（`ReparseResourcesFile`，约 3-10 行），备选 = 追加挂载 pak（1 行），HD 卡片需绘制钩子 |
| 版权合规 | ✅ 路径清晰 | 代码 LGPL（须公开源码）；素材一律不进包，玩家自备；仓库结构/CI 扫描/引导已设计 |

**一句话**：Windows 端已**从源码构建成功**并有可执行文件，鸿蒙工具链完整且 SDL3 已有官方 OHOS 后端（未发布），比预想的顺；真正卡住进度的是**素材**（本机没有、TV 版格式待实测）和**安卓工具链缺失**，外加 SDL3 鸿蒙后端"只在 main"的版本风险。宽屏和玩法改动都不是架构级难题，是工作量问题。

---

## 1. 本次"准备"做了什么

1. 审计本机环境（编译器/构建系统/SDK/NDK/磁盘/网络）。
2. 获取并通读 PvZ-Portable 源码与文档（108,240 行，246 个 C++ 文件），核对 5 个关键技术假设。
3. 从源码构建 Windows 可执行文件并冒烟验证（✅ 成功，见 `10-build-windows.md`）。
4. 出四份方案文档：总体技术方案、宽屏适配、素材管线（含版权）、鸿蒙移植。
5. 把你的口述玩法改动整理成可评审的结构化规格（含代码落点与问题清单）。
6. 把"素材注入"这条关键路径从"假设可用"变成"有机制、有补丁、有验证办法"。

---

## 2. 本机环境审计

### 2.1 硬件/系统

| 项 | 值 | 结论 |
|---|---|---|
| CPU | AMD Ryzen 9 7945HX，16C/32T | **[已验证]** 编译/并行构建无压力 |
| 内存 | 31.2 GB | 充足 |
| 磁盘 | C: 12.9 GB 空闲 / D: 47.4 GB 空闲 | D 盘做工程盘；vcpkg + 三平台 SDK 会吃掉 8-15 GB，注意清理 |
| 网络 | GitHub/Steam 可访问，clone 4.5s | 可拉依赖 |

### 2.2 Windows 构建链

| 组件 | 路径/版本 | 状态 |
|---|---|---|
| MSVC | `D:\vs\VC\Tools\MSVC\14.51.36231`，`vcvars64.bat` 存在 | **[已验证]** |
| CMake | `D:\CMacke\bin\cmake.exe` 4.2.1 | **[已验证]** 注意 CMake 4.x 对老项目兼容性 |
| MinGW | `D:\mingw64`，g++ 15.2.0 | **[已验证]** 备用工具链 |
| Python | 3.15.2（含 pip） | **[已验证]** |
| Node | 24.14.1 | **[已验证]** |
| Git | `D:\Git\cmd\git.exe` | **[已验证]** |
| Ninja | 已下载到 `tools\ninja\ninja.exe`（1.13.2） | **[已验证]** 由构建脚本自动获取 |
| vcpkg | 已 clone + bootstrap 到 `tools\vcpkg`（v2026-10-29） | **[已验证]** `vcpkg.exe` 可用；依赖装 `x64-windows-static` |

### 2.3 Android

| 组件 | 状态 | 缺口 |
|---|---|---|
| platform-tools（adb） | `D:\platform-tools` | 仅 adb，不是完整 SDK |
| Android SDK | **缺** | 需 cmdline-tools + `platforms;android-36` + `build-tools` |
| Android NDK | **缺** | 需 NDK（r27+），上游 CMake 走 `android.toolchain.cmake` |
| JDK | 仅 DevEco 自带 JBR 25 | AGP 8.9 官方要求 JDK 17+（25 兼容性未知）；建议装 Temurin 17 或 21 |
| Gradle | wrapper 8.12（自动下载） | 首次构建需网络 |
| 上游工程参数 | `compileSdk 36`、`minSdk 24`、`abiFilters arm64-v8a`、`VCPKG_ROOT` 必须设置 | **[已验证]** 见 `android/app/build.gradle` |

**结论**：Android 不是"跑一下就有"，需要一次完整环境搭建；**建议在 M1 前先做**，否则 Windows 跑通后会被卡住。**[未验证]** 具体安装耗时，预计 1-2 天（含下载）。

### 2.4 HarmonyOS（重点）

| 组件 | 值 | 证据 |
|---|---|---|
| DevEco Studio | 26.0.0，`DS-261.23567.138.36.2600821` | `D:\DevEco Studio\build.txt` **[已验证]** |
| HarmonyOS SDK | 26.0.0，apiVersion **26**，Release | `sdk\default\sdk-pkg.json` **[已验证]** |
| 原生 NDK | `sdk\default\openharmony\native`：`llvm/`、`sysroot/`、`sysroot_lite/`、`build-tools/`、`build/` | **[已验证]** 目录结构 |
| 工具 | `tools\hvigor`、`tools\ohpm`、`tools\node`（24）、`tools\llvm`、`jbr`（JDK 25） | **[已验证]** |
| 模拟器 | `tools\emulator` 存在 | **[未验证]** 是否已安装镜像 |

**结论**：鸿蒙"没有开箱即用支持"指的是**引擎侧**，但情况比预期好：SDL3 官方 `main` 已经把最难的视频/输入/音频/事件桥接做完了。**真正的风险是三条**：① 该后端**不在任何 release tag 里**（只在 main，版本线 3.5.0），必须 pin commit 自建并定期复查；② `SDL_ShowSimpleMessageBox` 在 OHOS 是 TODO，而 PvZ 缺素材时正是靠它弹 FATAL ERROR → 会静默黑屏，需要在 PvZ 侧加兜底；③ DevEco 模拟器在大陆外无法下载 + HAP 签名需要华为开发者账号 → **必须准备真机**。详见 `21-ohos-port-plan.md`（1004 行，45 处已验证）。

### 2.5 素材

- **[已验证]** 全盘常见位置（Steam 库、Games、WeGame、Epic、下载目录）未发现 `main.pak`，也没有 PvZ 安装。
- 结论：**无法在本机做"原版素材跑通"这一步**。需要你提供：`main.pak` + `properties/`（GOTY），以及 TV 版 / HD 版文件（如果可用）。
- 版权上没问题——这是你自己合法拥有的文件，仅本地开发用；分发时由玩家自备。

---

## 3. 源码审计（PvZ-Portable）

| 项 | 结果 |
|---|---|
| 版本 | `730dbce`（2026-11-14），默认分支 main，无 tag **[已验证]** |
| 规模 | 246 个 C/C++ 文件，108,240 行；仓库 5.4 MB **[已验证]** |
| 语言/标准 | C++20，`std::filesystem`/`std::thread`，UTF-8 内部统一 |
| 渲染 | SDL3 + OpenGL ES 2.0（GLSL ES 1.00），桌面回落 GL 2.1 **[已验证]** `platform/default/Window.cpp` |
| 音频 | SDL3_mixer + libopenmpt（.mo3）**[已验证]** |
| 依赖 | SDL3 ≥3.2.12、SDL3_mixer、libopenmpt、libpng、libjpeg-turbo、zlib **[已验证]** `CMakeLists.txt:128-139` |
| 许可证 | LGPL-3.0-or-later（代码），含 PopCap Framework 片段 **[已验证]** |
| 平台目标 | Linux/Windows/macOS/BSD/Haiku/Android/iOS/WASM/Switch；**无 OHOS** **[已验证]** README + CMakeLists |
| 平台层 | `src/SexyAppFramework/platform/{default,emscripten,switch}`——只有 3 个，说明加平台是"新增目录"而非改架构 **[已验证]** |
| 关键资源机制 | `main.pak`（magic `0xBAC04AC0`，数据 XOR 0xF7）；`properties/resources.xml` 资源清单；`properties/lawnstrings.txt` 文本；reanim/particle XML **[已验证]** |
| 存档 | `.v4` TLV（field id 表）+ 旧版原始内存 `.dat` 只读兜底 **[已验证]** `SaveGame.cpp:54, 1719, 2699` |
| 回放 | `.dmo` 输入流 + RNG 状态，版本不符仅告警 **[已验证]** |

---

## 4. 关键判断（含被推翻的假设）

### 4.1 ❌ "同名散文件覆盖 pak 里的卡片" 不成立，但有更好的落点

`PakInterface::FOpen` 先查 pak 记录表，命中就直接返回 pak 内容；散文件只在该路径不在 pak 时兜底（`PakInterface.cpp:215-258`）。所以把同名文件丢进资源目录**不会**覆盖 `main.pak` 里的贴图。**[已验证]**

**替代方案（三条，均已核到代码）**：

| 方案 | 机制 | 改动量 | 用途 |
|---|---|---|---|
| **A 清单重定向（推荐主线）** | `ResourceManager::ReparseResourcesFile()` 临时打开 `mAllowAlreadyDefinedResources`（`ResourceManager.cpp:589-600`），重复声明的 `Image/Sound` 会覆盖同 id 的 `mPath`（`ResourceManager.cpp:264-280`）。真实调用入口是 `LawnApp.cpp:1177`（`SexyAppBase::LoadResourceManifest()` 全仓库无调用者） | **约 3-10 行**，另需按 `rows/cols` 原样照抄 cel 元数据 | 按 `IMAGE_*` 逐条把资源指到我们的散文件；天然可回退 |
| **B 多 pak 后挂载优先（备选）** | `AddPakFile` 对重复 key 无条件重写记录（`PakInterface.cpp:191-198`），在 `SexyAppBase.cpp:3326` 后追加挂载一个 mod pak 即可让后者优先 | **1 行** | 整包素材（含 TV 版转换后的图）一次性替换 |
| **C 卡片覆盖表 + 绘制钩子** | 卡底 = `IMAGE_SEEDS` cel；卡面植物 = `IMAGE_PACKET_PLANTS` cel **或 reanim 实时渲染**（`SeedPacket.cpp:211-283`、`Plant.cpp:4160` 走 `DrawCachedPlant`） | **约 80-120 行** + 映射表 | HD 卡片逐张替换/A-B 验证/随时回退 |

> 注意两个坑：① 覆盖 `resources.xml` 时必须**原样照抄 rows/cols 等 cel 元数据**，否则图集切分错位；② 覆盖资源后要处理 `cache64/` 缓存失效（启动缓存里存了编译后的 reanim/definition），否则会读到旧数据。

### 4.1b TV 版素材：身份钉死了，但"直接当素材库"风险大

- **[已验证]** "TV 版" = **渡维科技（Transmension）移植自 Xbox 360 的安卓 TV/机顶盒版**（16:9、10 卡槽），社区"TV 改版/TV 触控版"都基于它二次修改。
- **[未验证]** 资源容器有两种互斥说法：`.TEX` 纹理页 vs 散装 XML+图片。`ImageLib` 只支持 `.png/.jpg/.gif/.tga`（`ImageLib.cpp:1124-1131`）——若为 `.TEX`，必须先转码。
- 即使转码成功，TV 版 UI 是 16:9 布局，而引擎是 800×600 4:3 绝对坐标 → **仍需按 `02-widescreen.md` 重排**。
- **建议**：M2 先做一次"TV 素材盘点 spike"（拿到你的文件后半天内可出结论），结论分三档：① 可转码且尺寸合适 → 直接做素材来源；② 可转码但风格/尺寸不匹配 → 只做布局参考，UI 自绘或用原版素材放大；③ 无法转码 → 纯布局参考。

### 4.1c HD 卡片：存在、被提取过，但只能自绘或本地使用

- **[已验证]** 社区存在把素材整体替换成 HD 的工程（如 `nasiftanjim/PVZHD`），说明 HD 卡贴图客观存在且被提取过；但它是**侵权衍生包，不能进我们的仓库/安装包**。
- **[未验证]** HD 卡片具体分辨率、与 TV 版风格是否匹配，需要一次实测（M4）。
- 结论：HD 卡片只能"本地逐张验证 + 自绘替代图"两条路；发版时不得携带。

### 4.2 宽屏不是"拉伸"，是三层改造

现状：逻辑画布固定 800×600（`LawnApp.cpp:129-130`），`UpdateViewport()` 硬编码 4:3 letterbox（`GLInterface.cpp:1244-1261`）。所以宽屏要同时改：视口/输入层、UI 锚点层、棋盘世界层（`WIDE_BOARD_WIDTH` 等），详见 `02-widescreen.md`。**[已验证]**

### 4.3 鸿蒙：工具链已验证，SDL3 已有官方 OHOS 后端（但未发布）

- **[已验证]** 本机 clang `OHOS (dev) 15.0.4`、`--target=aarch64-linux-ohos`、NDK 自带 CMake 3.28.2 + Ninja 1.13.2；sysroot 139 个 `.so`（EGL/GLESv2/v3/libnative_window/libohaudio/libace_napi/librawfile/libhilog 全在）；已实际编出 `ELF64 AArch64 DYN` 共享库并链接这些系统库，arm64-v8a 与 x86_64 双 ABI configure+build 均通过。
- **[已验证]** SDL3 `main` 有完整 OHOS 后端（`src/video/openharmony/` 16 文件 + `src/audio/ohaudio/`），commit `a24429c192`，2026-06-09 提交、09-15 合入，附 872 行官方文档 + 可直接复制的 DevEco 工程模板；**release-3.2.12 ~ 3.4.20 全部没有**。
- **[已验证]** PvZ-Portable 平台层极薄：只有 **6 个函数**（`MakeWindow` + 4 个输入函数 + `ProcessDeferredMessages`），全仓 SDS 引用 299 处、高度集中在 `platform/default/` 与 `sound/`；`main.cpp` 一行不用改（`SDL_MAIN_NEEDED` 会把 `main` 改名 `SDL_main`）。
- **推荐路线 A**：用 SDL3 main pin commit 构建 OHOS 后端，PvZ 几乎不改；路线 B（自写 `platform/ohos` 绕开 SDL）多花 18-26 人日、主要是重写 OHAudio mixer，性价比差。
- **人日**：到真机第一帧 13.5；到可交付测试包 26；含 30% 缓冲 33（单人串行），双人并行关键路径约 20。

### 4.4 改动会碰存档/回放

`.v4` 用 field id 表，追加字段安全；但旧 `.dat` 是原始内存 dump（`sizeof(Board)` 级别），加字段会让旧档失效——好在旧档只是"读进来迁移"的兼容路径。回放 `.dmo` 是输入流，规则变了会导致回放分歧，建议加 **ruleset marker**，跨规则集直接拒绝播放。**[已验证]** 行号见设计文档 §7。

### 4.5 安卓是当前最容易被忽视的阻塞

不是"有现成路径"就够：本机缺 SDK/NDK/JDK17，第一次搭环境 + 首次 Gradle 构建下载量大。**建议在 M1 期间并行推进**，不要等 Windows 全做完。

---

## 5. 玩法设计的结构化结果

已产出 `design/30-gameplay-design.md`（1345 行 / 62 张表）：
- **45 条植物改动**、**14 条僵尸改动**、**4 个新系统**（防具实体 SYS-A、地砖 SYS-B、紫卡 SYS-C、铲子升级 SYS-D）。
- 每个条目都有：原版行为 → 改动 → 依赖系统 → 明确度 → 真实代码落点（函数名 + 行号）。
- **50 个待确认问题**（Q-01 ~ Q-50），按"阻塞开发/影响体验/细节"分级。
- 设计冲突已登记并给合并方案：双发射手两分支、花盆重复、铁桶双资源、"精确双发射手"缺枚举、"莴苣"无对应植物等。
- **已确认决策**统一记录在 `design/31-decisions.md`（D-01 铁桶并行规则 ✅ 已由用户确认；D-02 是否从零重写 → 建议渐进自研，待确认）。

**最需要你拍板的 5 个**（详见 §6 与设计文档第 6 章）：
1. 紫卡的"部分蘑菇/豌豆/投手"具体名单 + 继承哪些属性（Q-01/Q-02）→ 紫卡全线阻塞
2. 玉米加农炮"单格迫击炮"的行为（射程/弹道/装填/伤害）（Q-04）→ 双格卡无法开工
3. 铁桶"固定次数"的**具体数值**，以及该规则是否也适用于铁门/橄榄球头盔（并行语义已确认，见 D-01）
4. "防具掉地上不受伤"与"掉地上可被植物摧毁"的边界：普通弹药是否削减地面防具（Q-10）
5. 防具实体化范围：铁门/报纸/梯子/雪橇/坚果头是否一并实体化（Q-19）→ 直接决定工作量

---

## 6. 待确认问题（阻塞级）

### A. 素材（阻塞 M1 实机验证 / M2 / M4）

| # | 问题 | 建议默认 |
|---|---|---|
| Q-A1 | 你的 GOTY 是哪个版本？（1.2.0.1073 EN / Steam 1096 / 中文 1056） | 1.2.0.1073 EN（上游最佳支持） |
| Q-A2 | TV 版具体是哪个版本/来源？资源是 pak、`.TEX` 还是散文件？（已确认它是渡维 X360 移植的安卓 TV 版） | 需你提供 APK/资源样本，我们做一次"TV 素材盘点 spike"（半天） |
| Q-A3 | HD 版是哪个平台（Android HD / iPad HD）？卡片能否导出？ | 先由工具侧验证，不可用就退回 TV 版/自绘 |
| Q-A4 | 能否把 `main.pak` + `properties/`（+ TV/HD 素材）放到 `D:\PvZModified\assets_private\`（gitignore，不入库）？ | 强烈建议，仅本地开发用 |

### B. 平台与分发（影响 M1/M5/M6/M7）

| # | 问题 | 建议默认 |
|---|---|---|
| Q-B1 | 鸿蒙目标设备与最低 API？（本机 SDK 是 API 26；设备可能是 4.x/5.x） | 以你手上真机为准，先跑通 API 26 模拟器 |
| Q-B2 | Android 最低版本与 ABI？（上游 minSdk 24 / arm64-v8a） | minSdk 24 + arm64-v8a，32 位 TV 盒子后置 |
| Q-B3 | 公开发布渠道？（GitHub Releases / 网盘 / 社区；是否上架应用商店） | 走社区/网盘，不上架（IP 审核几乎必拒） |
| Q-B4 | 是否接受**源码公开**（LGPL 强制）？仓库放 GitHub 还是 Gitee？ | 必须接受；GitHub + 镜像 |
| Q-B5 | Windows 发布形态：便携 zip 还是安装器？ | 便携 zip（先） |

### C. 设计与工程（影响 M3）

| # | 问题 | 建议默认 |
|---|---|---|
| Q-C1 | 改版是唯一规则，还是保留"经典模式"开关？ | 保留编译期经典模式，发布版只开改版 |
| Q-C2 | 缺失数值是否接受我先给一版"占位默认值"？ | 接受，全部集中在 `mods/data/*.json`，随时改 |
| Q-C3 | 是否要保留原版存档/回放兼容？ | 存档兼容（迁移），回放只保证同版本 |
| Q-C4 | 团队规模/投入方式？（决定里程碑工期） | 按 1 人全职估算，见 §7 |

---

## 7. 建议的下一步（M1，按优先级）

1. **补 Android 环境**（SDK 36 + NDK + JDK 17），并在 M1 内跑出第一个 APK。
2. ~~放素材~~ ✅ **已完成**：中文 GOTY `main.pak` 已放入 `officialArchive/` 并实测跑到中文主界面。
3. **转正工程结构**：源码从 `third_party/` 迁到 `src/`，建 `CMakePresets.json` 与三平台脚本。
4. **素材注入 spike**：先落"清单重定向"（方案 A，约 10 行）验证一张贴图可替换；TV 图直接当自研前端素材用（已确认 png 可用）。
5. **做鸿蒙最小 spike**：EGL 清屏 + 触摸 + 音频三件套，验证"这条路能走通"再排期。
6. **回答 §6 的 A/B 组问题**，解锁 M2/M3 排期。
7. **HD 卡片 spike**（可选并行）：写/找 RSB v3 解包器，解 1-2 张 `IMAGE_SEEDPACKET`，量分辨率并做 A/B。

---

## 8. 文档索引

| 文档 | 内容 |
|---|---|
| `01-tech-plan.md` | 总体架构、ADR、目录结构、里程碑、风险登记册、与原方案差异 |
| `02-widescreen.md` | 宽屏现状证据、三层改造、锚点清单、素材需求、验收矩阵 |
| `03-frontend-rewrite.md` | 主界面自研方案：范围 A/B/C、`FrontendScreen` 架构、JSON 布局、TV 素材拆解、F0-F4 与验收 |
| `10-build-windows.md` | Windows 构建实录（脚本/耗时/坑/产物） |
| `05-official-archive-inventory.md` | 官方素材盘点 + **实机运行验证**（中文 GOTY 跑通）、TV/HD 真实格式、字体与合规 |
| `04-tv-ui-inventory.md` | TV 版 APK 资产详表（F0，素材调研产出） |
| `20-asset-pipeline.md` | pak 格式、资源清单重定向、TV 版素材、HD 卡片验证流程、版权 |
| `21-ohos-port-plan.md` | 鸿蒙工具链、SDL3 现状、平台层方案、交叉编译、spike 与风险 |
| `design/30-gameplay-design.md` | 45 植物 + 14 僵尸 + 4 新系统规格、代码落点、50 个待确认问题 |
| `design/31-decisions.md` | 已确认决策记录（D-01 铁桶并行；D-02 从零重写评估） |
