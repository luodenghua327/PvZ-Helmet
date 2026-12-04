# 03 主界面重写/拼接方案（TV 版布局）

> 背景：用户明确——**只重写/拼接 TV 版的游戏主界面**，引擎与玩法继续基于 PvZ-Portable fork；不是从零重写整个游戏。
> 结论：这是**性价比最高**的一块自研工作：主界面不耦合玩法，能最早验证"宽屏布局 + TV 素材接入 + 自研 UI 层"三件事。
> 状态：方案稿，范围与素材待确认（见 §7）。

---

## 0. 摘要

1. **范围（已确认 C 档 · 全前端）**：标题/加载、主菜单、模式选择、选卡、商店、图鉴、结算、成就、制作人员——整层前端换成自研实现，按 TV 版 16:9 布局重排；**游戏内 HUD、关卡、玩法不动**。
2. **做法**：不改 `SexyAppFramework` 的渲染与 Widget 基座（`Graphics`/`WidgetManager`/`ButtonWidget` 继续用），新增 `src/ui/frontend/` 自研屏幕层 + **JSON 布局描述** + 素材 id 绑定；`LawnApp` 只在"创建/销毁屏幕"的入口处改为委托新前端（`ShowGameSelector/ShowTitleScreen/...`）。
3. **可回退**：保留原版 4:3 前端，编译期/命令行开关 `--classic-ui` 一键切回，便于对照和保底。
4. **工作量（全前端 C 档）**：约 **8-10 周**。按增量交付：A 档（标题+主菜单）2-3 周 → B 档（+模式选择/对话框）+2-3 周 → C 档（+选卡/商店/图鉴/结算/成就/制作人员）+3-4 周，每个增量都可玩、可回退。
5. **依赖（已确认）**：你有 TV 版 APK/解包目录 → F0 可做**真实资产盘点**（尺寸/切图/四态/格式），不再靠截图估。
6. **F0 实测进展（2026-11-19）**：TV 版图是**散装 png/jpg**（3943 张，68.8 MB），**无需转码**；背景/面板/图标可直接用，且全屏背景实测就是 **1280×720**（与目标画布 1:1）。但：①**主菜单是 reanim 场景**（`mainmenu.reanim` + 252 张分层 PNG，按钮是 reanim track 三态），拼接前要提取布局（B1）；②通用按钮缺 disabled 态（B2）；③TV `resources.xml` 比本引擎少 300 个 id → **只能挑图，不能整树替换**。综合档位 **B**，F0.5 约 2-3 人日。详见 `04-tv-ui-inventory.md`、`05-official-archive-inventory.md`。

---

## 1. 范围定义：先把"主界面"切清楚

PvZ 的"前端"其实是一串屏幕，分三档，**已确认目标为 C 档（全前端）**；实施时仍按 A→B→C 增量交付，保证每个阶段都能玩：

| 档位 | 包含屏幕 | 代码入口（现状） | 说明 |
|---|---|---|---|
| **A 最小** | 标题/加载、主菜单 | `TitleScreen.cpp`（489 行）、`GameSelector.cpp`（1255 行） | 打开游戏到"选模式"这一段 |
| **B 中间** | A + 模式选择（迷你游戏/解谜/生存列表）、选项/用户/继续对话框 | `ChallengeScreen.cpp`（706）、`NewOptionsDialog.cpp`（356）、`UserDialog/NewUserDialog/ContinueDialog`（~470） | 覆盖"从启动到进入关卡前"的完整流程 |
| **C 全前端 ✅ 目标** | B + 选卡、商店、图鉴、结算、成就、制作人员 | `SeedChooserScreen`（1059）、`StoreScreen`（1096）、`AlmanacDialog`（624）、`AwardScreen`（605）、`AchievementsScreen`、`CreditScreen`（1679） | 风格最统一；但与游戏内系统耦合，放在 A/B 之后做 |

**不进范围**：游戏内 HUD（种子栏/铲子/暂停菜单的布局仍走宽屏方案 `02-widescreen.md`）、关卡逻辑、植物/僵尸实现。

---

## 2. 现状盘点（代码级）

