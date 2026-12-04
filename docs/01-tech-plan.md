# 01 总体技术方案

> 状态：方案稿。基于 `PvZ-Portable main @ 730dbce`（2026-11-14）源码核对，环境事实见 `00-prep-report.md`。
> 关联文档：`02-widescreen.md`（宽屏）、`10-build-windows.md`（构建）、`20-asset-pipeline.md`（素材）、`21-ohos-port-plan.md`（鸿蒙）、`design/30-gameplay-design.md`（玩法改动）。

---

## 1. 目标与边界

### 1.1 目标

| 编号 | 目标 | 验收口径 |
|---|---|---|
| G1 | 跨平台：Windows / Android / HarmonyOS 首发 | 三平台都能安装、启动、完整通关冒险模式 |
| G2 | 宽屏与大屏适配（16:9 为主，含平板/TV） | 见 `02-widescreen.md` 验收矩阵 |
| G3 | 素材升级：TV 版素材/界面为主，HD 卡片逐张验证 | 素材可替换、可回退、单卡 A/B 对比可复现 |
| G4 | 兼容原版关卡与素材包 | 原版 `main.pak` + `properties/` 直接可跑；关卡布局/流程不变 |
| G5 | 玩法改版（防具系统、紫卡、地砖、40+ 卡片改动） | 见 `design/30-gameplay-design.md` |
| G6 | 公开分发合规 | 仓库/安装包不含任何 EA/PopCap 版权素材；附 LGPL 源码与构建说明 |

### 1.2 明确不做

- 联机/多人：不做。
- HTML5/WASM 画面层：不做（上游有 wasm 目标，我们**不维护**，但保留代码不动）。
- Vulkan/裸写图形 API：不做，固定 SDL3 + OpenGL ES 2.0（桌面可回落 GL 2.1）。
- Scratch 式脚本编辑器：不做。植物/僵尸行为 = 固定 C++ 实现 + 数据表参数，不做运行时脚本。
- 平衡性调整：本阶段不处理（用户明确要求）。

---

## 2. 总体架构

```
┌────────────────────────────────────────────────────────────────────┐
│  工具链层  tools/  scripts/                                        │
│  素材解包/纹理转换/卡片校验/字体与 XML 校验/三平台构建              │
├────────────────────────────────────────────────────────────────────┤
│  内容层（可替换，不含版权物）                                       │
│  properties/ 覆盖清单 + mods/ 数据表（植物/僵尸/关卡参数）+ 素材包   │
├────────────────────────────────────────────────────────────────────┤
│  游戏核心层  src/Lawn/**  (Board / Plant / Zombie / Projectile ...) │
│  ★ 本项目的改动主要落在这里：防具实体、紫卡、地砖、卡片行为         │
├────────────────────────────────────────────────────────────────────┤
│  框架层  src/SexyAppFramework/**                                   │
│  Widget / Graphics(GLInterface→GLES2) / ResourceManager / Pak /    │
│  Sound(SDL3_mixer+libopenmpt) / 布局 LayoutContext（新增）          │
├────────────────────────────────────────────────────────────────────┤
│  平台层  platform/{default,ohos}                                   │
│  Win/Android: SDL3 直通   HarmonyOS: 新增 platform/ohos（EGL+输入） │
└────────────────────────────────────────────────────────────────────┘
```

**关键判断**：PvZ-Portable 的"逻辑/渲染分离"程度是**中等**——`Lawn` 层（游戏逻辑）与 `SexyAppFramework`（渲染/窗口）已经是两层，但 `Lawn` 里仍有大量 `Graphics*` 直接绘制调用（每个实体自己 `Draw`）。我们**不重写架构**，而是按以下边界渐进：

- 短期（M1-M3）：逻辑与绘制仍同文件，但**所有新增逻辑（防具、地砖、紫卡规则）放进不依赖 `Graphics` 的纯逻辑函数/结构**，便于单测和后续抽离。
- 中期（M4+，可选）：把"状态更新"与"绘制"函数分离（`Update*` / `Draw*`），为回放验证和自动化测试服务。
- 不追求"核心零依赖"的教科书式分层，投入产出比不划算。

---

## 3. 架构决策记录（ADR）

### ADR-001 以 PvZ-Portable 为基座，就地 fork

