# 04 · TV 版 APK 资产盘点（F0）

- 输入：`D:\PvZModified\officialArchive\PvZ-TV触控版_V1.1.5.Apk`（149,258,696 B，标准 ZIP，头 `50 4B 03 04`）
- 解包：`D:\PvZModified\build\f0\tv-apk\`（`build/` 已在 `.gitignore`，**素材不入库**）
- 原则：**只统计文件名/格式/像素尺寸/体积等元数据，不在本文件贴任何游戏画面**；素材为用户合法拥有的正版文件，仅本地分析。
- 标注：`[已验证]` = 本次实测（命令/文件头/解析结果）；`[推测]` = 由已验证数据推导。
- 关联：`docs/02-widescreen.md`（1280×720 逻辑画布）、`docs/03-frontend-rewrite.md`（JSON 布局 + `mods/ui/frontend/`）。

---

## 0. 结论速览

| # | 结论 | 等级 |
|---|---|---|
| 1 | **TV 版不是 `.TEX`，也不是 `.pak`**：资源是与 GOTY 同构的**散装资源树** `assets/files/{images,reanim,particles,sounds,music,data,properties,compiled}`。全树 **0 个 `.pak`、0 个 `.tex`、0 个 `.reanim` XML**。 | `[已验证]` |
| 2 | **`Layout.xml` 不是布局文件**，是 43 行的**属性覆盖表**（选项对话框字号/偏移、商店 8 个植物卡偏移缩放）。**真正的前端布局在 `menu/*.menu.txt` 脚本 + `reanim/mainmenu3/mainmenu.reanim` 里**。 | `[已验证]` |
| 3 | **主菜单是"reanim 场景"，不是一张背景图**：`mainmenu.reanim.compiled` 解压后 **7,995,957 B / 232 条 track / 175 处图片引用**，配合 `reanim/mainmenu3/` 的 **252 个分层 PNG（8.71 MB）**。按钮是 reanim track（idle/selected/pressed 三态），不是独立按钮图。 | `[已验证]` |
| 4 | **全屏背景类素材是原生 1280×720**：`titlescreen.jpg`、`Challenge_Background.jpg`、`Store_Background.jpg`、`Almanac_*Back.jpg` 全部 1280×720 —— 与目标逻辑画布 **1:1**，不需要缩放。 | `[已验证]` |
| 5 | **中文可用**：`properties/LawnStrings.txt` 含 **19,264 个汉字**；12 个位图字体（`data/*.txt`+`.png`）每个都内置 **1,435–2,870 个汉字**字形表。无 TTF，全部是 PopCap ImageFont 位图字体。 | `[已验证]` |
| 6 | **按钮四态不全**：normal/hover/pressed 三态基本齐全，`disabled` 只有少数（`flowerdisabled`、`SeedChooser_Button_Disabled`、`Store_Next/PrevButtonDisabled`），通用九宫格按钮族**没有** disabled 态 → 需派生。 | `[已验证]` |
| 7 | **档位：B（需少量转码/补齐）**，细分：背景/面板/图标 **A 可直用**；主菜单 **B1 需提取布局**；按钮 **B2 需补 disabled**。估计 **F0.5 ≈ 2–3 人日** 可产出完整 `assets-map.md` + JSON 骨架。 | `[推测]` |

---

## 1. APK 结构与元数据

### 1.1 AndroidManifest（二进制 AXML，本次自写解析器解出）

| 键 | 值 | 说明 |
|---|---|---|
| `package` | `com.trans.pvztv` | 与 TV-1.1.5 系一致 |
| `versionName` / `versionCode` | `1.1.5` / `2` | |
| `minSdkVersion` / `targetSdkVersion` / `compileSdkVersion` | `13` / `33` / `33` | Android 13 编译 |
| `application` | `resizeableActivity="true"` | 支持自由窗口/异形屏 |
| 启动 Activity | `com.transmension.mobile.EnhanceActivity`，`screenOrientation="6"`（sensorLandscape） | 强制横屏 |
| 其他 Activity | `SetActivity` / `SetActivityEntrance` / `MainActivity` / `ButtonSetActivity` / `KeyboardSetActivity`（均在 `com.transmension.mobile`） | 设置/按键/键盘映射入口 |
| meta-data | `android.max_aspect`、`android.app.shortcuts` | 宽高比与桌面快捷方式 |

`[已验证]` 引擎实际在 `lib/armeabi-v7a/libGameMain.so`（6.62 MB）；`libHomura.so`(0.93 MB) 是触控版的 hook 框架；`libfmodex.so`(1.00 MB) 是 FMOD 音频。

### 1.2 顶层目录树（2–3 层 + 体积）

```
PvZ-TV触控版_V1.1.5.Apk (149.3 MB) → 解包后 4,588 文件 / 166.86 MB
├─ AndroidManifest.xml (4,048 B, AXML)
├─ classes.dex (194,876 B)
├─ resources.arsc (20,400 B)
├─ res/                       25 文件，混淆名（0g.png/S4.png/dE.xml…=启动器/设置层资源，非游戏 UI）
├─ lib/armeabi-v7a/           5 个 .so，共 9.76 MB（无 arm64/，纯 32 位 ARM）
└─ assets/
   ├─ defaultSetting.xml      2.4 KB（触控版设置，中文注释）
   ├─ userdata.zip            29 个存档模板
   ├─ levels/                 3 个难度 XML：levels-normal(69 KB)/middle(23 KB)/hard(24 KB)
   ├─ paks/                   6 个**可选贴图包** ZIP，共 7.7 MB（不是游戏资源容器，见 §6.4）
   └─ files/                  ★ 游戏资源根，4,541 文件 / 140.11 MB
      ├─ images/        522 文件  33.07 MB（477 png / 34 jpg / 7 gif / 1 dat）
      ├─ reanim/        2,835    28.38 MB（2,579 PNG + 2 JPG + mainmenu3/ 252 PNG）
      ├─ sounds/        199      31.11 MB（ogg + 3 个 .xm 音乐模块，mainmusic.xm 20.8 MB）
      ├─ music/         12       21.46 MB（.ogg 关卡 BGM）
      ├─ compiled/      287       1.86 MB（reanim 175 + particles 109 + mainmenu3/ 3）
      ├─ data/          49        8.45 MB（24 组位图字体 .png+.txt，含 CJK 字形表）
      ├─ particles/     82        0.63 MB（仅 PNG 素材，无 XML 源）
      ├─ properties/    10        0.36 MB（resources.xml/LawnStrings.txt/Layout.xml/levels.xml…）
      ├─ addonFiles/    534      14.58 MB（触控版附加层：ZombatarWidget 306 图 + 成就图 + 字体）
      ├─ menu/          6        0.02 MB（.menu.txt 前端布局脚本）
      └─ *.xml/ini/version      manifest.xml、metrics.xml、updateService.xml(190 KB)、updateclient.ini、version
```

`[已验证]` 解包命令：`System.IO.Compression.ZipFile::ExtractToDirectory`（重名条目 `res/S4.png` 会抛异常，改为逐条 `ExtractToFile(...,$true)` 后补全）。

### 1.3 资源容器结论（回答"是 pak 还是散装"）

- **散装**。全树 `Get-ChildItem -Recurse -Include *.pak,*.tex` 结果为空；资源以 PNG/JPG/OGG 原始文件 + `compiled/*.compiled` 缓存直接躺在 `assets/files/` 下。`[已验证]`
- **无 `0xBAC04AC0` magic**（不适用：没有 pak；对全树每个文件的前 4 KB 扫描 `c0 4a c0 ba`，0 命中）。`[已验证]`
- 唯一的二进制容器是 `compiled/`：格式 = `[u32 0xDEADFED4][u32 解压后大小][zlib 流]`，**外层封装与 PvZ-Portable 的 `CompressedDefinitionHeader` 完全一致**（`src/PvzpLib/Definition.cpp:1240-1248` 的 `mCookie = 0xDEADFED4` + `compress()`）。样例 `compiled/particles/Award.xml.compiled` 头 8 B = `d4 fe ad de d7 1b 00 00`，`78 9c` 起始 zlib。`[已验证]`
- `assets/files/updateService.xml` 是官方更新清单：**1,587 条 `<file path md5sum>`**，可直接当"资源清单校验表"用（例如核对某图是否为原版）。`[已验证]`

---

## 2. 前端布局的真相（最重要的一节）

### 2.1 `properties/Layout.xml` 实为属性覆盖表（推翻"宽屏布局定义"假设）

`[已验证]` 全文 43 行，只有 3 类内容：

| 类型 | 例子 | 含义 |
|---|---|---|
| `OPTION_DLG_*` | `OPTION_DLG_LABEL_FONT_SCALE=1.0`、`OPTION_DLG_SLIDER_LABELS_OFFSET_X=186`、`OPTION_DLG_CHECKBOX_LABELS_OFFSET_X=274` | 选项对话框标签偏移/字号 |
| `STORE_USE_*_IMAGE_LABEL` | `false`×3 | 商店"ComingSoon/SoldOut/ExtraSlot"文案标签开关 |
| `STORE_<植物>_X/Y_SHIFT + _SCALE` | 8 组（WinterMelon/Cattail/GoldMagnet/SpikeRock/CobCannon/GatlingPea/TwinSunflower/GloomShroom） | 商店里升级植物的图标微调 |

→ **没有任何屏幕坐标/画布尺寸/锚点定义**。前端 JSON 不能从它生成。

### 2.2 真正的布局系统：`menu/*.menu.txt` + `ReanimTrackWidgetAnimator`

`[已验证]` `assets/files/menu/` 6 个文件：`MainMenu.menu.txt`(8.8 KB)、`HelpMenu.menu.txt`(7.6 KB)、`VSResultsMenu.txt`(2.9 KB)、`VSSetupMenu.txt`(1.3 KB)、`VSSetupControllers.txt`(0.8 KB)、`VSSetupSides.txt`(3.2 KB)。这是 PopCap 主机版(Wii/X360)的 **widget 脚本语言**，`MainMenu.menu.txt` 结构：

```
DefineWidgetIds ( START_ADVENTURE_BUTTON, ADVENTURE_BUTTON, MORE_WAYS_BUTTON, HOUSE_BUTTON,
  ACHIEVEMENTS_BUTTON, HELP_AND_OPTIONS_BUTTON, UNLOCK_BUTTON, RETURN_TO_ARCADE_BUTTON, MORE_BUTTON,
  BACK_STONE_BUTTON, VS_BUTTON, VS_COOP_BUTTON, MINI_GAMES_BUTTON, SURVIVAL_BUTTON, PUZZLE_BUTTON,
  BACK_POT_BUTTON, STORE_BUTTON, ZEN_BUTTON, ALMANAC_BUTTON, MAIL_BUTTON, HELP_BAR );   // 21 个 id = 20 按钮 + HELP_BAR（HELP_BAR 的 AddWidget 被注释）
AddWidget MainMenuButtonWidget <ID>;
  SetImage        'reanim/mainmenu3/<track>';
  SetOverImage    'reanim/mainmenu3/<track> selected';
  SetDownImage    'reanim/mainmenu3/<track> pressed';
  SetDisabledImage 'reanim/mainmenu3/flowerdisabled';   // 仅 ACHIEVEMENTS/UNLOCK 有
  SetGameLinks <上> <右> <下> <左>;                       // 手柄四向导航图
  AddAnimator WIDGET_ANIMATION_IDLE ReanimTrackWidgetAnimator (<idle>,<over>,<down>);
```

**21 个按钮 → 三态 track 名**（`[已验证]`，逐条抄自脚本，可直接作为前端"按钮态绑定表"）：

| 分组 | 按钮 id | idle track | hover | pressed | disabled |
|---|---|---|---|---|---|
| 主场景 | START_ADVENTURE_BUTTON | `start adventure` | `start adventure selected` | `start adventure pressed` | — |
| | ADVENTURE_BUTTON | `adventure` | `adventure selected` | `adventure pressed` | — |
| | MORE_WAYS_BUTTON | `more ways` | `more ways selected` | `more ways pressed` | — |
| | HOUSE_BUTTON（排行） | `leaderboards button` | `leaderboards selected` | `leaderboards pressed` | — |
| | ACHIEVEMENTS_BUTTON | `achievements` | `achievements selected` | `achievements pressed` | `flowerdisabled` |
| | HELP_AND_OPTIONS_BUTTON | `help` | `help selected` | `help pressed` | — |
| | UNLOCK_BUTTON | `unlock` | `unlock selected` | `unlock pressed` | `flowerdisabled` |
| | RETURN_TO_ARCADE_BUTTON | `return` | `return selected` | `return pressed` | — |
| | MORE_BUTTON | `more` | `more selected` | `more pressed` | — |
| 墓地场景 | BACK_STONE_BUTTON | `back stone button` | `back stone selected` | `back stone pressed` | — |
| | VS_BUTTON | `vs button` | `vs selected` | `vs pressed` | — |
| | VS_COOP_BUTTON | `vs coop` | `vs coop selected` | `vs coop pressed` | — |
| | MINI_GAMES_BUTTON | `minigames button` | `minigames selected` | `minigames pressed` | — |
| | SURVIVAL_BUTTON | `survival button` | `survival selected` | `survival pressed` | — |
| | PUZZLE_BUTTON | `puzzle button` | `puzzle selected` | `puzzle pressed` | — |
| 车库场景 | BACK_POT_BUTTON | `back ball button` | `back ball button selected` | `back ball button pressed` | — |
| | MAIL_BUTTON | `mail button` | `mail selected` | `mail pressed` | — |
| | STORE_BUTTON | `shop button` | `shop selected` | `shop pressed` | — |
| | ALMANAC_BUTTON | `almanac button` | `almanac selected` | `almanac pressed` | — |
| | ZEN_BUTTON | `zengardenbutton` | `zengardenbutton selected` | `zengardenbutton pressed` | — |

`[已验证]` 注意：`MainMenu.menu.txt` 共 22 处 `AddWidget`，其中 `COOP_BUTTON` 与 `HELP_BAR` 两段被 `#` 注释 → **实际启用 20 个按钮**；`SetGameLinks` 给出的四向图可**直接转成我们 JSON 的手柄/键盘导航关系**。

### 2.3 主菜单 = 单个 reanim 场景（坐标在这里面）

`[已验证]` `compiled/reanim/mainmenu3/mainmenu.reanim.compiled`：
- 压缩 102,898 B → 解压 **7,995,957 B**（zlib 校验通过，`usize` 一致）
- 解压后读出的数字与 reanim 语义吻合：`offset 8` = **232**、`offset 12` = **12.0f**（PvZ 系列 reanim 标准帧率 12 fps，PvZ-Portable `Reanimator.cpp` 也按 12 fps 解释）→ `[已验证]`（数值吻合；"232 = track 数"属强推断，非严格证明）
- 内含 **344 个带 `/` 的字符串**（175 个 `.PNG` 图片引用 + 169 个无扩展名图片引用；后者含少量二进制噪声串），主体形如 `reanim/mainmenu3/CLOUDS1`、`reanim/mainmenu3/ADVENTURE`（全大写）；另有 **258 个 track 名**候选，如 `adventure0`、`adventure pressed0`、`adventure selected0`、`almanac plant 10`、`ambient animation 1 grass0`、`anim_adventure_exit_iris_pos0`（末尾数字为二进制字节被字符串匹配吞入，非名称本身）。
- 同目录还有 `mainmenu_sky.reanim.compiled`(17 KB)、`mainmenu_sky2.reanim.compiled`(2.5 KB, 5 tracks)
- 场景素材：`reanim/mainmenu3/` **252 个 PNG，8.71 MB**（如 `clouds1.png` 1717×576、`Hill.png` 1344×295、`sun light.png` 1282×658、`Main hill.png` 832×178、`House.png` 585×376、`table copy.png` 977×281、`start adventure.png` 243×138）

**结论**：TV 主菜单不是"一张 1280×720 背景 + 一堆按钮图"，而是 **232 条轨道组成的动画场景**（视差云、阳光、乌鸦、按钮各占 track）。因此：

- 要做"像素级还原布局" → 必须拿到每个 track 每帧的 `x/y/sx/sy/angle/alpha/image`；
- 但**按钮不需要还原每个 track 的全部细节**：我们的前端只需"按钮矩形 + 三态图"。

**布局坐标的两条提取路线**（F0.5 决策点）：

| 路线 | 做法 | 精度 | 估计 | 风险 |
|---|---|---|---|---|
| **(a) 解析 compiled payload** | 按 PvZ-Portable 的 DefMap（`Definition.cpp:142-169`：track→{name,transforms[]}，transform→{x,y,kx,ky,sx,sy,f,a,image,font,text}）写解析器，按 track/首帧导出坐标 | **像素级精确** | 1–2 人日 | ✅ **2026-11-19 已完成**：布局是 `schema占位 + ReanimatorDefinition(ARM32) + i32 trackStructSize=20 + tracks + i32 transformStructSize=48 + transforms + 每 transform 6 个 length-prefixed string`，工具 `tools/tv-reanim-decode.py`（读完正好 7,995,957 B 为校验），详见 `docs/08-rewrite-plan.md` §4.6.2 |
| **(b) 截图测量** | 在安卓模拟器跑 TV 版 → 1280×720 截图 → 量按钮/面板矩形（`docs/03` 已有此流程，逻辑画布就是 1280×720，**不需要 ×2/3 换算**） | ±2 px | 0.5 人日 | 依赖实机跑起来（Lead 的 05 文档正在做）；被遮挡元素需多次截图 |

`[推测]` 建议：**先跑 (b) 拿到可用布局 → F1 框架先行；把 (a) 作为提升精度的可选优化**。

---

## 3. 主界面资源清单（按屏幕分组）

> 全部路径相对 `build/f0/tv-apk/assets/files/`；`rows/cols` 来自 `properties/resources.xml`；尺寸为实测像素。

### 3.1 启动/加载/标题

| 逻辑 id | 文件 | 尺寸 | 体积 | 说明 / 建议锚点 |
|---|---|---|---|---|
| `IMAGE_TITLESCREEN` | `images/titlescreen.jpg` | **1280×720** | 1038.2 KB | 加载画面/标题底板；锚点 `fill`，原点 (0,0) |
| `IMAGE_TITLESCREEN_BALL` | `images/titlescreen_ball.png` | 95×96 | 12.9 KB | 加载进度花球；锚点随进度条 |
| `IMAGE_TITLESCREEN_GLOW` | `images/titlescreen_glow.png` | 286×354 | 145.5 KB | 花球光晕（叠加发光） |
| `IMAGE_PVZ_LOGO` | `images/PvZ_Logo.png` | 600×131 | 81.6 KB | 标题 logo（加载页） |
| `IMAGE_LOADBAR_DIRT/GRASS` | `images/LoadBar_dirt.png` 等 | — | — | 进度条（LoaderBar 组） |
| `IMAGE_ESRB_RATING` | `images/ESRB_RATING.png` | 1038×675 | 43.2 KB | 分级标识（启动合规层） |

### 3.2 主菜单（reanim 场景 + 分层素材）

| 逻辑名 | 文件 | 尺寸 | 体积 | 用途 / 锚点 |
|---|---|---|---|---|
| 场景主体 | `reanim/mainmenu3/mainmenu.reanim.compiled` | 7,995,957 B(解压) | 102.9 KB | 232 track 全场景；✅ **坐标已提取**（`tools/tv-reanim-decode.py` → `build/f16/tv-mainmenu-tracks.json`），并且已烘成 `game2/mods/assets/art/ui/x360/x360_menu_bg.png`（§4.6） |
| 天空层 | `reanim/mainmenu3/sky3.png` / `mainmenu_sky*` | 960×240 … | 105 KB | 顶部天空，锚点 top-center |
| 云层 | `reanim/mainmenu3/clouds1.png` / `clouds2/3` / `dark clouds.png` | 1717×576 等 | 556 KB / 435 KB | 视差云，锚点 center + 慢速滚动 |
| 远山 | `reanim/mainmenu3/Hill.png` / `Main hill.png` / `house_hill.png` | 1344×295 / 832×178 /（未测） | 363.7 / 162.8 / 160.4 KB | 地平线层，锚点 bottom-center |
| 房屋/墓地 | `reanim/mainmenu3/House.png`、`Mausoleum.png`、`Main stone.png`、`grave grass.png` | 585×376、…、99014 B | 156.2 KB 等 | 中景，锚点 bottom-center |
| 前景草/围栏 | `reanim/mainmenu3/foreground.png`、`grass01..04.png`、`iron fence.png` | 337×154、1672 B 等 | 55.3 KB 等 | 前景遮挡层，锚点 bottom |
| 光效 | `reanim/mainmenu3/sun light.png`、`flower wipe.png`、`lightning*.png` | 1282×658 等 | 297.7 KB 等 | 叠加层（additive），锚点 fill |
| 桌台/杂项 | `reanim/mainmenu3/table copy.png`、`bonsai.png`、`bush.png` | 977×281 等 | 203.5 KB 等 | 装饰件 |
| 场景 logo | `reanim/mainmenu3/PvZ_Logo.png` | 600×131 | 81.6 KB | 主菜单 logo，锚点 bottom-center 上方 |
| 按钮（20 个×3 态） | `reanim/mainmenu3/<track>.png`，如 `start adventure.png` 243×138 | 见 §2.2 表 | 5–20 KB/张 | **按钮三态图**；锚点各自矩形（待测量） |
| 按钮禁用态 | `reanim/mainmenu3/flowerdisabled.png` | 9004 B | 9.0 KB | 通用 disabled 素材 |

### 3.3 选项 / 对话框

| 逻辑 id | 文件 | 尺寸 | 体积 | 说明 |
|---|---|---|---|---|
| `IMAGE_OPTIONS_MENUBACK` | `images/options_menuback.png` | 423×498 | 158.7 KB | 选项**面板底**（浮在主菜单上）；锚点 center |
| （未注册） | `images/options_background.png` | 1280×800 | 330.7 KB | **16:10 全屏底图，未在 resources.xml 注册** → `[推测]` 触控版未使用（遗留资源），不要依赖 |
| `IMAGE_OPTIONS_CHECKBOX0/1` | `images/options_checkbox0.png` | 42×39 | 2.4 KB | 复选：未选/已选（**两态**） |
| `IMAGE_OPTIONS_SLIDERSLOT/KNOB2` | `images/options_sliderslot.png` | 135×10 / 22×29 | 1.4/1.5 KB | 滑条槽 + 滑钮 |
| `IMAGE_BUTTON_*` 九宫格 | `images/button_left|middle|right.png` | 40×50 / 46×50 / 40×50 | 13.1 KB 合计 | normal 态三切片 |
| `IMAGE_BUTTON_GLOW_*` | `images/button_glow_*.png` | 同上 | 14.2 KB | **hover 态** |
| `IMAGE_BUTTON_DOWN_*` | `images/button_down_*.png` | 同上 | 13.0 KB | **pressed 态** |
| `IMAGE_DIALOG_*` 九宫格 | `images/dialog_{topleft,topmiddle,topright,centerleft,centermiddle,centerright,bottomleft,bottommiddle,bottomright}.png` | 107×97 / 93×97 / 120×97 / 107×54 / 93×54 / 117×54 / 107×112 / 93×114 / 120×114 | 26.3 KB | 标准对话框（**无 disabled，不涉及**） |
| `IMAGE_DIALOG_BIGBOTTOM*` | `images/dialog_bigbottom*.png` | 107×148 / 93×150 / 120×150 | 16.5 KB | 大对话框底部 |
| `IMAGE_DIALOG_HEADER` | `images/dialog_header.png` | 187×64 | 11.9 KB | 对话框标题条 |

### 3.4 模式选择（冒险/迷你/生存/解谜/VS）

| 逻辑 id | 文件 | 尺寸 | 体积 | 说明 / 锚点 |
|---|---|---|---|---|
| `IMAGE_CHALLENGE_BACKGROUND` | `images/Challenge_Background.jpg` | **1280×720** | 261.4 KB | 迷你游戏/解谜选择全屏底；锚点 fill |
| `IMAGE_CHALLENGE_THUMBNAILS` | `images/Challenge_Thumbnails.png` | 6270×165，**cols=38** | 1524.4 KB | cel **165×165** ×38 个模式缩略图 |
| `IMAGE_SURVIVAL_THUMBNAILS` | `images/Survival_Thumbnails.png` | 2250×150，**cols=15** | 757.3 KB | cel **150×150** ×15 个生存缩略图 |
| `IMAGE_CHALLENGE_WINDOW` / `_HIGHLIGHT` | `images/Challenge_Window.png` | 118×120 / 118×120 | 4.9/5.2 KB | 缩略图选中框（**两态**） |
| `IMAGE_CHALLENGE_NAME_BACK` | `images/challenge_name_back.png` | 720×118 | 10.9 KB | 模式名底条 |
| `IMAGE_MP_PLANT/ZOMBIE_SIDE(_SELECTED)` | `images/plant_side.png`、`zombie_side_selected.png` 等 | 291×304 / 304×313 | 92–106 KB | VS 模式左右阵营选择（各 2–3 态） |
| `IMAGE_CHALLENGE_BLANK` | `images/challenge_button_dotted.png` | 712×118 | 3.4 KB | 未解锁槽位虚线框 |
| `IMAGE_ALMANAC_GROUND*` | `images/Almanac_Ground*.jpg` | 49550 B 等 | — | 图鉴场景小图 |

### 3.5 商店 / 图鉴 / 邮件 / 帮助

| 逻辑 id | 文件 | 尺寸 | 体积 | 说明 |
|---|---|---|---|---|
| `IMAGE_STORE_BACKGROUND` / `...NIGHT` | `images/Store_Background.jpg` | **1280×720** | 467.2 / 293.2 KB | 商店全屏底（昼/夜） |
| `IMAGE_ALMANAC_INDEXBACK/PLANTBACK/ZOMBIEBACK` | `images/Almanac_*Back.jpg` | **1280×720** 各 | 313.9 / 301.0 / 292.4 KB | 图鉴三页全屏底 |
| `IMAGE_ALMANAC` | `images/Almanac.png` | 80×80 | 10.4 KB | 图鉴图标 |
| `IMAGE_ALMANAC_PLANTCARD/ZOMBIECARD` | `images/Almanac_PlantCard.png` | 326×486 / 326×497 | 22.3 / 56.3 KB | 图鉴卡底（**注意不是种子卡**） |
| `IMAGE_MAILBOX_TABLE` | `images/mailbox_table.png` | **1280×720** | 683.6 KB | 邮件全屏底 |
| `IMAGE_HELP_MENU_PAPER_1/2` | `images/help_menu_paper01/02.png` | 730×514 / 729×514 | 191.7 / 205.7 KB | 帮助纸张面板；锚点 center |
| `IMAGE_HELP_MENU_IMAGE_*` | `images/help_menu_image_*.png` | 118–120×118–120 | 7–35 KB 各 | 帮助插图（植物/僵尸/手柄/对战…） |
| `IMAGE_HELP_BUTTONS` | `images/help_buttons.png` | 546×42，**cols=13** | 32.9 KB | cel 42×42 手柄按键图标（P1/P2 两套） |
| `IMAGE_HELP_BUTTONS2/SMALL` | `help_buttons2.png` / `help_buttons_small.png` | 126×42(cols=3) / 273×21(cols=13) | 4.4 / 13.8 KB | 小号按键提示 |
| `IMAGE_STORE_MAINMENUBUTTON/DOWN/HIGHLIGHT` | `images/Store_MainMenuButton*.png` | 138×80 | 5.0 KB | **三态**商店返回按钮 |
| `IMAGE_STORE_NEXT/PREVBUTTON(+Disabled/Highlight)` | `images/Store_NextButton*.png` | 188×150 / 143×140 | 19–41 KB | **三态含 disabled**（四态最全的一组） |
| `IMAGE_ZENSHOPBUTTON(+highlight)` | `images/zenshopbutton.png` | 109×57 | 10.1 KB | 禅境商店入口（**仅两态**） |

### 3.6 种子栏 / 卡片（与 `docs/20` 的卡片方案直接相关）

| 逻辑 id | 文件 | 尺寸 | rows/cols | 体积 | 说明 |
|---|---|---|---|---|---|
| `IMAGE_SEEDS` | `images/seeds.png` | **450×70** | cols=**9** | 67.8 KB | **卡底 9 态**，每 cel **50×70**（= `SEED_PACKET_WIDTH/HEIGHT`，`GameConstants.h:43-44`） |
| `IMAGE_SEEDPACKET_LARGER` | `images/SeedPacket_Larger.png` | 98×134 | 1×1 | 21.3 KB | 大卡（scaleX>1 时用，`SeedPacket.cpp:317`） |
| `IMAGE_SEEDPACKETSILHOUETTE` | `images/SeedPacketSilhouette.png` | 50×70 | 1×1 | 0.2 KB | 选卡遮罩 |
| `IMAGE_SEEDPACKETFLASH` | `images/SeedPacketFlash.*` | — | — | **缺图**（resources.xml 有 id，磁盘无文件）`[已验证]` |
| `IMAGE_SEEDBANK` | `images/SeedBank.png` | 446×87 | 1×1 | 12.3 KB | 种子槽底条（9 槽） |
| `IMAGE_SEEDBANK_COOP` | `images/SeedBankCoop.png` | 331×87 | 1×1 | 15.2 KB | 双人槽 |
| `IMAGE_SHOP_SEED_BANK` | `images/ShopSeedBank.png` | 500×87 | — | 24.9 KB | 商店槽 |
| `IMAGE_ZOMBIE_SEEDPACKET` / `ZOMBIE_SEEDBANK` | `images/seedpacket_zombie.png` / `zombieseedbank.png` | 50×70 / 446×87 | — | 8.8 / 16.6 KB | 僵尸方卡 |
| `IMAGE_IMITATERSEED(+Disabled)` | `images/ImitaterSeed.png` / `ImitaterSeedDisabled.png` | 50×70 | — | 4.0 / 3.1 KB | 模仿者卡（**含 disabled 态**） |
| `IMAGE_SEEDCHOOSER_BACKGROUND(2)` | `images/SeedChooser_BackGround.png` | 472×522 / 315×521 | — | 22.1 / 10.7 KB | 选卡面板 |
| `IMAGE_SEEDCHOOSER_BUTTON(+Disabled/Glow)` | `images/SeedChooser_Button*.png` | 156×42 | — | 3.4–3.9 KB | **三态含 disabled** |
| `IMAGE_BUTTON_GLOW` | `images/lawnstone_button_glow.png` | 156×42 | — | 4.6 KB | 通用按钮 hover 光晕 |
| `IMAGE_IMITATERSEED*`、`STORESEEDPACK_*` | `images/StoreSeedPack_*.png` | 12–13 KB 各 | — | 商店升级卡图 |

`[已验证]` **对 `docs/20` 方案的直接影响**：TV 版 `IMAGE_SEEDS` 与 GOTY 同为 **9 cel × 50×70 的卡底图集**（`SeedPacket.cpp:305-322` 的 `aPacketBackground` 0–8 完全对得上），因此"卡底"可以**直接沿用 TV 图**；卡面植物图标在 TV 版同样是运行时绘制（GOTY 走 `IMAGE_PACKET_PLANTS`/reanim，TV 的 `IMAGE_PACKET_PLANTS` **不存在** → TV 卡面树木/植物图标来自 reanim 或 `seeds.png` 之外的机制，需在 F1 用同一套"全卡 PNG + 绘制钩子"方案，见 `docs/20` §7.3）。

---

## 4. 四态完整性评估

| 按钮族 | normal | hover | pressed | disabled | 判定 |
|---|---|---|---|---|---|
| 主菜单 reanim 按钮（20 个） | ✅ track | ✅ `selected` | ✅ `pressed` | ⚠️ 仅 ACHIEVEMENTS/UNLOCK 有 `flowerdisabled` | 三态齐、disabled 缺 |
| 通用九宫格 `BUTTON_LEFT/MIDDLE/RIGHT` | ✅ | ✅ `GLOW_*` | ✅ `DOWN_*` | ❌ | **三态齐、无 disabled** |
| `SeedChooser_Button` | ✅ | ✅ Glow | ❌（无独立 pressed） | ✅ Disabled | 三态（hover 用 glow 近似） |
| `Store_Next/PrevButton` | ✅ | ✅ Highlight | ❌ | ✅ Disabled | 三态 |
| `Store_MainMenuButton` | ✅ | ✅ Highlight | ✅ Down | ❌ | 三态 |
| `zenshopbutton` | ✅ | ✅ highlight | ❌ | ❌ | 两态 |
| `Challenge_Window` | ✅ | ✅ | ❌ | ❌ | 选中/未选两态 |
| `options_checkbox0/1` | ✅ | – | – | ✅(未选即 disabled 视觉) | 两态 |
| `ImitaterSeed` | ✅ | – | – | ✅ | 两态 |

**结论**：**normal/hover/pressed 三态基本齐全；disabled 只覆盖约一半**。→ 工程上统一由前端派生 disabled（灰度 + 50% alpha，或叠加 `lawnstone_button_glow` 反相），**不需要自绘新图，但需要 0.5 人日做"派生规范 + 校验"**。

---

## 5. 中文与字体（决定"文案能不能直接用"）

| 项 | 实测 | 结论 |
|---|---|---|
| `properties/LawnStrings.txt` | 105,173 B，**19,264 个汉字**，`[LOCALE] C` 但内容为中文 | ✅ 直接可用的中文文案源 |
| `properties/LawnOEMStrings.txt` | 642 B，85 个汉字（手柄/帮助提示，如"方向键上,下,左,右"、"菜单键"） | ✅ 手柄提示本地化 |
| 位图字体 | `data/` 24 组 `.png`+`.txt`，字体 12 个 id（`FONT_BRIANNETOD12/16/32/32BLACK`、`DWARVENTODCRAFT12/18/24`、`HOUSEOFTERROR16/20/28`、`CONTINUUMBOLD14(+OUTLINE)`） | ✅ 与 GOTY 同族 ImageFont |
| CJK 字形 | 每个 `.txt` 内含 **`Define <layer>CharList`** 的 CJK 字符表：DwarvenTodcraft18 1,435、HouseofTerror16 **2,870**、BrianneTod12 1,435、Pico129 1,435… | ✅ **位图字体已内置中文**，无需额外字体文件 |
| 系统字体/TTF | 全树 **0 个 `.ttf/.otf`**；resources.xml 中 `!sys:` 系统字体 **0 条** | ✅ 不依赖系统字体（跨平台更稳） |

`[已验证]` 对前端的意义：中文文案 + 字体图集**可直接搬**；`docs/03` 的 JSON 里文字控件只需 `fontId + stringId`，无需担心缺字（除非新文案超出 1,435 常用字范围 → `HouseofTerror16`/`HouseofTerror20` 字表更全，优先用它）。

---

## 6. 能否直接用于 1280×720 逻辑画布

### 6.1 尺寸判定（逐项）

| 类别 | 实测结论 | 判定 |
|---|---|---|
| 全屏背景（标题/挑战/商店/图鉴/邮件） | 全部 **1280×720**，1:1 命中目标画布 | ✅ **A 直用**（无需缩放/裁切） |
| `options_background.png` | 1280×800（16:10）且未注册 | ⚠️ 不用；用 `options_menuback.png` 423×498 作面板 |
| 主菜单场景层 | 最大层 1717×576、1344×295、1282×658，均 ≥ 画布或为视差超宽层 | ✅ 素材够用；**位置需布局数据（未拿到）** |
| 面板/对话框/九宫格/图标 | 全部 < 1280×720（最大 `help_menu_paper` 730×514） | ✅ 尺寸足够，锚点由我们定义 |
| 图集（缩略图/按键） | Challenge 6270×165(cols=38, cel 165×165)、Survival 2250×150(cols=15, cel 150×150)、seeds 450×70(cols=9, cel 50×70) | ✅ 切 cel 规则明确 |
| 四态 | 三态齐、disabled 半覆盖 | ⚠️ **B2 需派生** |
| 中文/字体 | 文案 19,264 汉字 + 12 个含 CJK 位图字体 | ✅ **A 直用** |

### 6.2 结论档位

> **总档位：B（需转码/补齐）** —— 但**不是"素材不可用"的 B**，而是"**B0 背景面板直用 + B1 主菜单布局需提取 + B2 disabled 需派生**"的混合型。

| 子档 | 范围 | 工作量 |
|---|---|---|
| **A（直用，仅登记）** | **8 张已实测 1280×720 的全屏背景**（titlescreen/Challenge/Store×2/Almanac×3/mailbox）、6 类九宫格/面板、12 个位图字体、`seeds.png` 卡底 9 态、各类图标/缩略图 → 约 **40–60 个 id** | 0 人日（写进 assets-map 即可） |
| **B1（需提取布局）** | 主菜单 reanim 场景（232 track）+ 20 按钮矩形 + 墓地/车库两个子场景 | **1–2 人日**（解析路线 a）/ **0.5 人日**（截图路线 b） |
| **B2（需补齐）** | 通用按钮 disabled 态派生规范；`SeedPacketFlash`/`SelectorScreen_Cloud1` 缺图用近似图替代或自绘 | 0.5 人日 |
| **合计** | F0.5 产出 `mods/ui/frontend/assets-map.md` + 三份 JSON 骨架 | **2–3 人日** |

---

## 7. 逻辑 id ↔ 文件 ↔ 尺寸 ↔ 锚点 草表（供 `mods/ui/frontend/assets-map.md`）

> 锚点约定按 `docs/03` §3.1 的 JSON 风格：`fill`（拉伸铺满）/`center`（居中）/`bottom-center`/`top-center`/`left-center`。画布 1280×720。完整 72 行已生成到 `build/f0/ui-map-draft.tsv`（含 rows/cols），下表为浓缩版。

| 逻辑 id（前端用） | TV 文件 | 尺寸 | 体积 | 建议锚点 | 状态 |
|---|---|---|---|---|---|
| `UI_TV_LOADING_BG` | `images/titlescreen.jpg` | 1280×720 | 1038 KB | `fill` | A |
| `UI_TV_LOADING_BALL` | `images/titlescreen_ball.png` | 95×96 | 13 KB | `left-center` + 进度 | A |
| `UI_TV_LOADING_GLOW` | `images/titlescreen_glow.png` | 286×354 | 146 KB | `center`(additive) | A |
| `UI_TV_LOGO` | `images/PvZ_Logo.png` | 600×131 | 82 KB | `top-center` | A |
| `UI_TV_ESRB` | `images/ESRB_RATING.png` | 1038×675 | 43 KB | `center` | A |
| `UI_TV_MAINMENU_SCENE` | `reanim/mainmenu3/mainmenu.reanim.compiled` | 8.0 MB(解压) | 103 KB | `fill`（场景坐标系待提取） | B1 |
| `UI_TV_MAINMENU_LOGO` | `reanim/mainmenu3/PvZ_Logo.png` | 600×131 | 82 KB | `bottom-center`（y 待测） | B1 |
| `UI_TV_BTN_START` | `reanim/mainmenu3/start adventure.png` (+selected/pressed) | 243×138 | 17/20/18 KB | 按钮矩形待测 | B1 |
| `UI_TV_BTN_DISABLED` | `reanim/mainmenu3/flowerdisabled.png` | — | 9 KB | 叠加 | A |
| `UI_TV_PANEL_OPTIONS` | `images/options_menuback.png` | 423×498 | 159 KB | `center` | A |
| `UI_TV_BTN_9SLICE_N` | `images/button_{left,middle,right}.png` | 40/46/40 ×50 | 13 KB | 九宫格（左右 40 固定、中段拉伸） | A |
| `UI_TV_BTN_9SLICE_H` | `images/button_glow_*.png` | 同上 | 14 KB | 同上 | A |
| `UI_TV_BTN_9SLICE_P` | `images/button_down_*.png` | 同上 | 13 KB | 同上 | A |
| `UI_TV_DIALOG_9SLICE` | `images/dialog_*.png` | 107/93/120 宽，97/54/112 高 | 26 KB | 九宫格 | A |
| `UI_TV_DIALOG_BIG` | `images/dialog_bigbottom*.png` | 107/93/120 ×148–150 | 17 KB | 九宫格（高版本） | A |
| `UI_TV_DIALOG_HEADER` | `images/dialog_header.png` | 187×64 | 12 KB | 对话框顶部 | A |
| `UI_TV_MODE_BG` | `images/Challenge_Background.jpg` | 1280×720 | 261 KB | `fill` | A |
| `UI_TV_MODE_THUMBS` | `images/Challenge_Thumbnails.png` | 6270×165 (cols=38) | 1524 KB | cel 165×165 网格 | A |
| `UI_TV_MODE_THUMBS_SURVIVAL` | `images/Survival_Thumbnails.png` | 2250×150 (cols=15) | 757 KB | cel 150×150 | A |
| `UI_TV_MODE_SELECT_FRAME` | `images/Challenge_Window.png`(+Highlight) | 118×120 | 5 KB | 叠加在缩略图 | A |
| `UI_TV_MODE_NAMEBAR` | `images/challenge_name_back.png` | 720×118 | 11 KB | `bottom-center` | A |
| `UI_TV_VS_SIDE_PLANT` | `images/plant_side.png`(+selected) | 291×304 | 106/25 KB | `left-center` | A |
| `UI_TV_VS_SIDE_ZOMBIE` | `images/zombie_side.png`(+selected) | 304×313 | 92/36 KB | `right-center` | A |
| `UI_TV_STORE_BG` | `images/Store_Background.jpg`(+Night) | 1280×720 | 467/293 KB | `fill` | A |
| `UI_TV_ALMANAC_BG_INDEX/PLANT/ZOMBIE` | `images/Almanac_*Back.jpg` | 1280×720 | 292–314 KB | `fill` | A |
| `UI_TV_MAIL_BG` | `images/mailbox_table.png` | 1280×720 | 684 KB | `fill` | A |
| `UI_TV_HELP_PAPER` | `images/help_menu_paper01/02.png` | 730×514 | 192/206 KB | `center` | A |
| `UI_TV_HELP_GLYPH` | `images/help_buttons.png` | 546×42 (cols=13) | 33 KB | cel 42×42 按键提示 | A |
| `UI_TV_CARD_BG` | `images/seeds.png` | 450×70 (cols=9) | 68 KB | cel 50×70，索引=卡种状态 | A |
| `UI_TV_CARD_BG_LARGE` | `images/SeedPacket_Larger.png` | 98×134 | 21 KB | 2× 缩放时 | A |
| `UI_TV_CARD_SILHOUETTE` | `images/SeedPacketSilhouette.png` | 50×70 | 0.2 KB | 选卡遮罩 | A |
| `UI_TV_SEEDBANK` | `images/SeedBank.png` | 446×87 | 12 KB | `bottom-left` 种子槽 | A |
| `UI_TV_SEEDBANK_COOP` | `images/SeedBankCoop.png` | 331×87 | 15 KB | 双人槽 | A |
| `UI_TV_SEEDCHOOSER_PANEL` | `images/SeedChooser_BackGround.png` | 472×522 | 22 KB | `center` | A |
| `UI_TV_SEEDCHOOSER_BTN` | `images/SeedChooser_Button.png`(+Disabled/Glow) | 156×42 | 4 KB | 三态 | A |
| `UI_TV_CHALLENGE_WINDOW_HL` | `images/Challenge_Window_Highlight.png` | 118×120 | 5 KB | hover 叠加 | A |
| `UI_TV_STORE_BTN_NEXT` | `images/Store_NextButton.png`(+Disabled/Highlight) | 188×150 | 19–41 KB | 三态 | A |

> 表中 `A` = 只需登记（0 人日）；`B1` = 需布局坐标（见 §2.3 两条路线）。

---

## 8. 顺带确认项（任务第 7 问）

| 问题 | 结论 | 证据 |
|---|---|---|
| `assets/` 内有无 `properties/`？ | ✅ 有：`assets/files/properties/` 10 个文件，含 `resources.xml`(50.0 KB)、`LawnStrings.txt`(105.2 KB 中文)、`default.xml`、`Layout.xml`、`levels.xml`、`local_mailbox.xml`、`partner.xml`、`partner_logo.jpg`、`LawnOEMStrings.txt`、`test.txt` | 目录列表 |
| pak magic 是否 `0xBAC04AC0`（整包 XOR 0xF7）？ | ❌ **不适用**：无任何 `.pak`；`0xBAC04AC0` 未出现。唯一容器 `compiled/*` 的头是 `0xDEADFED4` + `u32 原始大小` + zlib（与 PvZ-Portable 同封装） | 全树扩展名统计 + 头 8 B hexdump |
| reanim 可复用？ | ✅ **可直接复用（含定义）**：`reanim/` 2,579 张散图 + `mainmenu3/` 252 层可直接当图片用；定义虽只有 `.compiled`（无 XML），但 payload 布局已按字节逆出（track 20 B / transform 48 B / 每 transform 6 个字符串，见 `docs/08` §4.6.2），`tools/tv-reanim-decode.py` 能完整还原 232 条轨道 × 477 帧坐标 —— *（2026-11-19 复核：此前"x64 DefMap schema 校验必然拒绝"只针对 PvZ-Portable 的读取器，自写解析器不走 schema 校验）* | 扩展名统计 + payload 头 + 代码阅读 + 自写解析器实测 |
| particle 可复用？ | ⚠️ 同上：`particles/` 只有 82 张 PNG，定义只在 `compiled/particles/`（109 个 `.xml.compiled`） | 目录列表 |
| 有没有可参考的"布局数据"代替 reanim 解析？ | ✅ 有：`menu/*.menu.txt` 给出**按钮 id/三态 track 名/手柄导航图**；`updateService.xml` 给出**全量文件 md5**（1587 条） | 上文 §2.2、§1.3 |

`[推测]` 若要"直接跑 TV 素材"（而非只做前端图像源）：由于 PvZ-Portable 支持**散装资源**（`README.md:64` "unpacked resource files can also be used instead of main.pak"），把 `-resdir` 指向 `assets/files` 理论上能加载图/音/字符串；但缺 GOTY 的 `properties/resources.xml` 配套 id（TV 改了大量 id：**312 个 TV-only id**、**1,313 个 GOTY-only id**，如 `IMAGE_PACKET_PLANTS` 在 TV 中不存在）→ **不能整体替换 GOTY 资源**，只能按 id 做覆盖（`docs/20` 的清单重定向方案）。

---

## 9. 风险与待办

| 风险 | 说明 | 缓解 |
|---|---|---|
| 主菜单坐标拿不到 | 232 track 的 reanim 只给了名字，没给坐标 | 先走截图测量（0.5 人日）出布局；F1 后期再考虑解析 payload |
| `compiled` 仅 32-bit ARM | x64 构建无法消费；若将来想做"TV 关卡/粒子级复刻"要写转换器 | 暂不做；F1 前端只吃 PNG |
| 缺图 | `SeedPacketFlash`、`SelectorScreen_Cloud1` 等 resources.xml 有 id 无文件 | 前端做"缺图降级"（占位 + 日志），不阻塞 |
| 中文位图字体字表有限 | 每字体 1,435 常用汉字（HouseofTerror16 有 2,870）→ 生僻字缺字 | 新文案先做字表校验脚本（0.2 人日） |
| 版权 | 素材仅用户合法拥有；`build/f0/` 已 gitignore；不得截图外发/上传 | 本文件只记录元数据；`assets-map.md` 只写 id→文件名→尺寸 |

**F0 收尾需要 Lead 决策的 2 件事**：

1. **主菜单布局走 (a) 解析 reanim payload 还是 (b) 截图测量？**（建议 b 先行）
2. **"四态"是否接受"派生 disabled"**（灰度+alpha），还是要自绘一套 disabled 图？（建议派生）

---

## 附录 A：本次实测命令（可复现）

```powershell
# 1) 解包（重名条目 res/S4.png 会中断 ExtractToDirectory，需逐条补）
Add-Type -AssemblyName System.IO.Compression.FileSystem
[System.IO.Compression.ZipFile]::OpenRead($apk)  # 4589 entries
# 逐条 ExtractToFile($e,$target,$true) → 4,588 文件 / 166,858,382 B

# 2) 结构统计（按扩展名/目录）
#    见 §1.2 表；python 脚本遍历 os.walk 统计

# 3) UI 图像尺寸：读 PNG IHDR(16..24) / JPEG SOF 段，见 build/f0/ui-map-draft.tsv
# 4) compiled 头：struct.unpack('<II', b[:8]) → (0xDEADFED4, usize)，zlib.decompress(b[8:])
# 5) resources.xml：需先修补非法属性（4 处裸 `3d` → `_3d="1"`）才能被 ElementTree 解析
```

## 附录 B：本次产出的中间文件（均在 `build/f0/`，已 gitignore）

| 文件 | 内容 |
|---|---|
| `build/f0/tv-apk/` | 完整解包树（4,588 文件，166.86 MB） |
| `build/f0/res-images-all.json` | TV `resources.xml` 全部 551 个 Image 条目（id/path/rows/cols/format） |
| `build/f0/res-sounds-all.json` | 194 个 Sound 条目 |
| `build/f0/res-groups.json` | 27 个 ResourceGroup → id 列表（`LoadingImages` 432 条最有用） |
| `build/f0/res-frontend-images.txt` | 183 个前端相关 Image 条目（可直接 diff GOTY） |
| `build/f0/res-goty-diff.txt` | TV-only(312) / GOTY-only(1313) id 差异清单 |
| `build/f0/ui-map-draft.tsv` | 72 个前端 id 的 id/path/size/kb/rows/cols（assets-map.md 的原料） |
| `build/f0/mainmenu-images.txt` | 从 `mainmenu.reanim.compiled` 提取的 175 个图片引用（大写路径） |
| `build/f0/mainmenu-tracks.txt` | 从同一文件提取的 258 个 track 名候选 |


---

## 补充（2026-11-19）：compiled reanim 已成功反解

前文"compiled 仅 32-bit ARM、x64 无法消费、暂不做转换器"的结论**已被推翻**（原文保留作为历史记录）：

- 容器：`[u32 0xDEADFED4][u32 解压后大小][zlib]`。
- payload 布局（TV 构建，ARM32）：`u32 schema占位` → `ReanimatorDefinition{tracks.ptr, count, fps, atlas.ptr}` →
  `i32 trackStructSize=20` → `count×20B` → 每轨道 `string name` + `i32 transformStructSize=48` + `n×48B` +
  每 transform 6 个 length-prefixed string（0=图片 id、1=图片路径、2=font/text）。
- 校验判据：解析完**正好**等于解压大小（`mainmenu.reanim.compiled` = 7,995,957 B）。
- 工具：`tools/tv-reanim-decode.py`（解码）、`tools/x360-menu-bake.py`（按帧烘焙背景 + 按钮三态），
  落地见 `docs/08-rewrite-plan.md` §4.6。

## 补充二（2026-11-19）：第二/三屏坐标已落地

`camera` 轨道把主菜单场景分成三个房间（x=0 墓地「更多游戏方式」、x=1280 主菜单、x=2560 车库），
三屏的按钮坐标都由同一份解码数据按 `x - camera_x` 换算得到，已分别烘成背景并落进
`game2/data/ui/x360_graveyard.json`、`x360_garage.json`（见 `docs/08-rewrite-plan.md` §4.6.5）。