| 项 | 事实 | 位置 |
|---|---|---|
| 屏幕生命周期 | 每个屏幕是 `Widget` 子类，`LawnApp::Show*/Kill*` 负责 `make_unique` + `AddWidget` + `BringToBack` + `SetFocus` | `LawnApp.cpp:437-620`（`ShowGameSelector` / `ShowChallengeScreen` / `ShowSeedChooserScreen` …） |
| 主菜单按钮 | `GameSelector` 用 `MakeNewButton(...)` 创建若干个 `GameButton`，位置/多边形是**硬编码** | `GameSelector.cpp:63-200`（含 `mPolygonShape` 顶点） |
| 标题/加载 | `TitleScreen` 自带状态机（`TITLESTATE_*`），加载条、logo、按钮硬编码 | `TitleScreen.cpp:33-120+` |
| 渲染基座 | 所有屏幕用 `Graphics`（GLES2 立即模式）+ 资源 id（`Resources.h` 的 `IMAGE_*`） | `SexyAppFramework/graphics/Graphics.h` |
| Widget 基座 | `Widget`/`ButtonWidget`/`HyperlinkWidget`/`Dialog` 可复用 | `SexyAppFramework/widget/` |
| 资源注入 | 已确认可"清单重定向"把任意 `IMAGE_*` 指到散文件（见 `20-asset-pipeline.md` 方案 A）；也支持追加挂载 pak（方案 B） | `ResourceManager.cpp:589-600` |

**判断**：主界面重写的技术边界很干净——替换 `Widget` 子类 + `LawnApp` 的创建/销毁调用即可，不需要动 `Board/Plant/Zombie`。

---

## 3. 目标架构

```
LawnApp（保留）
 ├─ ShowTitleScreen() / ShowGameSelector() / ShowChallengeScreen() ...
 │     └─ 改为委托 → IFrontend::ShowScreen(ScreenId)
 │
src/ui/frontend/（新增，自研）
 ├─ Frontend.h/.cpp          # IFrontend 接口、屏幕注册表、转场
 ├─ FrontendScreen.h/.cpp    # 屏幕基类：Enter/Exit/Update/Draw/Input
 ├─ UILayout.h/.cpp          # JSON 布局：锚点/尺寸/层级/动画/交互
 ├─ UIImage.h/.cpp           # 图片控件（支持九宫格拉伸、锚点）
 ├─ UIButton.h/.cpp          # 按钮（normal/hover/pressed/disabled 四态）
 ├─ UIText.h/.cpp            # 文本（沿用 ImageFont/StringFile）
 └─ screens/
    ├─ TitleScreen.cpp       # 标题/加载（替换原 TitleScreen）
    ├─ MainMenu.cpp          # 主菜单（替换 GameSelector）
    ├─ ModeSelect.cpp        # 模式选择（替换 ChallengeScreen）
    ├─ SeedChooser.cpp       # 选卡（替换 SeedChooserScreen，C 档）
    ├─ Store.cpp             # 商店（替换 StoreScreen，C 档）
    ├─ Almanac.cpp           # 图鉴（替换 AlmanacDialog，C 档）
    ├─ Award.cpp             # 结算（替换 AwardScreen，C 档）
    ├─ Achievements.cpp      # 成就（C 档）
    ├─ Credits.cpp           # 制作人员（替换 CreditScreen，C 档）
    ├─ OptionsDialog.cpp
    └─ UserDialogs.cpp
mods/ui/frontend/
 ├─ main_menu.json           # 布局描述（可热改，不用重编）
 ├─ mode_select.json
 ├─ title.json
 └─ assets 映射表             # 逻辑 id → IMAGE_* / 散文件路径
```

### 3.1 布局描述用 JSON（数据驱动，不重编）

```jsonc
{
  "screen": "main_menu",
  "canvas": { "w": 1280, "h": 720 },
  "layers": [
    { "id": "bg", "image": "UI_TV_MAINMENU_BG", "anchor": "center", "size": [1280, 720] },
    { "id": "btn_adventure", "type": "button", "image": "UI_TV_BTN_ADV",
      "anchor": "left", "x": 60, "y": 180, "size": [320, 125],
      "states": { "hover": "UI_TV_BTN_ADV_HL", "pressed": "UI_TV_BTN_ADV_DN" },
      "action": "StartAdventure" },
    { "id": "btn_minigame", "type": "button", "image": "UI_TV_BTN_MINIGAME",
      "anchor": "left", "x": 60, "y": 315, "size": [320, 125], "action": "ShowMinigames" }
  ]
}
```