- **决策**：把 `third_party/PvZ-Portable` 作为**自有 fork**（保留 `upstream` remote 指向 `wszqkzqk/PvZ-Portable`），改动直接落在源码上，分支 `mod`。上游修复按需 cherry-pick。
- **理由**：玩法改动会深入 `Plant.cpp`/`Zombie.cpp`/`Board.cpp`（几十处），"外挂覆盖层"不可维护；而上游仍在活跃更新，保留 cherry-pick 能力有价值。
- **约束**：所有**可回上游**的通用修复（如平台层、构建）单独成 commit，标注 `[upstream]`，便于回馈。

### ADR-002 数据驱动用"参数表 + 固定行为"，不做脚本

- **决策**：植物/僵尸的**数值与开关**放数据表（JSON，见 §4）；**新机制**用 C++ 组件/分支实现。数据表只允许"参数 + 枚举"，不允许表达式/逻辑。
- **理由**：用户明确排除脚本编辑器；纯参数表足够覆盖"攻速/血量/费用/范围/开关"，复杂交互（防具状态机）必须写代码。

### ADR-003 素材注入三层机制（**修正用户原假设**）

用户原方案："利用 PvZ-Portable 虚拟文件系统回退机制，用同名散文件覆盖 TV 版 pak 中的对应卡片。"

**核对结论：不成立。** `PakInterface::FOpen` 先查 pak 记录表，命中即返回；散文件（loose file）只在 pak 里**没有**该文件时兜底（`src/SexyAppFramework/paklib/PakInterface.cpp:215-258`）。所以同名散文件不会覆盖 pak 内容。

**替代方案（三层，按优先级落地；均已核到代码并修正过入口）**：

| 层 | 机制 | 用途 | 改动量 |
|---|---|---|---|
| **A 清单重定向（主线）** | `ResourceManager::ReparseResourcesFile()` 临时开启 `mAllowAlreadyDefinedResources`（`ResourceManager.cpp:589-600`），重复声明的 `Image`/`Sound` 会覆盖同 id 的 `mPath`/属性（`ResourceManager.cpp:264-280`）。真实调用入口是 `LawnApp.cpp:1177`（`SexyAppBase::LoadResourceManifest()` **全仓库无调用者**） | 按 id 把任意 `IMAGE_*` 指到我们自己的散文件；逐条可回退 | **3-10 行 C++** + 一份 `mods/resources.override.xml`（cel 的 `rows/cols` 必须照抄） |
| **B 多 pak 后挂载优先（备选）** | `AddPakFile` 对重复 key 无条件重写记录（`PakInterface.cpp:191-198`）；在 `SexyAppBase.cpp:3326` 后追加挂载 mod pak 即后者优先 | 整包素材一次性替换（TV 版转码后的图可直接打成一个 pak） | **1 行 C++** |
| **C 卡片覆盖表（per-card）** | 卡片底框 = `IMAGE_SEEDS` 的 cel；卡面植物图标 = `IMAGE_PACKET_PLANTS` 的 cel **或 reanim 实时渲染**（`SeedPacket.cpp:211-283`、`Plant.cpp:4160` 的 `DrawCachedPlant`） | HD 卡片**逐张**替换/验证/回退；不污染原图集 | **~80-120 行 C++** + 映射表 + 全卡 PNG（含 reanim 卡） |

**结论**：A 是最省事的主线（数据驱动、零侵入），B 用于"整包素材"分发，C 才能实现"HD 卡片一张一张换"。**注意缓存**：覆盖素材后必须让 `cache64/`（reanim/definition 编译缓存）失效，否则会读到旧图。**[已验证]**

**素材来源现状（影响 M2 范围）**：TV 版 = 渡维（Transmension）移植自 X360 的安卓 TV 版（16:9），资源容器 `.TEX` 还是 png+xml 尚待实测；`ImageLib` 不支持 `.TEX`。因此 M2 的"TV 素材直采"必须先用一次 spike 判定，退路是"TV 布局参考 + 原版素材放大/自绘 UI"。

### ADR-004 宽屏：逻辑画布 + 锚点布局 + 视野扩展

见 `02-widescreen.md`。要点：逻辑画布 800×600 → 1280×720；渲染去 4:3 硬裁；UI 锚点化；草坪网格坐标不动；世界右边界（`WIDE_BOARD_WIDTH`）扩到画布宽度；保留 4:3 经典模式。

### ADR-005 平台策略：SDL3 为默认，鸿蒙走 SDL3 main + OHOS 后端

- Windows/Android：直接用上游 SDL3 路径（已有 Android Gradle 工程 `android/`）。
- HarmonyOS：**[已验证]** SDL3 `main` 已有官方 OHOS 后端（`src/video/openharmony/` + `src/audio/ohaudio/`，commit `a24429c192`，Outfit7 赞助），**推荐路线 A**：pin 该 commit 自建 SDL3，PvZ 平台层几乎不改（平台层只有 6 个函数，`main.cpp` 因 `SDL_MAIN_NEEDED` 一行不用改）。
  - **风险**：该后端**未进任何 release tag**（只在 main，版本线 3.5.0）→ 必须 pin + 季度复查；`SDL_ShowSimpleMessageBox` 在 OHOS 是 TODO（PvZ 缺素材弹窗会静默黑屏，需兜底）；模拟器下载/签名需华为账号 → 需真机。
  - **路线 B**（自写 `platform/ohos` 绕开 SDL 窗口/输入/音频）作为兜底，但多花 18-26 人日（主要是重写 OHAudio mixer），非必要不选。
- 详见 `21-ohos-port-plan.md`。

### ADR-006 构建：CMake 统一，三套预设

```
cmake --preset windows-x64      # MSVC + vcpkg (x64-windows-static)
cmake --preset android-arm64    # NDK toolchain, Gradle 外壳
cmake --preset ohos-arm64       # OHOS NDK toolchain (ohos.toolchain.cmake)
```
- 依赖统一走 vcpkg manifest（Windows/Linux/macOS）与 NDK toolchain（Android/OHOS）。
- 产物：Windows exe + 便携目录；Android APK/AAB；OHOS HAP。
- 一键脚本：`scripts/build-windows.ps1`（已交付）、`scripts/build-android.ps1`、`scripts/build-ohos.ps1`（鸿蒙阶段实现）。

### ADR-007 兼容与回放

- 新增机制会改变确定性回放（`.dmo`）与中局存档（`.v4`）。
- **决策**：新增字段一律**追加** TLV id（README 明确要求），不改变已有字段语义；回放文件带版本号，旧回放只允许在"经典模式"下播放。
- "经典模式"= 编译期开关 `PVZP_CLASSIC_RULES`（或运行时配置），原版规则全开、改版机制关闭。用于：回归对比、旧存档、素材验证。

### ADR-008 分发合规（LGPL + 版权素材分离）

- 代码：LGPL-3.0-or-later（继承上游），公开仓库必须包含完整源码、构建脚本、修改说明（LGPL §6/§4 要求），允许用户替换/重链接。
- 素材：**安装包与仓库均不包含** `main.pak`、`properties/`、TV 版纹理、HD 卡片、原版音频。启动时引导玩家导入自己的合法文件（Windows 目录选择 / Android SAF / OHOS 文件选择）。
- 自研素材（宽屏 UI 补图、图标、字体替代品、工具产物）单独放 `assets/`，明确授权（建议 CC-BY 4.0 或项目自带 LICENSE）。
- 界面/README 需写明：非官方、非商业、与 PopCap/EA 无关，玩家需自备正版文件。

### ADR-009 不全量重写；**主界面自研重排**，引擎与玩法继续 fork

> 背景：用户先问"是否可以参考源码从零开始制作"，随后明确：**只打算重写/拼接 TV 版的游戏主界面**。
> **最终决策**：引擎（`SexyAppFramework`/`PvzpLib`）、玩法与关卡（`Lawn`）**继续 fork，不重写**；**仅前端主界面层自研**（标题/主菜单/模式选择/对话框），按 TV 版 16:9 布局重排，方案见 `03-frontend-rewrite.md`。