**为什么值得**：TV 版布局与 4:3 差异大，改一次锚点就要改代码的话，验证成本太高；JSON 让"调布局"变成改数据。

### 3.2 与宽屏方案的关系

- 本方案直接消费 `02-widescreen.md` 的 `LayoutContext`（逻辑画布 1280×720、安全区、锚点函数）。
- 主界面是 `LayoutContext` 的**第一个真实使用方**——做完这一层，游戏内 HUD 的锚点化（W2）就有现成范式。

### 3.3 与素材方案的关系

| 情况 | 做法 |
|---|---|
| TV 版主界面素材可提取、尺寸合适 | 直接用 TV 图：背景/按钮四态/logo，通过 `20-asset-pipeline.md` 的清单重定向或新 `IMAGE_UI_*` id 绑定 |
| TV 版素材不可提取 | 用 TV 版**截图**做布局参照，背景/按钮用原版素材放大 + 程序化九宫格重排，或自绘（自绘产物可随包分发） |
| TV 版素材风格与 HD 卡片搭不上 | 主界面先定 TV 风，HD 卡片只在游戏内/选卡验证，避免两套风格打架（`20` §7.4 的 A/B 判据） |

---

## 4. TV 版主界面的拆解方法（拿到素材后 0.5-1 天可完成）

1. **屏幕清单**：标题/加载、主菜单、模式选择、选项、用户管理、退出确认。
2. **每屏资产清单**：背景（整图/可平铺）、标题 logo、按钮（正常/悬停/按下/禁用）、图标（冒险、迷你游戏、解谜、生存、禅境花园、图鉴、商店、设置、退出）、装饰动画。
3. **坐标测量**：以 1920×1080 截图为准，量出每个元素矩形 → 换算到 1280×720 逻辑画布（×2/3）。
4. **交互映射**：TV 版按钮 → 原版功能（`StartAdventure`、`ShowMinigames`、`ShowPuzzle`、`ShowSurvival`、`ShowZenGarden`、`ShowAlmanac`、`ShowStore`、`ShowOptions`、`Quit`）；TV 版独有的入口（对战/账号）**先不实现**，占位或隐藏（见 §7 Q-5）。
5. **字体**：TV 版中文文案/字体与 GOTY 不同；建议短期沿用 `lawnstrings.txt` 文案 + 现成字体，后续再换。

---

## 5. 实施步骤与验收（C 档全前端，按人日估算）

| 阶段 | 内容 | 验收 | 预估 |
|---|---|---|---|
| **F0 盘点** | 解包 APK、产出 `mods/ui/frontend/assets-map.md`（逻辑 id ↔ 图 ↔ 尺寸 ↔ 锚点 ↔ 四态），并验证 TV 图能否直接用（格式/分辨率/风格） | 资产表齐全、无缺图；给出"TV 图直用 / 需重排 / 需自绘"的结论 | 1-2 人日 |
| **F1 框架** | `FrontendScreen`/`UILayout`/`UIButton`/`UIImage` + JSON 加载；接 `LayoutContext`；`--classic-ui` 开关 | 1280×720 空屏 + 可点击按钮；开关可切回原版前端 | 5 人日 |
| **F2 标题+主菜单（A 档）** | 替换 `TitleScreen`/`GameSelector`：加载条、logo、主菜单按钮、转场、音乐 | 从启动到选模式全流程可走；原版入口全部可用 | 6 人日 |
| **F3 模式选择+对话框（B 档）** | `ChallengeScreen` 列表、选项/用户/继续对话框 | 进入迷你游戏/解谜/生存/设置全流程 | 5 人日 |
| **F4 选卡+商店+图鉴（C 档）** | 三个高耦合屏幕：**保留原数据/逻辑，只替换视图与布局** | 选卡可正常选/取消/开战；商店可买；图鉴可翻 | 8 人日 |
| **F5 结算/成就/制作人员** | `AwardScreen`、成就页、滚动制作人员 | 结算流程、成就展示、Credits 完整 | 5 人日 |
| **F6 打磨与兼容** | 16:9/4:3/超宽、触屏、动画、截图对比、回归 | 验收矩阵通过（见 `02` §5） | 8 人日 |