**为什么这个切法是对的**：主界面不耦合玩法（替换 `Widget` 子类 + `LawnApp` 的 `Show*/Kill*` 委托即可），是自研代码收益最高的第一块；它同时验证"宽屏布局（`LayoutContext`）+ TV 素材接入（资源清单重定向）+ 自研 UI 层"三件事，而游戏内 HUD/关卡可以先不动。范围已确认为 **C 档全前端**（含选卡/商店/图鉴/结算/成就/Credits），按 A→B→C 增量交付，约 **8-10 周**。

**保留的渐进路线（原方案，作为后续可选）**：S1 抽 GameCore 边界 → S2 参数数据外置 → S3 逐模块替换 → S4 可选 clean-room。

**为什么不做全量重写（成本表，供参考）**：

| 区域 | 文件数 | 行数 | 从零重写要付的成本 |
|---|---|---|---|
| `src/Lawn`（玩法/关卡/实体） | 89 | 59,281 | 45 植物、14 僵尸行为 + **原版 50 关/小游戏/解谜/生存的关卡定义**。关键：**关卡数据是代码内的表/流程，不在素材里**（`Board.cpp` 的 `InitLevel`、`Challenge.cpp` 的模式定义）→ 重写等于把原版关卡重录一遍，还要保证"尽量保持原版" |
| `src/SexyAppFramework`（窗口/渲染/UI/资源/音频/存档/回放） | 123 | 29,232 | pak+XOR 资源层、GLES2 渲染、Widget 系统、字体/XML、SDL3_mixer+libopenmpt、`.v4` 存档、`.dmo` 回放、`users.dat` 兼容——这些是纯工程量，重写没有玩法收益 |
| `src/PvzpLib`（reanim/粒子/定义） | 27 | 10,119 | reanim 骨骼动画运行时、粒子系统、Definition 解析；格式可参考，但运行时得自己写 |

**估算**：clean-room 从零 ≈ **8-14 人月**（不含三平台移植与 45 张卡改动）；fork 路线 ≈ **4.5-6 人月**。从零还会让"鸿蒙首发"排期翻倍。

**渐进自研路线（后续可选，不承诺；主界面是 S3 的第一块，已在 `03-frontend-rewrite.md` 立项）**：

| 阶段 | 动作 | 产出 | 何时仍可发版 |
|---|---|---|---|
| S0 | fork 跑通（已到 M0）、宽屏 + 素材 + Android | 可玩版本 | ✅ 全程可发版 |
| S1 | 抽 GameCore 边界：逻辑更新与绘制分离，定义 `IGameCore` 接口 | `src/core/` 不依赖 `Graphics` | ✅ |
| S2 | 数据外置：植物/僵尸/防具/关卡参数 → `mods/data/*.json`（从代码中 dump 一次） | 数据驱动 | ✅ |
| S3 | 模块替换：先 UI/宽屏布局层（收益最大）→ 再关卡/玩法层 → 渲染层（可选） | 自有实现占比逐季上升 | ✅ 每步可回退 |
| S4（可选） | 若届时要脱离 LGPL：以已有自研模块为起点做 clean-room | 完全自有代码 | ✅ |

**法律备注**：照抄/改写 PvZ-Portable 代码 → 仍受 LGPL-3.0-or-later（须开源，用户已接受）；完全独立实现 → 不受 LGPL，但**素材与玩法 IP 仍属 EA**，分发边界不变（见 ADR-008）。因此"从零"买的不是版权自由，主要只是架构自由度。

---

## 4. 数据与目录设计

### 4.1 数据表（mods/data/）