**合计约 38-39 人日（≈ 8 周），含 20-25% 缓冲约 9-10 周。** 每个 F 阶段结束都可发版、可用 `--classic-ui` 回退。

**验收清单（每个屏幕都要过）**：
- 所有原版入口可达、行为一致（进入/返回/退出确认/存档读取）；
- 分辨率 {1280×720, 1920×1080, 2560×1080, 1280×800} 与 DPI {100%,150%,200%} 下不溢出、不错位；
- 鼠标 + 触屏都能点到（最小 44px 热区）；
- `--classic-ui` 能一键退回原版前端，且不影响存档；
- 缺图/缺 JSON 时有明确降级（占位图 + 日志），不黑屏。

### 5.1 C 档新增耦合点（先看清再动手）

| 屏幕 | 与什么耦合 | 重写策略 |
|---|---|---|
| 选卡 `SeedChooserScreen` | `SeedBank`/卡池、关卡配置、`.v4` 存档里的选卡状态 | **只换视图**：保留原数据模型与 `SeedBank` 逻辑，把布局/绘制搬进 `SeedChooser.cpp`，不要重写选卡规则 |
| 商店 `StoreScreen` | `Profile` 金币、已购物品、存档字段、解锁判定 | 只换视图与布局；购买逻辑复用 |
| 图鉴 `AlmanacDialog` | `PlantDef`/`ZombieDef`、`lawnstrings` 文案 | 只换布局与翻页交互；数据源不动 |
| 结算 `AwardScreen` | 奖励发放、成就解锁、存档 | 只换绘制与动画节奏，奖励逻辑复用 |
| 成就页 / Credits | 成就存档；Credits 用滚动文本/reanim | 数据驱动滚动列表重写，风险低 |

---

## 6. 风险

| 风险 | 影响 | 缓解 |
|---|---|---|
| TV 素材拿不到/切图困难 | F2 延期，退化为"原版素材重排" | F0 先盘点；准备截图+自绘方案 |
| TV 版 UI 图是 `.TEX` 纹理页，不能直接给 `ImageLib` 用 | 需要转码工具，F0 可能多 2-3 天 | F0 先判定格式；用 PVZ Studio/自写转码；转 PNG 后走清单重定向 |
| C 档屏幕与游戏内系统耦合（选卡/商店/图鉴） | 回归风险 | 只换视图不换逻辑（§5.1）；`--classic-ui` 逐屏可回退 |
| 主界面交互与 TV 版不一致（TV 有对战/账号入口） | 观感/功能争议 | 先按原版功能实现，入口可隐藏；见 Q-5 |
| 中文文案/字体不匹配 | 观感差 | 短期沿用 lawnstrings，字体二期替换 |
| `LawnApp` 屏幕切换与存档/用户管理耦合 | 回归风险 | 只替换"创建/销毁 + 绘制"，不动存档逻辑；F1 就加 `--classic-ui` |
| 与游戏内 HUD 风格不统一 | 两套 UI | 主界面先定风格，HUD 的锚点化沿用同套 `LayoutContext` 与九宫格规范 |

---

## 7. 待确认问题（含 2026-11-19 已确认答案）

| # | 问题 | 状态 / 结论 |
|---|---|---|
| Q-F1 | "主界面"按 **A / B / C** 哪一档做？ | ✅ **已确认 C 档（全前端）**；实施按 A→B→C 增量交付 |
| Q-F2 | TV 版主界面素材能提供到哪一步？ | ✅ **已确认有 APK / 解包目录**；F0 直接做真实资产盘点 |
| Q-F3 | 交互保真度：1:1 复刻 TV 版，还是"布局参考 TV、行为按原版"？ | ✅ **布局参考 TV、功能按原版**（入口/流程与原版一致） |
| Q-F4 | 是否保留 `--classic-ui`（原版 4:3 前端）作为回退？ | 建议**保留**（待你点头） |
| Q-F5 | TV 版独有的入口（对战模式/账号/签到等）是否出现？ | 按 Q-F3 结论**不做**；如要保留请单独指定 |
| Q-F6 | 主界面 BGM/音效：沿用原版，还是 TV 版替换？ | 建议**沿用原版**（素材风险最低），二期再评估 |
| Q-F7 | TV 版 APK 怎么给我？ | 放到 `D:\PvZModified\assets_private\tv\`（gitignore，仅本地用），或告诉我现有路径 |