```jsonc
// mods/data/plants.json  —— 只放参数与开关，不含逻辑
{
  "SEED_PEASHOOTER":  { "sunCost": 100, "onHitSun": 5, "armorDamageScale": 1.0 },
  "SEED_SNOWPEA":     { "splashRadius": 1, "splashSlow": 0.5, "freezeMs": 800 },
  "SEED_SUNSHROOM":   { "allowOverlap": true, "sunOnPlant": 15, "lifetimeMs": 2000 }
  // ...
}
```
```jsonc
// mods/data/armor.json —— 防具定义（防具实体化后的核心表）
{
  "ARMOR_PAIL":    { "hp": 1100, "weight": 1.0, "floatOnWater": false, "pickupable": true,  "hitsToDrop": 8, "destroyableInAir": true },
  "ARMOR_CONE":    { "hp": 370,  "weight": 0.8, "floatOnWater": false, "pickupable": true,  "hitsToDrop": 3, "destroyableInAir": true },
  "ARMOR_HELMET":  { "hp": 1400, "weight": 1.2, "floatOnWater": false, "pickupable": false, "hitsToDrop": 0, "destroyableInAir": true },
  "ARMOR_DIVING":  { "hp": 100,  "weight": 0.5, "floatOnWater": true,  "pickupable": true,  "hitsToDrop": 0, "destroyableInAir": true }
}
```
```jsonc
// mods/data/purple_cards.json —— 紫卡规则
{
  "SEED_GATLINGPEA": { "slotCost": 1, "requiresBase": false, "basePlants": ["PEASHOOTER","REPEATER","SNOWPEA"], "inherit": ["attackSpeed","damage","projectile"] },
  "SEED_COBCANNON":  { "slotCost": 2, "modes": { "single": "MORTAR", "double": "COBCANNON" } }
}
```

### 4.2 目录结构（目标态）

```
PvZModified/
├─ docs/                        # 本套准备文档
├─ src/                         # ← fork 后的 PvZ-Portable 源码（Lawn/SexyAppFramework/PvzpLib）
├─ src/ui/frontend/             # ← 自研前端主界面层（见 03-frontend-rewrite.md）
├─ mods/ui/frontend/*.json      # 主界面布局描述
├─ android/  ohos/              # 平台外壳工程
├─ mods/
│  ├─ data/*.json               # 参数表
│  ├─ override/                 # 素材覆盖（不入库/不入包）
│  └─ cards/<SEED>/xxx.png      # HD 卡片覆盖（不入库/不入包）
├─ assets/                      # 自研素材（可分发）
├─ tools/                       # 解包、纹理转换、卡片校验
├─ scripts/                     # 构建、打包、素材检查
└─ CMakeLists.txt  CMakePresets.json
```

> 当前仍是 `third_party/PvZ-Portable` 布局；M1 结束时执行"转正"：把源码移到 `src/`，`third_party` 只留 submodule 或删除，并清理 git 历史（D 盘现有深度 1 的 clone，转正前要重新取全历史）。

---

## 5. 玩法改动落地策略（详见设计文档）

| 批次 | 内容 | 依赖 | 预估 |
|---|---|---|---|
| P1 基础框架 | 防具实体（Armor 类 + 掉落/漂浮/拾取/击退状态机）、通用伤害管线改造 | 无 | 2-3 周 |
| P2 卡牌改写 | 紫卡（种植/继承/双格）、铲子升级/阳光地砖、回血地砖 | P1 | 2 周 |
| P3 单卡批 | 40+ 张植物逐一改造（按"无依赖→依赖防具→依赖紫卡"排序） | P1/P2 | 3-4 周 |
| P4 僵尸批 | 路障/铁桶/舞王/撑杆/巨人/矿工/气球/潜水/变体 | P1 | 2 周 |
| P5 帧同步打磨 | 动画/音效/UI 提示、回放回归 | P1-P4 | 1-2 周 |

原则：**每个机制先写"纯逻辑 + 单元测试"再接触渲染**；每批改动配 `mods/data` 参数，便于调参与回退。

---

## 6. 里程碑

| 里程碑 | 内容 | 验收 | 预估 |
|---|---|---|---|
| **M0 准备**（当前） | 环境/源码/构建验证、方案文档、待确认问题 | 本文档集 + Windows 可执行文件 + 问题清单 | 完成中 |
| **M1 骨架跑通** | fork 转正、CMake 预设、三平台可构建（鸿蒙先出"能启动的空壳"）、原版素材加载、16:9 视口层、经典/改版开关 | Windows 上用自己素材跑通原版第 1 关；Android 出 APK；OHOS 出可启动 HAP | 2-3 周 |
| **M2 素材与宽屏** | A/B/C 素材注入、TV 版容器盘点与素材接入（或降级为布局参考）、宽屏锚点 6 屏、棋盘视野、4:3 兼容 | 16:9 下主流程界面正常；单张贴图可替换且可回退；TV 素材路线有明确结论 | 3-4 周（TV 素材路线不定则 +1 周） |
| **M3 玩法 v1** | P1 防具 + P2 紫卡/地砖 + P3/P4 主要卡片 | 设计文档中"明确"项全部实现；原版关卡可通关 | 6-8 周 |
| **M4 HD 卡片验证** | 提取 1-2 张 HD 卡片、L3 覆盖、风格 A/B、结论 | 有对比截图与结论报告（继续/退回 TV 版） | 3-5 天 |
| **M5 Android 打磨** | 触控、SAF 素材导入、性能、打包发布流程 | 真机可玩、素材导入顺畅 | 1-2 周 |
| **M6 鸿蒙移植** | pin SDL3 main 的 OHOS 后端、DevEco 工程、输入/音频、素材导入、HAP 打包 | 鸿蒙真机可玩 | 26-33 人日（约 5-7 周，独立阶段） |
| **M7 发布准备** | 合规检查、素材分离、安装器/说明、公开仓库 | 发布包不含版权素材；LGPL 合规 | 1 周 |

**总工期粗估（单人全职）**：18-25 周。其中鸿蒙 26-33 人日是独立阶段；素材管线（M2）和玩法量（M3）是两个最大变量。

---

## 7. 风险登记册

| # | 风险 | 概率 | 影响 | 缓解 |
|---|---|---|---|---|
| R1 | SDL3 OHOS 后端未进 release、`SDL_ShowSimpleMessageBox` 未实现 | 高 | 中 | pin main commit 自建 + 季度复查；缺素材提示改成游戏内 UI/日志；真机验证 |
| R1b | 没有鸿蒙真机/华为开发者账号 | 高 | 高 | 尽早落实真机与签名；模拟器不能作为兜底 |
| R2 | 防具实体化改动面大，牵连伤害/动画/存档 | 高 | 高 | 先建 Armor 实体 + 单测；伤害管线统一入口；逐批合入 |
| R3 | TV 版素材尺寸/切片与 GOTY 不同，布局对不上 | 中 | 高 | 先做素材盘点（M2 前置）；锚点布局留可配置数值 |
| R4 | HD 卡片不可提取或风格不搭 | 中 | 中 | M4 快速验证，失败退回 TV 版（有明确退路） |
| R5 | 40+ 卡片改动工期失控 | 高 | 中 | 数据表 + 优先级排序；"明确"项先做，"待确认"项阻塞 |
| R6 | 上游更新导致合并冲突 | 中 | 中 | fork 分支 + 改动分区；每月 cherry-pick 一次 |
| R7 | 版权合规疏漏（打包了原版素材） | 中 | 严重 | CI 脚本扫描安装包；素材目录默认 gitignore；发布前人工 checklist |
| R8 | Android 无本机 SDK/NDK，首次配置耗时 | 高 | 低 | M1 前安装 cmdline-tools + NDK（见 00 文档） |
| R9 | 高 DPI/触屏坐标偏移 | 中 | 中 | 输入映射集中；加点击回归脚本 |
| R10 | 宽屏导致难度隐性变化 | 高 | 低 | 记录差异，参数可调；本阶段不管平衡 |

---

## 8. 与用户原方案的差异（需确认）

| 用户原方案 | 核对结果 | 建议 |
|---|---|---|
| "同名散文件覆盖 pak 里的卡片" | **不成立**（pak 优先） | 改为 L2 override 目录 + L3 卡片覆盖表（见 ADR-003） |
| "付费 HD 不作为整套素材来源，只补卡片" | 可行，但卡片是图集 cel，不是独立文件 | L3 机制 + 逐张验证流程 |
| "以 TV 版布局做宽屏" | 方向正确，但上游是 4:3 硬裁 + 800×600 逻辑坐标；且 TV 版（渡维 X360 移植的安卓 TV 版）容器/尺寸待实测，UI 图不能直接套 | 布局参照 TV 版，代码按三层改造（见 02）；素材路线先 spike 再定 |
| "鸿蒙 NDK 编译 + SDL 窗口/输入/音频对接" | 本机 DevEco 26 + OHOS NDK 已就位；SDL3 鸿蒙后端待确认 | 见 21 文档，建议独立 platform 层兜底 |
| "公开分发不带版权素材" | 与 LGPL 不冲突，但**源码必须公开** | 仓库结构、CI 扫描、玩家自备引导（见 ADR-008） |
