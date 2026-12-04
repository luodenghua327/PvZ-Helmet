# 08 · 重写方案（game2 主线）

> 更新：2026-11-19　｜　状态：**R0 ✅ 已验收；R1 进行中（战斗闭环已通）**　｜　主线工程：`game2/`　｜　参照工程：`game/`（旧，只读）
>
> 本文回答四件事：①为什么重写、重写什么、不重写什么；②`game2/` 的骨架与约定；③界面素材的新目标（启动界面 = TV 版，主界面 = Pad HD）；④R0→R3 的里程碑、工期与风险。

---

## 1. 为什么要重写

旧路线是"直接改 `third_party/PVZ-Godot-Dream` 的 fork"（工程 `game/`）。G1 已经跑到"选卡 → 种植 → 通关结算"，但继续往下改的代价越来越高：

| 问题 | 具体表现（[已验证]） |
|---|---|
| 作者自制 UI 素材缺失 | 36 个 `*_Mask.png` / `UI_BG/*` 只能放 1×1 占位，遮罩把按钮点击区压成 1px，已手工删掉 39 处 `texture_click_mask` |
| 骨架耦合 | 主菜单/选卡/对战/存档混在作者的 `autoload` 与场景树里，改玩法要同时改 UI 与流程 |
| 宽屏是"硬改" | 视口 1066×600、`canvas_items` 拉伸，TV 素材 1280×720 与 HD 素材尺寸都对不上 |
| 玩法改不动 | 45 项植物/僵尸改动要落在"实体属性 + 事件"层，旧工程没有这层抽象 |

用户已拍板（2026-11-19）：**重写代码、复用资产**。旧工程 `game/` 从"主线"降级为"参照实现"（行为、数值、动画引用都从它里面抄，但不再往里加功能）。

### 1.1 重写什么 / 不重写什么

| 层 | 处理 | 说明 |
|---|---|---|
| 资产（图片/reanim/音频/字体） | **不重写，复用** | 由 `tools/pvz-assets-pipeline.py` 从玩家自备 `main.pak` 重建，一条命令可复现 |
| 玩法规格（45 植物 + 14 僵尸 + 4 系统） | **不重写** | 沿用 `docs/design/30-gameplay-design.md` |
| 骨架 / 主循环 / 实体 / UI / 存档 / 触控 | **重写** | 见 §2 |

---

## 2. `game2/` 骨架

### 2.1 目录

```
game2/
  project.godot            # 1280×720 逻辑空间，canvas_items + expand，GL Compatibility
  scenes/
    root.tscn              # 唯一入口 Node
    boot.tscn              # R0 启动壳（后续换成 TV 版启动界面）
    demo_layout.tscn       # 宽屏锚点演示（验收用，后续删除）
  scripts/
    root.gd                # 只做首次路由（call_deferred，避免 add_child 报 busy）
    router.gd              # screen 路由：queue_free 旧屏 → 记 current_path → add_child
    asset_db.gd            # AssetDB：id → res:// 路径 → Texture（清单 res://data/asset_manifest.json）
    save_store.gd          # SaveStore：user://<用户名>/save.json
    ui_theme.gd            # UiTheme：颜色/字号/REF_SIZE=1280×720
    boot.gd / demo_layout.gd
  data/asset_manifest.json # { "assets": { "ui/seedbank": "res://assets_demo/..." } }
  assets_demo/             # 本地占位素材（不入库、不随包分发）
```

### 2.2 约定（后续所有 screen 都遵守）

1. **一屏一场景**：启动界面、主菜单、模式选择、选卡、对战、结算都是独立 `.tscn`，统一由 `Router.go(path)` 切换；每屏只依赖 `AssetDB` / `SaveStore` / `UiTheme` 三个 autoload。
2. **资源只按 id 取**：`AssetDB.texture("ui/seedbank")`，不写死 `res://assets/...`。这样 pak 资源、TV 素材、HD 素材、自绘图都只是"换清单/加覆盖层"，不动代码。
3. **逻辑坐标固定 1280×720**：所有 UI 用锚点/容器，禁止按屏幕像素写死；1080p 靠 Godot 拉伸。
4. **素材不进仓库**：`assets_demo/` 本地放，`.gitignore` 已忽略；发布版由玩家自备 `main.pak`（GDExtension 读取，D-07）。
5. **注释用中文、变量写用途**（沿用 `third_party/PVZ-Godot-Dream/AGENTS.md` 的规范）。

### 2.3 R0 验收（[已验证]）

| 验收项 | 结果 | 证据 |
|---|---|---|
| 工程能导入、无脚本错误 | `import exit=0 missing=0 script_errors=0` | `scripts/godot-run.ps1 -Action import -Project game2` |
| 启动界面渲染 + 中文字体 | ✅ 标题/信息面板/按钮/页脚 | `docs/evidence/game2-r0-boot-1280x720.png` |
| pak 重建素材可用 | ✅ `SeedBank.png` 由 pak 路径管线生成并显示 | 同上 |
| 场景路由 | ✅ `boot.tscn` → `demo_layout.tscn` 可切换、`Router.current_path` 正确 | `docs/evidence/game2-r0-anchors-1280x720.png` |
| 1280×720 锚点 | ✅ 四角方块贴边、中心十字居中（窗口 1280×720，`content_scale=1.0`） | 同上 |
| 自动化截图 | ✅ `scripts/godot-client-shot.ps1`（DPI 感知、按客户区截图） | `build/logs/game2-r0-boot7.png` |

> 排障记录：截图上 `1280` 一度看起来像 `1980`，用 `print(DisplayServer.window_get_size(), get_viewport().size)` 证实实际是 `(1280,720)`；真因是占位字体「方正少儿」的 `2` 字形近 `9`。已把 demo 字体换成 **Noto Sans Hans（OFL 可分发）**，字形与授权同时解决。

---

## 3. 界面素材目标（用户 2026-11-19 拍板）

| 界面 | 素材来源 | 落地方式 | 状态 |
|---|---|---|---|
| **启动界面**（Logo/标题/加载） | **TV 版**（TV APK 散装 png + `mainmenu.reanim`） | 从 `build/f0/tv-apk/assets/files/` 取图，转成 `game2/mods/assets/` 覆盖层；reanim 用作者的 R2Ga 转换器或直接取帧 | 待做（R2） |
| **主界面**（主菜单/模式选择/选卡/商店/图鉴/结算） | **Pad HD（ipa）美术素材 + 排版** | iPad 版 `main.rsb`（RSB v3，118MB）已可 100% 解包；主界面用 **2048 档**美术 + 自建布局 | **可做**（详见下框） |
| 游戏内（草坪/卡片/UI 小件） | pak 重建（TV/中文 GOTY 混合）+ 自绘 | `tools/pvz-assets-pipeline.py` 已有 1695/1695 全覆盖 | 可用 |

**HD RSB spike 结论（2026-11-19，task-6 完成）** — 详见 [07 HD RSB 解包报告](07-hd-rsb-spike.md)：

- 解析器 `tools/rsb-extract.py`：RSB v3（`1bsr`）头部索引、224 资源组、266 页、zlib + **32×32 块存储**（format 21/22/23）反解；`--list/--csv/--sub/--group/--extract` 实测通过；**224 组 266 页全解、880.8 MB、0 失败**。
- 已导出 **40 个 id × 1024/2048 两档 = 80 张 PNG**（`build/f6/export-1024|2048/`，清单 `build/f6/hd-ui-manifest.csv`）：启动画面 1024×768、PvZ logo 703×117、主菜单视差层 1024×512、选项墓碑面板 565×556、背景 1400×768 / 2800×1536、种子卡 65×90 —— **美术 A 档可用**。
- 三个限制：①HD **没有 `mainmenu.reanim`**，主菜单是代码绘制的分层视差 + 图集，**布局必须自建**（截图测量 2-3 人日；或反编未加密 ARM64 主程序 1-2 人日）；②HD **无中文**，按钮文案（如 "LET'S ROCK!"）烤进图里，中文 UI 要叠字或用 TV 按钮（B 档）；③HD 原生 4:3（1024×768），到 16:9 需重排（B 档）。
- 接入工作量：**5-7 人日**（拿到布局尺寸后）。风险：alpha 是否预乘未定（抽样 23% 像素 RGB>a），需在 R3 首屏时先验证一遍。
- 合规：HD 美术**只本地用**，不进仓库、不进发布包（玩家若有 HD 版可自行解包，脚本在 `tools/`）。

**合规红线不变**：TV/HD/原版素材**都不进仓库、不进发布包**；仓库只放脚本、映射表、占位、自绘图；发布说明写清"需自备合法游戏文件"。

---

## 4. 里程碑

| 编号 | 目标 | 内容 | 工期（单人） | 状态 |
|---|---|---|---|---|
| **R0** | 骨架可跑 | 路由/AssetDB/存档/主题/1280×720 锚点/截图脚本 | 2 天 | ✅ 2026-11-19 |
| **R1** | 1-1 垂直切片 | 种子栏、选卡、种植、阳光、僵尸生成与移动、豌豆/向日葵、割草机、胜负 | 2-3 周 | 🟡 核心闭环 + 真实静态帧美术已通（见 §4.1） |
| **R2** | TV 启动界面 + 主菜单 | TV 素材接入、主菜单/模式选择屏、存档选用户 | 2 周 | ✅ 启动画面/主菜单/选用户已通（见 §4.3） |
| **R3** | 主界面（2026-11-19 三次改目标） | TV 启动界面 + 主界面（先 HD → TV → **Xbox 360 版**） | HD 已 100% 解包；X360 版式由 TV reanim 反解得到 | 🟡 X360 三个房间（主菜单/墓地/车库）已可进可导航（见 §4.6），其余按钮仍是占位提示；冒险关卡列表与其他屏待做 |
| **R3.6.3** | 剩余四屏 | 图鉴 / 商店 / 选项 / 成就（TV 美术 + 自建版式 + 烘焙徽章） | 1.5 天 | ✅ 2026-11-19（见 §4.6.9） |
| **R3.8** | 自适应超采样 | 窗口≠1280×720 时 2× 内部渲染再降采样；1:1 窗口保持原生 | 0.5 天 | ✅ 2026-11-19（见 §4.8） |
| **R3.6.4** | 战前选卡屏 | HD 木框面板 + 49 张卡两页 + 9 格种子槽 + LET'S ROCK；选卡结果注入战斗 | 1 天 | ✅ 2026-11-19（见 §4.6.10） |
| **R3.6.5** | 战斗界面 HD 化 + 棋盘对齐 | HD 阳光银行/铲子槽、种子包整张画、棋盘按 GameConstants 重算、割草机缩放加阴影 | 0.5 天 | ✅ 2026-11-19（见 §4.6.11） |
| **R3.6.7** | 全 49 种植物 + 五关背景 + 割草条纹/关卡牌/旗标条 | 42 个植物 reanim 转换、`PLANT_DEFS` 49 项按 archetype 驱动行为、睡莲/花盆种植规则、HD 五关背景 + 屋顶仿射棋盘、多轨道动画离线合并 | 2 天 | ✅ 2026-11-20（见 §4.6.13） |
| **R3.6.6** | 动画循环 + HD 高视场背景 | R2Ga 动画改 LOOP_LINEAR；HD `IMAGE_BACKGROUND1`(2800×1536) 重算棋盘；router 改等比裁切 | 0.5 天 | ✅ 2026-11-19（见 §4.6.12） |
| **R3.7** | 打包与分发 | `tools/pack-game.ps1`：pck + 便携目录（引擎 + game.pck + 启动脚本） | 0.5 天 | ✅ 2026-11-19（见 §4.7，单文件 exe 待导出模板） |
| 之后 | 玩法改动 45 项 + Android | 逐项落 `docs/design/30`；Android 导出与触控 | 6-8 周 | — |

R1 拆解（建议按此顺序，每步可截图验收）：

1. 棋盘实体层：`Board`（5 行×9 列网格）、`Plant`、`Zombie`、`Projectile`、`Sun`；坐标/碰撞与旧工程一致。
2. 种子栏 + 选卡：复用 `SeedPacket` 数据，卡面用 pak 的 reanim 帧或静态图。
3. 阳光经济：天降阳光 + 向日葵产光 + 卡费扣除 + 冷却。
4. 僵尸波次：1-1 的波次表从旧工程 `resources/level_date_resource/` 抄。
5. 战斗判定：豌豆命中/掉血/死亡、僵尸吃植物、割草机、胜负与结算（对齐 G1 已验收的奖杯流程）。
6. 存读档：`SaveStore` 记录关卡进度。

### 4.1 R1 进展（2026-11-19，本轮）

代码：`game2/scripts/battle/battle_config.gd`（数值表）、`game2/scripts/battle/board_grid.gd`（5×9 网格换算）、`game2/scripts/battle/battle.gd`（一关闭环）、`game2/scenes/battle/battle.tscn`。

| 能力 | 状态 | 证据 |
|---|---|---|
| 5×9 草坪网格 + 点击命中格子 | ✅ [已验证] | `docs/evidence/game2-r1-battlefield-1280x720.png` |
| 种子栏（SeedBank 底图）+ 6 张占位卡 + 费用/冷却/买不起变暗 | ✅ [已验证] | 同上 |
| 选卡 → 点草坪种植 → 扣阳光 + 进冷却 + 同格不可重复 | ✅ [已验证] | `docs/evidence/game2-r1-planted-1280x720.png` |
| 天降阳光 + 向日葵产阳光 + 点击拾取 | ✅ [已验证] | `docs/evidence/game2-r1-waves-1280x720.png` |
| 波次生成 / 僵尸行走 / 豌豆飞行命中扣血 | ✅ [已验证] | `docs/evidence/game2-r1-combat-1280x720.png` |
| 僵尸啃食植物（植物血量下降、归零移除） | ✅ [已验证]（代码路径，未截图取证） | — |
| 割草机触发冲刺清场 | ✅ [已验证] | `docs/evidence/game2-r1-lose-1280x720.png`（同关第 2 行） |
| 胜利判定（波次清空 + 无僵尸） | ✅ [已验证] | `docs/evidence/game2-r1-win-1280x720.png` |
| 失败判定（该行割草机已用且僵尸到家门） | ✅ [已验证] | `docs/evidence/game2-r1-lose-1280x720.png` |
| **真实美术**：植物/僵尸静态帧（从 pak 的 reanim 烘焙） | ✅ [已验证] | `docs/evidence/game2-r1-real-art-1280x720.png`、`docs/evidence/game2-r1-real-art-lose-1280x720.png` |
| 卡面植物图标（卡内小图） | ✅ [已验证] | 同上 |
| **动画**：植物/僵尸/割草机改用 R2Ga 转换的 reanim 动画（§4.2） | ✅ [已验证] | `docs/evidence/game2-r2-animated-battle-1280x720.png` |
| 割草机真实美术（`LawnMower.tscn`，5 行待命 + 触发冲刺） | ✅ [已验证] | 同上 |
| 阳光图标用 `Sun1.png`（替换黄圆 + "+25"） | ✅ [已验证] | 同上 |
| 关卡数据外置：`game2/data/levels/1-1.json` + `LevelData`（波次/阳光/卡表可配） | ✅ [已验证] | `build/f9/level-data-check.txt`（26 项 PASS） |
| 结算屏：胜负跳 `settlement.tscn`，胜局写 `"1-1/cleared"` 存档 | ✅ [已验证] | `docs/evidence/game2-r2-settlement-win-1280x720.png`、`game2-r2-settlement-lose-1280x720.png` |
| **僵尸死亡动画**（`Anim_Zombie_death`，播完 1s 后移除；`PvZ_DEATH_TIME` 可调） | ✅ [已验证] | `build/f11/battle-features-smoke.txt`（10 项 PASS） |
| **波次播报**（首波"准备……种植！"、末波"一大波僵尸正在接近！"+ hugewave 音效） | ✅ [已验证] | 同上（banner 文本断言） |
| **铲子**（种子栏右侧按钮，点植物铲除、不返还阳光、选中高亮） | ✅ [已验证] | `docs/evidence/game2-r3-shovel-mode-1280x720.png`、`game2-r3-shovel-used-1280x720.png` |
| **音效**（pak 的 13 个 ogg：种植/选卡/铲除/豌豆命中/开火/啃食/僵尸低吼/阳光/hugewave/爆炸/土豆雷/割草机） | ✅ [已验证] | `build/f11/battle-features-smoke.txt`（音效 count=13） |
| **土豆雷**（武装后切 `Anim_PotatoMine_armed`、僵尸踩到即 1800 伤害引爆） | ✅ [已验证] | `docs/evidence/game2-r3-potatomine-armed-1280x720.png` |

自动化验收手段：`scripts/godot-click-shot.ps1`（DPI 感知 + 客户区坐标点击序列 + 截图）；确定性冒烟 `game2/tests/battle_features_smoke.tscn`（headless，10 条断言）；调试环境变量 `PvZ_BATTLE=1`、`PvZ_SPEED=<倍率>`、`PvZ_START_SUN=<数值>`、`PvZ_DEATH_TIME=<秒>`、`PvZ_DBG_DEATH=1`（仅调试用，正式构建不带）。

### 4.2 表现管线：R2Ga 动画（2026-11-19，用户拍板后替换静态帧）

用户拍板"动画用 R2Ga 重新转换"，所以 R1 的表现层从"静态帧贴图"升级为"pak reanim → Godot 动画场景"：

```
pak 的 reanim/<Name>.reanim + 零件 PNG
  → tools/pak-extract-bulk.py        （解包到 build/f8/reanim-src 与 game2/mods/assets/art/<类别>/<场景>）
  → R2Ga 转换器（MSVC 本地构建 build/f8/r2ga/r2ga.exe）
  → tools/r2ga-convert.py            （调 r2ga auto 模式，收集到 game2/mods/assets/art/<类别>/<场景>/）
  → battle.gd 实例化 <Name>.tscn + 播放 Anim_<场景名>_<片段>
```

- 转换器来源：`third_party/PVZ_reanim2godot_animation`（作者 hsk-dream 的商用/同人开发插件，纯 C，`main.c` 有完整 CLI）。
- 命令行：`r2ga.exe <input.reanim> <anim_godot_path> <resource_godot_path> auto`；`auto` 下第 0 段（`all`）输出 `<Name>.tscn`（`Node2D` 根 + 每轨道一个 `Sprite2D`（`centered=false`）+ 各段 `AnimationPlayer`），其余段输出 `<Name>_<clip>.tres`。
- 已转换 9 个：`PeaShooter`、`SnowPea`、`SunFlower`、`Wallnut`、`CherryBomb`、`PotatoMine`、`Zombie`、`LawnMower`、`Sun`（`--only` 选择）。报告 `build/f8/r2ga-report.json`。
- 接入方式（`game2/scripts/battle/battle.gd`）：`_instantiate_actor(scene_name, clip)` 实例化 → `scale = ANIM_SCALE`（1.6，reanim 是 800×600 空间，本工程逻辑空间 1280×720）→ 用可见 `Sprite2D` 并集算包围盒做底部对齐偏移；植物播 `PLANT_CLIP`（豌豆/寒冰 `full_idle`，其余 `idle`），僵尸 `walk`/`eat` 随状态切换；普通僵尸用 `modulate.a = 0` 隐藏 `Anim_cone`/`Anim_bucket`/`Anim_screendoor` 等配件节点（路障僵尸保留 `Anim_cone`）。
- 绘制层拆成三层：`_grid`（格线 + 割草机占位）、`_actors`（Node2D，动画实例）、`_field`（血条/豌豆/阳光/卡片）。血条不再常显（掉血才显示）。
- **官方美术仍然不入库、不随包分发**：`game2/mods/assets/{anim,reanim,sprites}/` 全部被 `.gitignore` 忽略，换机器要重跑"解包 + 转换"。

### 4.2.1 备用方案：静态帧烘焙（保留工具，不再作为主路径）

pak 里植物/僵尸没有整株图，只有 `reanim/<Name>.reanim`（骨架 + 各零件轨道的逐帧变换）+ `reanim/<Name>_<part>.png` 零件图。`tools/reanim-bake.py` 可以把任意一帧合成单张 PNG：

- 解析 reanim（`<fps>`、每轨道 `<t>` 的 `x/y/sx/sy/a/kx/ky/i/f`，帧间增量继承），按"轨道顺序 + 左上角锚点 (x,y)"合成单帧 PNG。
- `--frame auto` 自动挑"全身可见"的帧：优先 `anim_full_idle` → `anim_walk` → `anim_idle`，取该段内可见零件最多的一帧。
- `--exclude <regex>` 按图片 id 过滤配件（普通僵尸排除 `SCREENDOOR|CONE|BUCKET|FLAGHAND|...`，路障僵尸保留 `CONE`）。
- 输出目录 `game2/mods/assets/art/portraits/`（**官方美术，`.gitignore` 已忽略 `game2/mods/assets/`，不入库、不随包分发**）。

已烘焙：`PeaShooter`(70×64)、`SunFlower`(66×67)、`Wallnut`(74×76)、`SnowPea`(67×66)、`CherryBomb`(107×84)、`PotatoMine`(106×74)、`Zombie`(81×124)、`ZombieCone`(81×149)。

排障记录：①初版按"零件中心点"摆放导致零件散乱 → 改为左上角锚点（与旧工程 `.tres` 里 `centered = false` 一致）；②初版画布带 40px 内边距导致精灵看起来只有一半大 → `pad` 改 2px 紧裁；③注意 reanim 把多段动画拼成一条长帧序列，`f=-1` 是该段隐藏，随便取第 0 帧会得到"只有半个身体"。

**尚未做（R1 剩余）**：土豆雷武装/引爆的视觉反馈、铲子、波次提示（"一大波僵尸正在接近"）、音效、存读档（关卡进度只写 `1-1/cleared`）、阳光掉落的抛物线动画、卡片卡面用原版卡图；`BattleConfig` 的数值仍是骨架数值，正式平衡待 `docs/design/30` 落地。


---

## 4.3 R2 前端：TV 启动画面 + TV 主菜单（2026-11-19，本轮）

用户拍板："主界面用 Pad HD 美术与排版、启动界面用 TV 素材"（D-10）。R2 先把**启动画面 + 主菜单骨架 + 选用户**跑通，主菜单先用 TV 系美术占位，R3 再按 HD 素材重排。

### 4.3.1 场景与路由

| 文件 | 作用 |
|---|---|
| `game2/scenes/ui/splash.tscn` + `game2/scripts/ui/splash.gd` | 启动画面：TV `titlescreen.jpg` 全屏铺底 + `PvZ_Logo.png` + `LoadBar_dirt.png`/`LoadBar_grass.png` 进度条；2.2s 走满或点击/回车跳过 → 主菜单 |
| `game2/scenes/ui/main_menu.tscn` + `game2/scripts/ui/main_menu.gd` | 主菜单：烘焙好的静态背景 `menu_bg.png` + `menu_buttons.json` 的 4 个透明热区（冒险/迷你/益智/生存）+ 用户信息 + 选用户对话框 |
| `game2/scripts/root.gd` | `FIRST_SCREEN` 从 `boot.tscn` 改为 `splash.tscn`；新增 `PvZ_MENU=1` 调试入口 |

- 冒险模式 → `res://scenes/battle/battle.tscn`（1-1）；迷你/益智/生存 → 提示"尚未接入"（R3/后续里程碑）。
- 结算屏"继续"改为回主菜单（`game2/scripts/settlement.gd` 的 `BOOT_SCENE` 指向 `res://scenes/ui/main_menu.tscn`）；战斗屏"返回主菜单"同。
- 选用户：主菜单左下"更改用户"→ 输入框 → `SaveStore.select_user(name)` + `save()`，标题区实时刷新"当前用户 / 已通关关卡"。

### 4.3.2 主菜单美术：从 `SelectorScreen.reanim` 烘焙静态版式

TV 版主菜单的 `mainmenu.reanim` 只有 32-bit ARM 的 `.compiled`（不能直接转换），所以主菜单美术改用 **GOTY pak 的 XML 版 `reanim/SelectorScreen.reanim`**（48 轨道 / 34 零件 / 706 帧 / fps=20）：

```
GOTY reanim/SelectorScreen.reanim
  → tools/reanim-bake.py        （按 frame=70（anim_idle 段中间，菜单完全展开）合成画面）
  → build/f12/bake_menu.py      （4:3 → 16:9：画面按高度铺满 960×720，居中 + 左右镜像模糊延展）
  → game2/mods/assets/art/ui/menu/pc_menu_bg.png + menu_buttons.json
```

- **关键发现**：GOTY 的中文 pak 把带透明的大图层拆成两个文件——`X.jpg`（颜色）+ `X_.png`（灰度 alpha 遮罩），只取其一都会画错（黑块或白剪影）。`tools/reanim-bake.py` 已实现 `jpg + mask` 合成（`_reanim_index()` / `_load_part()`）。
- 按钮热区：对 5 条按钮轨道分别 `--only-tracks` 烘焙取包围盒，换算到 1280×720 终图坐标后按 4px 容差去重，得到 4 个矩形（`adventure` (646,78,397×175)、`survival` (647,208,375×159)、`minigame` (652,309,343×146)、`puzzle` (656,394,319×147)）。
- R3 会换成 HD 素材与 HD 排版；本节的烘焙脚本只作为"TV 素材兜底版"保留。

### 4.3.3 引擎内截图/点击驱动（解决锁屏/无人值守无法验证的问题）

本机桌面一旦锁屏，Win32 点击与 `CopyFromScreen` 全部失效（会截到锁屏画面）。为此新增 `game2/scripts/debug_driver.gd`，由 `root.gd` 在设置 `PvZ_SHOT_DIR` 时挂载：

| 环境变量 | 作用 |
|---|---|
| `PvZ_SHOT_DIR` | 截图输出目录（必填才启用驱动） |
| `PvZ_SHOT_TIMES` | 截图时刻（秒，逗号分隔） |
| `PvZ_CLICKS` | 逻辑坐标点击序列 `"秒:x,y;秒:x,y"`（用 `Input.parse_input_event` 注入，不依赖窗口焦点） |
| `PvZ_KEYS` | 文本输入 `"秒:text"`（逐字符 unicode，用于输入框） |
| `PvZ_SHOT_PREFIX` / `PvZ_QUIT` | 文件名前缀 / 截完是否退出 |

截图走 `get_viewport().get_texture().get_image().save_png()`，**不受锁屏影响**，是后续所有前端验收的默认手段。

### 4.3.4 R2 验收（本轮）

| 能力 | 状态 | 证据 |
|---|---|---|
| 启动画面（TV titlescreen + logo + 加载条 + 点击跳过） | ✅ [已验证] | `docs/evidence/game2-r2-splash-1280x720.png` |
| 加载完成自动进主菜单 | ✅ [已验证] | `docs/evidence/game2-r2-main-menu-1280x720.png` |
| 主菜单（烘焙背景 + 4 个透明热区 + hover 高亮） | ✅ [已验证] | 同上 |
| 冒险模式 → 1-1 战斗 | ✅ [已验证] | `docs/evidence/game2-r2-menu-to-battle-1280x720.png` |
| 选用户对话框（输入名字 → SaveStore 分目录存档） | ✅ [已验证] | `docs/evidence/game2-r2-change-user-dialog-1280x720.png`、`game2-r2-user-switched-1280x720.png`（切到 `tester` 后 `%APPDATA%\Godot\app_userdata\PvZ Modified (Rewrite)\tester\save.json` 已生成） |
| 结算/战斗返回主菜单 | ✅ [已验证]（代码路径 + 路由） | — |

遗留问题：①主菜单两侧 160px 是模糊延展（TV 素材原生 4:3），R3 换 HD 16:9 排版后消失；②"点击这里，更改用户"是烘焙进背景的中文（GOTY 版式），与自绘对话框并存，R3 重排时统一；③迷你/益智/生存入口只有提示，没有关卡选择屏。

---

## 4.4 R3 前端：Pad HD 主菜单（2026-11-19，本轮）

用户拍板"主界面用 Pad HD 的美术素材和排版"（D-10）。R3 第一步：把**主菜单**换成 HD 素材 + 16:9 满屏版式。

### 4.4.1 素材管线 `tools/hd-ui-assets.py`

- HD 素材在 `build/f6/hd-ipa/Payload/PvZHD.app/main.rsb`（RSB v3，1024/2048 双档），用已经跑通的 `tools/rsb-extract.py` 取 `--group '_2048'` 档（**必须显式传 group，否则 `cmd_sub` 默认挑 `_1024_ENUS`**）。
- `MANIFEST` 29 项：背景 6 层（`BG1_A/B`、`HOUSES_OVERLAY`、`TREE_A/B/C`）、4 个模式墓碑普通/`_lit`、欢迎木牌、4 组功能图标（图鉴/商店/选项/成就）、装饰（树叶、墓碑贴图集、前景墓碑）。
- `compose_background()`：`BG1_A`(2048×1024) + `BG1_B`(2048×512) 上下拼成 2048×1536 → 按 16:9 居中裁切（`top = (h - th) * 0.62`）→ 缩放到 1280×720 存 `menu_bg.png`。
- 输出目录 `game2/mods/assets/art/ui/menu/`（**官方美术不入库**，`.gitignore` 忽略 `game2/mods/assets/`），另写 `hd_ui.json`（tier / 来源 / 各图 2048 档尺寸）。
- 实测：`images=29 failures=0`，`compose 2048x1536 -> 1280x720 (crop top=238)`。

### 4.4.2 场景与版式

- `game2/scenes/ui/hd_main_menu.tscn` + `game2/scripts/ui/hd_main_menu.gd`：背景满屏 + 欢迎木牌（864×216 缩到 366×91，用户名叠在图里那条深色名字条上）+ 4 个模式墓碑 `TextureButton`（`texture_normal` = 普通图，`texture_hover/pressed` = `_lit` 高亮图，尺寸按 2048 档 ×0.43~0.48）+ 4 个功能图标 + 右上角提示行 + "更改用户"对话框（沿用 R2 的实现）。
- HD **没有**主菜单布局数据（坐标在加密二进制里），版式是参照原版构图自建的：模式墓碑沿草地右半侧错落排布，木牌在左上，图标沿左下。
- 路由：`splash.gd` 默认进 `hd_main_menu.tscn`，`PvZ_TV_MENU=1` / `--tv-menu` 可切回 R2 的 TV 版主菜单做对比；`root.gd` 的 `PvZ_MENU=1` 改为跳 HD 菜单；`settlement.gd` 的 `BOOT_SCENE` 与战斗屏"返回"按钮都改指 HD 菜单。

### 4.4.3 驱动增强

- `game2/scripts/debug_driver.gd` 新增 `PvZ_MOTIONS`（`"秒:x,y;秒:x,y"` 注入 `InputEventMouseMotion`），用来验证 hover 高亮。
- 截图路径改用 `ProjectSettings.globalize_path()`：以前相对路径会落到 `game2/build/logs/`（相对 project 目录），容易找不到。

### 4.4.4 R3 主菜单验收（本轮）

| 验收项 | 结果 | 证据 |
| --- | --- | --- |
| HD 素材 16:9 满屏主菜单（无黑边、无模糊延展） | ✅ [已验证] | `docs/evidence/game2-r3-hd-menu-1280x720.png` |
| 模式墓碑 hover 高亮（ADVENTURE 变粉） | ✅ [已验证] | `docs/evidence/game2-r3-hd-menu-hover-1280x720.png` |
| 启动画面（TV）→ HD 主菜单 | ✅ [已验证] | `docs/evidence/game2-r3-splash-to-hd-menu-splash-1280x720.png`、`...-result-1280x720.png` |
| 冒险模式 → 1-1 战斗 | ✅ [已验证] | `docs/evidence/game2-r3-hd-menu-to-battle-1280x720.png` |
| 更改用户（沿用 R2 实现） | ✅ 沿用 R2 结论 | `docs/evidence/game2-r2-user-switched-1280x720.png` |
| `import` / `verify` | ✅ `exit=0 missing=0 script_errors=0` | `build/logs/game2-r3-*.txt` |

遗留问题：
1. **HD 石头是英文刻字**（`ADVENTURE`/`MINI GAMES`/`PUZZLE`/`SURVIVAL`），中文目前只以描边小标签放在墓碑下方。下一步（R3.2）做"清英文 + 刻中文"：取石面空白区做纹理补丁盖住英文，再用描边字重绘中文。
2. 迷你/益智/生存与图鉴/商店/选项/成就只有"尚未接入"提示，还没有对应的选择屏。
3. 背景是 `BG1_A/B` 的一帧静态合成，HD 原版是视差 + 昼夜循环动画。
4. 本轮目视未见 HD 贴图 alpha 预乘问题（RW-1b），但没做逐像素校验。


### 4.4.5 R3.1 按 iPad HD 参考图重排主菜单（2026-11-19，用户给了参考截图）

用户给出 iPad HD 版主菜单截图（`m05298`）并说"主界面大概是这个样子"，据此把 R3 首版
（四块墓碑平铺）改成原版构图：

| 元素 | 做法 |
| --- | --- |
| 背景 | HD `BG1_A`+`BG1_B` → 2048×1536 → 16:9 裁切 → 1280×720（`tools/hd-ui-assets.py`） |
| 岩石纪念碑 | HD **没有**整块岩石素材；用 `IMAGE_PUZZLE_PATCH`（石墙+三块墓碑+草地 1229×592）缩放 0.95 放在右半屏，顶部墙带的"绿色透光"先做颜色清理（`tools/hd-menu-compose.py` 的 `clean_patch`） |
| ADVENTURE 拱石 | HD `IMAGE_REANIM_BUTTON_ADVENTURE`（820×588，带 `_LIT` 高亮）→ `TextureButton`，位置 (636,240) 尺寸 492×353 |
| MORE WAYS TO PLAY 石板 | HD `IMAGE_REANIM_BUTTON_MOREWAYSTOPLAY`（660×530，带 `_LIT`）→ `TextureButton`，位置 (758,400) 尺寸 272×218 |
| 戴夫 | GOTY `CrazyDave.reanim` 经 R2Ga 转成 `anim/CrazyDave.tscn`，场景里实例化播 `Anim_CrazyDave_idle`；因 R2Ga 精灵是 reanim 坐标，用"可见 Sprite2D 包围盒底边中点"对齐到脚底锚点 (404,690)，高度 336px（比例参照原版） |
| 左列 | `DOWNLOAD PVZ2` 宣传牌、`LEADERBOARDS` 木牌（HD `WOODSIGN6`）烘焙进背景 |
| 底部图标 | 商店 / 图鉴 / 帮助&选项 / 成就 四个 HD 图标，悬停/按下换高亮图 |
| 衔接 | 岩石左缘与顶缘用 HD 草叶（`SELECTORSCREEN_LEAVES`）压边、底部用土堆图集单格（5×4）散点压边 |

其他改动：

* **去掉石块下方的中文标签**：参考图石块上只有英文刻字，中文名改为鼠标悬停时显示在右上提示行
  （`_on_stone_hover` / `_on_stone_hover_end`），同时去掉 Godot 自带 tooltip（避免两个提示叠在一起）。
* 岩石贴图左缘原本是直切边，靠草叶 + 戴夫遮挡弱化（原版这里也是由戴夫挡住的）。
* 新增 `tools/hd-menu-compose.py`：一条命令重建背景（素材路径可参数化，官方美术仍不入库）。

验收（[已验证]）：`docs/evidence/game2-r3-hd-menu-1280x720.png`（空闲）、
`game2-r3-hd-menu-hover-1280x720.png`（悬停 ADVENTURE → 变粉 + 提示行"冒险模式 — 点击进入"）、
`game2-r3-hd-menu-moreways-1280x720.png`（点 MORE WAYS 石板 → 高亮 + 提示"更多玩法：迷你游戏 / 益智 / 生存（R3.2 接入）"）、
`game2-r3-hd-menu-to-battle-1280x720.png`（点 ADVENTURE → 1-1 战斗）；`import`/`verify` 均 `exit=0 missing=0 script_errors=0`。

遗留：英文刻字尚未换成中文（要清英文再刻字，或直接美术重绘）；岩石顶缘仍能看出石墙的水平线；
戴夫用的是普通戴夫（原版冬季版戴的是圣诞帽，HD 有 `IMAGE_DAVE_SANTAHAT` 可后续叠上去）；
迷你/益智/生存的子菜单、图鉴/商店/选项/成就屏都还没做。


## 4.5 R3.5 主界面改回 TV 版（2026-11-19，用户改目标）

User said (m05642): "算了，重新调整开发目标，主界面改为使用TV版的吧"。
即：**主界面用 TV 版美术与版式**，HD 版式主菜单（§4.4/§4.4.5）从"默认"降级为"可选试验"。

### 4.5.1 落地改动

| 改动 | 文件 | 说明 |
| --- | --- | --- |
| 启动画面默认目标改回 TV 主菜单 | `game2/scripts/ui/splash.gd` | `MENU_SCENE := "res://scenes/ui/main_menu.tscn"`；HD 版改为 `PvZ_HD_MENU=1` / `--hd-menu` 才进 |
| 调试入口重排 | `game2/scripts/root.gd` | `PvZ_MENU`/`--menu` → TV 主菜单；`PvZ_HD_MENU`/`--hd-menu` → HD 版式 |
| 结算返回改回 TV 主菜单 | `game2/scripts/settlement.gd` | `BOOT_SCENE := "res://scenes/ui/main_menu.tscn"` |
| 战斗返回按钮改回 TV 主菜单 | `game2/scripts/battle/battle.gd` | 按钮文案同步改成"返回主菜单" |

### 4.5.2 TV 主菜单定稿打磨（`game2/scripts/ui/main_menu.gd`）

* 去掉 Godot 自带 `tooltip_text`（会和底部提示行叠两个框）。
* hover 高亮从"整块半透明金色填充"改成 **金色描边框 + 极淡填充**（`Panel` + `StyleBoxFlat`，2px 圆角 10），
  更接近原版石头按钮的亮起效果，也不遮掉美术。
* 去掉左下多余的"更改用户"按钮：烘焙美术里本来就刻着"点击这里，更改用户"，
  在 `SWITCH_USER_RECT := Rect2(276, 170, 180, 32)` 盖透明热区即可点开换用户对话框。
* 用户名写进"欢迎回来，"木牌的空白条（`NAME_PLATE_RECT := Rect2(196, 100, 260, 26)`，居中），
  左下只保留"已通关关卡：N"。
* 底部提示行定稿文案：`TV 版主界面：冒险模式已接入 1-1；迷你 / 益智 / 生存待接入`。

### 4.5.3 验收（[已验证]）

| 项 | 证据 |
| --- | --- |
| TV 启动画面 | `docs/evidence/game2-r3-splash-tv-1280x720.png` |
| 启动画面 → TV 主菜单（自动跳转） | `game2-r3-splash-to-tv-menu-1280x720.png` |
| TV 主菜单空闲（用户名在木牌上、左下通关数） | `game2-r3tv-main-menu-1280x720.png` |
| 悬停"开始冒险模式"（金色描边 + 提示行） | `game2-r3tv-main-menu-hover-1280x720.png` |
| 点冒险进 1-1 | `game2-r3tv-main-menu-to-battle-1280x720.png` |

`-Action import` / `-Action verify -Frames 150` 均 `exit=0 missing=0 script_errors=0`。

### 4.5.4 保留与遗留

* HD 版式主菜单（`game2/scenes/ui/hd_main_menu.tscn` + `hd_main_menu.gd` + `tools/hd-ui-assets.py`
  + `tools/hd-menu-compose.py`）**保留在仓库**，用 `PvZ_HD_MENU=1` 可进，作为后续可选皮肤/参照。
* TV 主菜单仍是 4:3 美术居中 + 左右模糊延展（TV 版主界面本来就是 4:3 构图）；
  若后续要满 16:9，需要重绘两侧或改用 HD 背景（见 §4.4）。
* 迷你/益智/生存三个入口仍只是提示，子菜单未做。

## 4.6 R3.6 主界面换成 Xbox 360 版（2026-11-19，用户纠错）

User said (m06161): "这个主界面是PC版的，我要做成Xbox360版的那一版的，你搞错了"。
§4.5 的默认主菜单确实是用 **GOTY/PC 中文版** 的 `SelectorScreen.reanim` 烘的（4:3 构图 + 两侧模糊延展），
要的是 **Xbox 360 版**。

### 4.6.1 素材来源：TV 版就是 X360 版

- `docs/00-prep-report.md`、`docs/20-asset-pipeline.md` §6.1 已记录：**TV 版（`com.trans.pvztv`）= 渡维科技（Transmension）
  从 Xbox 360 移植**的安卓 TV 版。所以 X360 主菜单的权威美术/版式就在 TV APK 里。
- `officialArchive/PLlants Vs Zombiesx360`（87.7 MB）是 X360 的 STFS 签名包（magic `LIVE`），**未解包**；
  本次不需要它 —— TV APK 里已有同一套 `reanim/mainmenu3/` 资源与 `menu/MainMenu.menu.txt`。
- 主菜单不是一张背景图，而是 **reanim 场景**：`compiled/reanim/mainmenu3/mainmenu.reanim.compiled`
  （102,898 B）+ `reanim/mainmenu3/` 里 252 张分层 PNG。

### 4.6.2 反向解析 compiled reanim（关键突破）

TV 的 reanim 只有 `.compiled`（无 XML），外层封装是 `[u32 0xDEADFED4][u32 解压后大小][zlib]`；
里面是 32 位 ARM 的原生内存布局（不是 PvZ-Portable x64 的 DefMap），所以 Portable 的读取器会因 schema 校验拒绝。
本轮按字节试探出了布局，**判据是"读完正好等于解压大小 7,995,957 B"**：

```
u32 schema_hash 占位(0)
ReanimatorDefinition（ARM32）: tracks.ptr(4) / tracks.count(4)=232 / fps(4)=12.0f / atlas.ptr(4)
i32 track_struct_size = 20
232 × 20B 裸 track 结构（轨道帧数在 +12）
per track:  string name         (i32 len + bytes)
            i32 transform_struct_size = 48
            count × 48B 裸 transform
            per transform: 6 × length-prefixed string（0=图片 id、1=图片路径/字号、2=font/text、3..5 空）
```

- 8 个 float 的顺序 = `x, y, kx, ky, sx, sy, frame, alpha`，未写盘的字段是 `-10000.0f` 占位（回放时"沿用上一帧"）。
- 工具：`tools/tv-reanim-decode.py --compiled ... --out ...` → `build/f16/tv-mainmenu-tracks.json`
  （13.4 MB，232 条轨道 × 477 帧的坐标/缩放/alpha + 图片）。
- 相机：`camera` 轨道说明这是**三屏连续场景**（x=0 / 1280 / 2560），**主菜单房间在 camera.x = 1280**。
- 也顺带获得：每按钮的 `idle / selected / pressed` 三条轨道同名对应关系（`start adventure` /
  `start adventure selected` / `start adventure pressed` …），与 `menu/MainMenu.menu.txt` 的 `SetImage/SetOverImage/SetDownImage` 一致。

### 4.6.3 烘焙工具与产物 `tools/x360-menu-bake.py`

- 支持三房间：`ROOMS = {main: camera 1280, graveyard: camera 0, garage: camera 2560}`，
  `--room main|graveyard|garage` 可单独重烘；`--decode` 会先跑解码器。

- `FRAME = 340`（idle 段内菜单已完全展开且无转场）、`CAMERA_X = 1280`。
- `bake_bg()`：回放每一帧状态后，把**除按钮三态轨道以外**的 34 个静态图层按 `x - 1280` 贴到 1280×720 画布
  （`adventure` 拱石底图保留在背景里，按钮只负责高亮/点击）→ `game2/mods/assets/art/ui/x360/x360_menu_bg.png`。
  为什么必须排除 ` selected`/` pressed`：这两条轨道在 reanim 里默认 alpha=1，全烘进去会出现粉红色高亮重影。
- 按钮：8 个（开始冒险/更多游戏方式/排行榜/成就/解锁/帮助与选项/返回/额外）逐条轨道取 rect，
  并把三态原图复制成 `<id>_idle/_hover/_pressed.png`，写出版式文件
  `game2/data/ui/x360_main_menu.json`（`{frame, camera_x, size, bg, buttons:[{id,label,rect,art}]}`）。
  rect 实测：`start_adventure [259,316,243,138]`、`more_ways [284,428,215,125]`、`leaderboards [506,362,179,137]`、
  `achievements [664,423,89,95]`、`unlock [771,426,92,91]`、`help [717,488,92,91]`、`return [836,485,90,96]`、`more [901,421,153,66]`。
- 官方美术照旧不入库（`.gitignore` 已忽略 `game2/mods/assets/`）。

### 4.6.4 场景、交互与路由

- `game2/scenes/ui/x360_main_menu.tscn` + `game2/scripts/ui/x360_main_menu.gd`：
  `TextureButton` 三态贴图直接改用原版 PNG（不再自绘 hover 框）——
  鼠标悬停**或**键盘/手柄焦点进入时把 `texture_normal` 换成 `selected` 图，就是原版的品红发光。
- **焦点导航按原版 `MainMenu.menu.txt` 的 `SetGameLinks` 抄下来**（`LINKS` 常量），方向键/手柄可以在
  石头、箭头、四朵花之间按原版路径移动；`focus_entered` 同样触发发光。
- 默认按钮 `grab_focus()`（原版进主菜单时"开始冒险模式"就是选中态）。
- 左下角小字 `用户：<名> · 已通关 N · 点击换用户` 是**我们自己加的**（X360 原版没有用户概念），
  点击或按 `U` 打开换用户对话框（沿用 R2 的 `SaveStore` 分目录存档）。
- 路由：`splash.gd` 默认 → `x360_main_menu.tscn`；`PvZ_TV_MENU=1`/`--tv-menu` 回 §4.5 的 TV 版，
  `PvZ_HD_MENU=1`/`--hd-menu` 回 §4.4 的 HD 版；`root.gd` 的 `PvZ_MENU`、`settlement.gd` 的 `BOOT_SCENE`、
  战斗屏"返回主菜单"全部指向 X360 版。
- 驱动增强：`game2/scripts/debug_driver.gd` 新增 `PvZ_PRESS`（`"秒:Down;秒:Enter"`，按 Godot 键名发送
  按下+抬起事件），用于验证"方向键移动焦点 + 回车触发"这条手柄式路径。

### 4.6.5 第二/三屏：墓地与车库（R3.6.1）

原版前端是**一个 reanim 场景里的三个房间**（`camera` 轨道 x=0/1280/2560），所以第二、三屏不需要另找美术，
用同一套解码数据换 `camera_x` 重烘即可：

| 房间 | camera_x | 背景层数 | 按钮（菜单真值） |
| --- | --- | --- | --- |
| 主菜单 | 1280 | 34 | 开始冒险 / 更多游戏方式 / 排行榜 / 成就 / 解锁 / 帮助与选项 / 返回 / 额外 |
| 墓地"更多游戏方式" | 0 | 66 | 益智模式 / 迷你游戏 / 生存模式 / 对战 / 组队 / 返回 |
| 车库"花园 / 商店 / 图鉴" | 2560 | 28 | 商店 / 图鉴 / 禅境花园 / 邮件 / 返回 |

- 产物：`game2/mods/assets/art/ui/x360/x360_graveyard_bg.png`、`x360_garage_bg.png` +
  11 个按钮的三态图；版式 `game2/data/ui/x360_graveyard.json`、`x360_garage.json`（rect 由 reanim 轨道算出，
  如 `puzzle [322,327,100,115]`、`survival [433,403,138,77]`、`minigames [605,321,104,134]`、
  `vs [710,387,101,70]`、`vs_coop [712,453,99,73]`、`back_stone [889,433,112,92]`、
  `shop [480,473,164,68]`、`almanac [651,465,165,59]`、`zengarden [871,450,180,147]`、
  `mail [390,394,89,70]`、`back_ball [246,357,133,78]`）。
- 场景：`game2/scenes/ui/x360_submenu.tscn` + `game2/scripts/ui/x360_submenu.gd`，
  `setup("graveyard" | "garage")` 按房间重建；主菜单"更多游戏方式" → 墓地、"额外" → 车库。
  **"额外"进车库是推测**（原版也许是 Xbox Live/额外菜单入口），文档与代码注释都标了推测。
- 焦点导航同样照抄 `SetGameLinks`，注意**签名是 `<上> <下> <左> <右>`**（第一版误按上下两组解析，已改）：
  墓地 `VS -1 VS_COOP MINIGAMES BACK_STONE` 等；车库 `STORE -1 MAIL ALMANAC` 等。
  主菜单也据此修正为 `START_ADVENTURE -1 MORE_WAYS -1 HOUSE`（右→排行榜、下→更多游戏方式）。
- 退出路径：墓地/车库的"返回"按钮或 `Esc` 回主菜单。

### 4.6.6 验收（[已验证]）

| 验收项 | 结果 | 证据 |
| --- | --- | --- |
| X360 主菜单空闲（原版三屏场景的主菜单房间、原版中文刻字、默认选中"开始冒险模式"） | ✅ | `docs/evidence/game2-r3x-main-menu-1280x720.png` |
| 悬停"排行榜"→ 原版品红发光 + 底部提示行 | ✅ | `docs/evidence/game2-r3x-main-menu-hover-1280x720.png` |
| 方向键移动焦点（两次 `Down` 落到"成就"，成就花发光） | ✅ | `docs/evidence/game2-r3x-main-menu-keyfocus-1280x720.png` |
| 点/回车"开始冒险模式"→ 1-1 战斗 | ✅ | `docs/evidence/game2-r3x-main-menu-to-battle-1280x720.png` |
| 启动画面 → X360 主菜单（默认路由） | ✅ | `docs/evidence/game2-r3x-splash-1280x720.png`、`game2-r3x-main-menu-1280x720.png` |
| 背景烘焙产物（34 层，无按钮重影） | ✅ | `docs/evidence/game2-r3x-menu-bg-1280x720.png` |
| 主菜单"更多游戏方式" → 墓地屏（益智/迷你/生存/对战/组队/返回 全部落在原版墓碑上，默认选中"对战"发光） | ✅ | `docs/evidence/game2-r3x2-graveyard-1280x720.png` |
| 墓地屏方向键 `Right` → 焦点落到"返回"（原版 `BACK_STONE -1 -1 VS`），回车回主菜单 | ✅ | `docs/evidence/game2-r3x2-graveyard-back-focus-1280x720.png` |
| 主菜单"额外" → 车库屏（商店/图鉴/禅境花园/邮件/返回，默认选中"商店"发光） | ✅ | `docs/evidence/game2-r3x2-garage-1280x720.png` |
| 键盘全流程：主菜单 `Down` → `Enter` 进墓地 → `Right` → `Enter` 回主菜单 | ✅ | `build/logs/r3y/k1-0*.png` |
| 两房间背景烘焙产物（无按钮重影，墓地闪电/乌鸦/墓碑、车库木桌/温室/雕像均为原版层） | ✅ | `docs/evidence/game2-r3x2-graveyard-bg-1280x720.png`、`game2-r3x2-garage-bg-1280x720.png` |
| `import` / `verify` | ✅ `exit=0 missing=0 script_errors=0` | `build/logs/game2-r3x*.txt` |

### 4.6.7 遗留

1. 三个房间的**按钮都已摆好并可按**，但除"开始冒险模式"外都还是"尚未接入"提示：
   排行榜/成就/解锁/帮助与选项/返回街机（主菜单），益智/迷你/生存/对战/组队（墓地），
   商店/图鉴/禅境花园/邮件（车库）。
2. 车库入口（主菜单"额外"）是推测，等原版流程核对后再定。
3. 背景是**静态烘焙**：原版会飘云、闪阳光、闪电、戴夫/僵尸动作都是 reanim 动画，本轮先固定在一帧；
   需要时可以复用 `tools/tv-reanim-decode.py` 的逐帧数据驱动 `Sprite2D` 播动画。
4. 原版 X360 主菜单没有"用户/存档"概念，左下角用户与通关数是移植版自加，位置与字号后续可再调。
5. `x360_submenu.gd` 的标题（左上"更多游戏方式"/"花园 / 商店 / 图鉴"）是自加中文提示，原版没有文字标题。
6. 选关屏是移植版自加（X360 原版没有这一屏），11 关清单取自旧工程资源；其中 10 关尚无重写版关卡数据，
   卡片一律显示"尚未实现"并叠锁，等逐关实现后再放开。
7. 「白天·测试关」与各 Boss 关是否保留为正式关卡待定（旧工程里它们是测试/ Boss 变体）。


### 4.6.8 冒险选关屏（R3.6.2，移植版自加页面）

X360 原版没有独立"选关列表"屏：点"开始冒险模式"直接进关卡。重写版要一眼看到 11 关入口，
所以这里补一屏**移植版自加**的选关界面（思路与旧工程 `02AdventureChooesLevel.tscn` 同源）：
背景用 TV `Challenge_Background.jpg`（高斯模糊 16 + 压暗到 0.42，避免原图中间的木质横幅抢戏），
卡片缩略图用 TV `background1..6boss.jpg` 居中裁成 400×225，锁用 TV `lock.png`。

| 项 | 实现 |
| --- | --- |
| 关卡清单 | `game2/data/levels/index.json`（11 条，字段 `id/name/area/legacy/thumb/level_file/implemented`），清单来自旧工程 `game/resources/level_date_resource/mode_adventure/` 的 11 个 `.tres` |
| 素材管线 | `tools/adventure-select-assets.py` → `game2/mods/assets/art/ui/levels/`（`select_bg.jpg`、`lock.png`、`lock_open.png`、6 张 `thumb_*.jpg`） |
| 选关屏 | `game2/scenes/ui/adventure_select.tscn` + `game2/scripts/ui/adventure_select.gd`：4 列网格 264×148 卡片、区域缩略图、"可挑战/已通关/未解锁/尚未实现"角标（带半透明黑底 chip）、未解锁叠锁、右上角"已通关 N / M" |
| 解锁规则 | 第 1 关默认开放，其余需要前一关 `"<id>/cleared"`（沿用旧工程 `choose_level.gd` 的思路） |
| 传参 | `game2/scripts/battle/level_choice.gd`（`class_name LevelChoice`，`static var pending_id: String = "1-1"`）；`game2/scripts/battle/battle.gd:234` 读它作为 `_level_id` |
| 路由 | 主菜单"开始冒险模式" → 选关屏 → 1-1 战斗；`Esc` 回主菜单 |

**当前实情**：只有「白天 1-1」有重写版关卡数据（`implemented=true`），其余 10 条
（白天·测试关、黑夜、黑夜·Boss、泳池、泳池·测试关、浓雾、浓雾·Boss、浓雾·测试关、屋顶、屋顶·测试关）
显示"尚未实现"并叠锁，点击/悬停会提示对应的旧工程资源名（如 `adventure_03_pool_test.tres`）。

| 验收项 | 结果 | 证据 |
| --- | --- | --- |
| 选关屏（11 张卡片、第 1 张"可挑战"、其余挂锁、右上"已通关 0 / 1"） | ✅ | `docs/evidence/game2-r3z-adventure-select-1280x720.png` |
| 方向键移动焦点（可挑战/未实现卡片都有描边、提示行随焦点变化） | ✅ | `docs/evidence/game2-r3z-adventure-select-focus-1280x720.png` |
| 回车/点击「白天 1-1」→ 1-1 战斗（关卡数据生效，波次 0/6） | ✅ | `docs/evidence/game2-r3z-adventure-select-to-battle-1280x720.png` |
| `import` / `verify` | ✅ `exit=0 missing=0 script_errors=0` | `build/logs/r3z/` |

### 4.6.9 剩余四屏：图鉴 / 商店 / 选项 / 成就（R3.6.3）

TV/X360 包里没有这四屏的菜单脚本（`menu/` 只有主菜单、帮助、对战结算、对战设置），
它们是主机引擎里直接画的 → 沿用 D-17 的"**移植版自建页面**"做法：美术取自 TV 包，
版式与数据自建。四屏由 3 个并行子任务实现，Lead 统一接线与验收。

| 屏 | 场景 / 脚本 | 美术来源 | 数据 | 交互 |
|---|---|---|---|---|
| 图鉴 | `game2/scenes/ui/almanac.tscn` + `scripts/ui/almanac.gd` | `mods/assets/art/ui/screens/almanac/*`（索引/卡片/地面底图）+ 自烘缩略图 `almanac_plants/*.png`（48）、`almanac_zombies/*.png`（24） | `game2/data/almanac.json` | 方向键选格、Q/E 切植物/僵尸、翻页、Esc 返回 |
| 商店 | `store.tscn` + `scripts/ui/store.gd` | `screens/store/*`（`Store_Background.jpg`、`Store_Sign.png`、`Store_Car.png`、翻页/主菜单按钮、价格牌、SoldOut/ComingSoon、9 张 `storeSeedPack_*`） | `game2/data/store.json` | 方向键选品、Enter 购买（写 `coins` 与 `owned_<id>`）、Q/E 翻页、调试键 P 加金币 |
| 选项 | `options.tscn` + `scripts/ui/options.gd` | `screens/options/*`（背景草图、墓碑面板、复选框、滑条零件、九宫格按钮） | `SaveStore`：`opt_music_volume` / `opt_sfx_volume` / `opt_fullscreen` | 上下选行、左右调值、Enter 切换全屏、Esc 返回 |
| 成就 | `achievements.tscn` + `scripts/ui/achievements.gd` | `screens/achievements/help_menu_paper01.png`（纸）+ 自烘 12 枚徽章 `screens/ach/achmnt_*.png` | `SaveStore`：`ach_<id>` | 方向键浏览、K（调试）切换达成、Esc 返回 |

**成就徽章怎么来的**：TV 包只有 `compiled/reanim/achmnt_*.reanim.compiled`（无 XML reanim），
用 §4.6.2 的解析器 + 新增 `tools/tv-reanim-bake.py` 按帧烘成 PNG（12 个，fps=24）：
`python tools/tv-reanim-bake.py --glob "build/f0/tv-apk/assets/files/compiled/reanim/achmnt_*.reanim.compiled" --frame 0 --outdir game2/mods/assets/art/ui/screens/ach`

**图鉴缩略图怎么来的**：GOTY pak 的 146 个 XML reanim 里挑植物/僵尸，用既有
`tools/reanim-bake.py --batch` 逐张 auto 选帧烘出（48 植物 + 24 僵尸，0 失败）；
个别 reanim 只含局部零件（如 `GatlingPea`/`SplitPea`），用"多帧取最大不透明面积"重烘过。

**四屏素材一键落地**：`tools/screen-assets.py`（82 个文件，缺 3 个：`SeedPacket_Shadow` /
`Coin_gold` / `Coin_silver`，金币改用文字代替）。

**验收（[已验证]）**：

| 项 | 结果 |
|---|---|
| 图鉴可开、网格/卡片/翻页/键盘/鼠标 | ✅ 截图 `build/shots/almanac/*` |
| 商店可开、购买扣金币与持久化、即将上架、金币不足、Esc | ✅ `build/shots/store/*` |
| 选项音量/全屏真生效、写存档 | ✅ `build/shots/options/*` |
| 成就 12 徽章灰显/高亮两态、持久化 | ✅ `build/shots/achievements/*` |
| 从 X360 主菜单 / 车库进四屏 | ✅ 主菜单「成就」「帮助」→ 成就/选项；车库「商店」「图鉴」→ 商店/图鉴；`build/shots/r3wire/*` |
| `-Action import` / `-Action verify` | `exit=0 missing=0 script_errors=0` |

证据：`docs/evidence/game2-r3s-almanac-1280x720.png`、`game2-r3s-store-1280x720.png`、
`game2-r3s-store-purchased-1280x720.png`、`game2-r3s-options-1280x720.png`、
`game2-r3s-achievements-1280x720.png`。

**遗留**：① 商店/图鉴 Esc 回主菜单（原版回车库房间）；② 金币没有游戏内产出（只有调试键 P）；
③ 图鉴"已收录"是"选中即记录"的简化语义；④ 成就达成没有游戏内触发（只有 K 键调试）；
⑤ 音乐/音效音量只写存档、尚未接 `AudioServer`（工程暂无统一音频总线）。

### 4.6.10 战前选卡屏（R3.6.4，移植版自加页面）

X360/PC 原版开打前会有“CHOOSE YOUR PLANTS”选卡屏，移植版之前是固定 6 张种子直接进战斗。
本轮按用户给的 iPad HD 参考图（m07523）补上这一屏，并让选择真正影响战斗。

**素材（Pad HD 2048 档，`--group '_2048'`）**
- `IMAGE_SEEDCHOOSER_BACKGROUND_TOP/MIDDLE/BOTTOM`：1164 宽的木框面板三段（top 含 “CHOOSE YOUR PLANTS” 烤字、
  middle 可纵向平铺、bottom 收边），导出为 `panel_top.png`/`panel_middle.png`/`panel_bottom.png`；
- `IMAGE_SEEDCHOOSER_BUTTON`(+`_GLOW`)+`IMAGE_SEEDCHOOSER_BUTTON2`/`IMITATERADDON`：LET'S ROCK 木牌及其高亮；
- 卡面直接复用 R3.6.3b 的 `IMAGE_SEEDPACKETS` 图集切图（`game2/mods/assets/art/ui/cards/`，130×180）；
- 顶部种子栏 / 阳光徽章 / 页码按钮 HD 里没有独立素材（原版由引擎绘制）→ 自绘。

**管线**：`tools/hd-chooser-assets.py`（`rx.cmd_sub(archive, resources, out, id, "_2048")`，注意 `cmd_sub`
收的是 `Rsb` 对象不是路径）→ `game2/mods/assets/art/ui/chooser/`。

**场景**：`game2/scenes/ui/seed_chooser.tscn` + `game2/scripts/ui/seed_chooser.gd`（立即模式 `_draw` +
`_gui_input` 命中测试，不为每张卡建 Control）。
- 版式：`COLS=7`/`ROWS=5`（一页 35 张，49 张分两页）、卡 74×100、面板 `Rect2(300,100,680,612)`；
  顶部 9 格种子槽（`MAX_SEEDS=9`）、阳光徽章、LET'S ROCK 木牌、页码与提示行。
- 卡片数据：`cards_index.json`（49 张）+ `game2/data/almanac.json` 的 `name/cost`（id 大小写不统一 → 统一
  `to_lower()` 建索引）；`CARD_ALIAS`（`Spikeweed→Caltrop`、`Kernelpult→Cornpult`）与 `CARD_FALLBACK`
  （Repeater/Spikerock/FlowerPot/Imitater 等图鉴缺项补原版费用）。
- `implemented` = 战斗里真有该植物（`BattleConfig.PLANT_DEFS`，当前 6 种）；未实现的卡整张半透明（alpha 0.42）
  且点击无效，避免“选了却种不出来”。
- 操作：鼠标 hover 提示 / 点击选中切换 / 点 LET'S ROCK 或 `R` 开打 / `Q`·`E` 翻页 / 方向键移动焦点 +
  `Enter`/`Space` 选中 / `Esc` 回选关屏；超过 9 张提示“种子栏已满”。

**接线**
- `game2/scripts/battle/level_choice.gd`：新增 `static var pending_seeds: Array[String] = []`（空 = 用内置 6 张）。
- `game2/scripts/ui/adventure_select.gd`：选关后 `Router.go(SEED_CHOOSER_SCENE)`，路由变为
  **冒险选关 → 战前选卡 → 战斗**。
- `game2/scripts/battle/battle.gd`：新增 `_seed_order`，`_resolve_seed_order()` 优先采用选卡结果（过滤
  `PLANT_DEFS` 里没有的、去重），否则回落 `BattleConfig.SEED_ORDER`；原 6 处 `BattleConfig.SEED_ORDER`
  引用全部改 `_seed_order`。

**验收（[已验证]）**
| 项 | 结果 |
| --- | --- |
| `-Action import` | `exit=0 missing=0 script_errors=0` |
| 选卡屏渲染 | 木框面板 + 49 卡两页 + 费用（100/50/150/25/175…）+ 默认 6 张金框对勾 + 未实现卡半透明 |
| 取消一张再开打 | 提示“已取消「豌豆射手」（当前 5/9）”，战斗种子栏只剩 5 张且顺序与选卡一致 |
| LET'S ROCK / `R` | 都进入 1-1 战斗 |
| 冒烟回归 | `battle_features_smoke` `pass=10 fail=0` |
| `-Action verify -Frames 150` | `exit=0 missing=0 script_errors=0` |

证据：`docs/evidence/game2-r3sc-seed-chooser-1280x720.png`（6 张默认选中）、
`game2-r3sc-seed-chooser-toggle-1280x720.png`（取消一张）、
`game2-r3sc-seed-chooser-to-battle-1280x720.png`（战斗中只剩所选的 5 张）。

**遗留**：①只开放了已实现的 6 种植物，其余 43 张卡是“有位不可选”；②没有“推荐配置/上次配置”记忆；
③原版的卡片拖拽排序、模仿者附加槽（`IMAGE_SEEDCHOOSER_IMITATERADDON`）未做；④说明文字用的是自拟中文。

### 4.6.11 战斗界面 HD 化与棋盘对齐（R3.6.5，2026-11-19）

用户反馈四项：阳光图被拉长且不在左上、卡槽不是一体、种植区与草坪对不上、割草机太大且没阴影。逐项修法：

| 问题 | 根因 | 修法 |
|---|---|---|
| 阳光图被拉长、不在左上 | 旧实现把 PC 版 `SeedBank.png`(446×87) 拉伸到 1060×120 | 改用 Pad HD 的 `IMAGE_SUNBANK`（**1026×298** 一体图：圆太阳徽章 + 插卡木槽 + 左下吊牌），按 `BANK_RECT=(0,0,641,186)` 等比放置 |
| 卡槽不是一体 | 每张卡自绘深色方块 + 费用黑条 | 卡片直接画整张 HD 种子包（自带木框），费用写字进卡面价格条（`draw_string_outline` 描边），选中/买不起用 tint 而非改色块 |
| 种植区对不上草坪 | `BoardGrid` 的 `ORIGIN=(250,140)`、`CELL=(110,112)` 是目测值 | 以 PvZ-Portable `GameConstants.h` 为唯一来源推导：`LAWN_XMIN=40 / LAWN_YMIN=80 / BOARD_OFFSET=220`、格 80×100；背景 1400×600 以 `KEEP_ASPECT_COVERED` 铺 1280×720（缩放 1.2、偏移 -200）→ `ORIGIN=(112,84)`、`CELL=(96,120)` |
| 割草机太大且没阴影 | 直接用 R2Ga 原始 1.6× 尺寸 | `MOWER_SCALE=0.78`（同时缩放 offset 保持贴地）、锚点改为格子底边 -8、新增 `_draw_mower_shadows()` 压扁画椭圆阴影 |

其余顺带：铲子槽换 HD `IMAGE_SHOVELBANK`（`SHOVEL_RECT=(648,14,109,146)`）、`MOWER_X` 205→96、草地格线透明度 0.14→0.07（原版无格线，只留极淡一层）、提示行下移到 y=688。

素材管线：`tools/hd-hud-assets.py`（`--hd/--out`，导 `IMAGE_SUNBANK`/`IMAGE_SHOVELBANK`/`IMAGE_SEEDPACKET_BLANK`/`IMAGE_SEEDPACKETGLOW` 到 `game2/mods/assets/art/ui/hud/`），实跑 `images=4 failures=0`。

验收（`PvZ_BATTLE=1`）：

| 项 | 结果 | 证据 |
|---|---|---|
| 左上角是一体木栏 + 太阳徽章 + 吊牌阳光数 | ✅ | `docs/evidence/game2-r3hud-battle-idle-1280x720.png` |
| 种子包嵌在栏内、费用在卡面价格条 | ✅ | 同上 |
| 植物按格子落位、与草坪条纹对齐 | ✅ | `docs/evidence/game2-r3hud-battle-planted-1280x720.png` |
| 僵尸行与格子行一致、割草机缩小并有阴影 | ✅ | `docs/evidence/game2-r3hud-battle-wave-1280x720.png` |
| `battle_features_smoke` | ✅ `pass=10 fail=0` | 铲子坐标改为取 `SHOVEL_RECT.get_center()`（`game2/tests/battle_features_smoke.gd`） |

遗留：①阳光银行长度固定（HD 素材是一整条），卡少于 6 张时右侧留白；②种子栏不随卡片数量伸缩（原版会拼中段）；③格线虽已很淡，仍比原版多一层。

### 4.6.12 动画循环修复 + HD 高视场背景（R3.6.6，2026-11-19）

用户游玩反馈两项：①植物/僵尸只播一遍动画就定格；②希望用上 HD 的高视场背景，窗口缩放时平滑裁切而不是整数缩放。

**① 动画只播一遍**：R2Ga 导出的 `Animation` 资源默认 `loop_mode = LOOP_NONE`，播完停在最后一帧。修法是在 `battle.gd` 的 `_find_clip_player()` 里统一把该动画设成 `Animation.LOOP_LINEAR` 再 `play()`——植物站立、僵尸走/吃、死亡等都走这条路径，一处覆盖全部。

**② HD 高视场背景**：
- HD rsb 里战斗背景是 `IMAGE_BACKGROUND1`（2048 档 **2800×1536**，比旧的 pak 重建图 1400×600 宽一倍）；
- 新增 `tools/hd-battle-bg.py`：导出图到 `game2/mods/assets/art/backgrounds/bg_day.png`，按"亮绿草地像素"量出草坪矩形 **(504,479,1489,918)**，换算出逻辑空间缩放 **0.5501** 与偏移 **(-77.25,-85.498)**，写 `battle_bg.json`；
- `BoardGrid` 换成 HD 几何：`ORIGIN=(200,178)`、`CELL=(91,101)`（9 列 × 5 行，草坪 819×505，底边 683）；
- `battle.gd _build_background()` 优先用 `Sprite2D` 画 HD 背景（按 `BoardGrid.BG_SCALE/BG_OFFSET` 放置，保证草坪与格子严格重合），缺失才回退旧图；
- 植物/僵尸统一缩放 1.6 → **1.52**（格子 96→91），割草机 0.78 → 0.74、`MOWER_X` 152。

**③ 窗口缩放平滑裁切**：`router.gd` 的 `_apply_layout()` 从"拉伸铺满"改成 **cover（等比铺满 + 居中裁切）**——`cover = max(win/设计分辨率)`，画布居中、超出部分裁掉；窗口比例不是 16:9 时裁边而不是压扁，拖动窗口是连续分数缩放，不再出现整数倍跳变。自动超采样按 `cover≈1` 判定（为 1 时原生 1:1）。

验收：

| 项 | 结果 | 证据 |
|---|---|---|
| 植物/僵尸动画持续循环（种下 8 秒后两帧仍有变化，11241 px 差异） | ✅ | `docs/evidence/game2-r3hd-anim-loop-compare.png` |
| HD 2800×1536 背景、草坪与 9×5 格严格重合 | ✅ | `docs/evidence/game2-r3hd-battle-hd-bg-1280x720.png` |
| 僵尸行/割草机/阳光在 HD 背景上落位正确 | ✅ | `docs/evidence/game2-r3hd-battle-hd-bg-wave-1280x720.png` |
| 1920×1080 等比放大、画面完整 | ✅ | `docs/evidence/game2-r3hd-window-1920x1080.png` |
| 1440×1080（4:3）裁切两侧、不拉伸 | ✅ | `docs/evidence/game2-r3hd-window-1440x1080-crop.png` |
| `battle_features_smoke` | ✅ `pass=10 fail=0` | 命令行输出 |
| `-Action verify -Frames 150` | ✅ `exit=0 missing=0 script_errors=0` | 命令行输出 |

遗留：①HD 背景没有割草条纹（原版条纹烤在图里，HD 版没有），目前靠 0.07 透明度的格线；②格子比例 91×101 与旧 96×120 不同，植物/僵尸缩放是目测调平的；③其他关卡背景（黑夜/泳池/屋顶，`IMAGE_BACKGROUND2..6`）尚未接入。

**补充（2026-11-20，用户对照 iPad 参考图指出「种子卡片偏下、略微溢出卡槽、需要左移」）**：按 `sunbank.png` 原图实测内槽为画布坐标 (205,24,796,204)，按 0.6248 缩放到逻辑空间约 (128,15,497,128)，`CARD_AREA` 从 `(132,26,496,122)` 改为 **`(128,15,498,128)`**：卡片整体上移 11px、左移 4px，6 张卡（每张 79.7×110.3）落在槽内不再压到内槽阴影。证据 `docs/evidence/game2-r3hud-seedbar-aligned-1280x720.png`。

### 4.6.13 全 49 种植物 + 五关背景 + 割草条纹/关卡牌/旗标条（R3.6.7，2026-11-20）

用户确认"其余 43 种植物、五关背景、底部 HUD 都做"后，一次性补齐战斗侧的三块内容。

**① 关卡背景与屋顶仿射棋盘**
- 新增 `tools/hd-level-assets.py`：从 Pad HD rsb 的 `_2048` 组导出 `IMAGE_BACKGROUND1..5`（2800×1536，白天/黑夜/泳池/浓雾/屋顶）到 `game2/mods/assets/art/backgrounds/bg_{day,night,pool,fog,roof}.png`，清单 `hd_level_assets.txt`；HD 侧**没有** 6 号背景（原 `IMAGE_BACKGROUND6` 在本作 HD 包里不存在）。
- 白天/黑夜/泳池/浓雾共用同一套几何（`BG_SCALE=0.5501`、`BG_OFFSET=(-77.25,-85.498)`、9×5 格），叠网格验证四张图草坪完全重合；泳池 0–1 行草地、2–3 行水面、4 行草地。
- 屋顶砖面是斜的（每列约 -12px），`BoardGrid` 由"轴对齐原点+格尺寸"改成**通用仿射棋盘**：`_u/_v/_origin` 三向量 + `configure(background)`，`LEVEL_TRANSFORMS["roof"] = {u:(113.3,-12.2), v:(10,95), origin:(250,225)}`；`cell_of()` 用 2×2 逆矩阵解 t，`cell_quad()` 返回四角，`lawn_rect()` 取四角包围盒。
- 屋顶按原版规则**没有割草机**；泳池只有草地行有割草机（水面两行跳过）。

**② 割草条纹、关卡牌、旗标条**
- `_draw_lawn_stripes()`：沿 `STRIPE_DIR=(1,-0.55)` 每 54px 一条斜带（alpha 0.10），用 `Geometry2D.intersect_polygons` 裁到草坪多边形——HD 背景本身没有烤条纹，这一层把它补出来。
- `_draw_level_plaque()`：底部中央 200×26 暗底 + 金边 + 关卡名（如"黑夜 2-1"），`LEVEL_PLAQUE_RECT=(566,690,200,26)`。
- `_draw_flag_meter()`：右下 238×34 旗标条（`FLAGMETER_RECT=(1000,668,238,34)`），HD 素材 `IMAGE_FLAGMETER`(576×74)/`_FILL`(548×42)/`_FLAG`(80×68)/`_FLAG_POLE`(16×98)/`_HEAD`(60×62)，绿色进度按 `波次/总波` 截断填充，旗杆画在"半程旗"与"终点旗"两处、僵尸头随进度移动，右端叠 `%d/%d` 文字。

**③ 49 种植物可玩**
- 素材：`tools/r2ga-convert.py --only "Blover,Cabbagepult,...,Pot"` 批量转换 42 个植物 reanim（另加 `PeaShooterSingle`，共 56 个 tscn）；报告 `build/f29/plant-convert.json`（42 converted / 0 failed）。
- 数值：`game2/scripts/battle/battle_config.gd` 重写为 49 项 `PLANT_DEFS`，按 **archetype（kind）** 归类：`shooter / producer / wall / instant / mine / lobber / aoe / spike / base / support / chomper / squash / torch`，字段含 `fire_interval/damage/count/rows_wide/backward/homing/slow/splash_cells/sun_interval/sun_amount/effect/radius_cells/arm_time/chew_time/trigger_cells/interval/aoE_cells/freeze_time`。
- 行为：`battle.gd` 的 `_tick_plants()` 按 kind 分派到 `_tick_shooter/_tick_lobber/_tick_aoe/_tick_spike/_tick_chomper/_tick_squash` 等；`_tick_peas()` 支持直线/抛投（`kind:"lob"`）、反向弹、追踪弹、溅射、火炬树桩点燃（伤害×2）；`_tick_zombies()` 增加地刺持续伤害、大蒜换行、魅惑菇反水。
- 种植规则：`_plant_at()` + `_planting_block_reason()`——水面必须先在睡莲上种（`_bases` 承载位，不占 `_plants`），屋顶必须先放花盆；否则提示"水面要先种睡莲"/"屋顶要先放花盆"。
- 调试开关 `PvZ_CARDS=a,b,c` 可覆盖种子栏，`PvZ_LEVEL=<id>` 可直接进指定关，便于截图与回归。

**④ R2Ga 多轨道动画的离线合并（关键修复）**
- 现象：三线射手只画出一株叶子和一个头，西瓜投手缺甲板。根因是 R2Ga 把 reanim 的**每个轨道组**导出成独立 `.tres`，而每个 `.tres` 都给全部 Sprite2D 写 visible/position/texture 全量 track、对非本组精灵把 texture 写成 null——只播 `idle` 就只剩本组零件（SunFlower 29/29 正常，ThreePeater 9/36、Melonpult 12/16）；实测并行播多个 AnimationPlayer 会互相覆盖成 null，不可行。
- 解法：新工具 `build/f30/merge_idle_anims.py` 离线把"真正给某精灵贴图"的片段 track 合并进游戏实际播放的基底片段（`PLANT_CLIP` 里的 `idle`/`full_idle`），按 `CLIP_PRIORITY` 选拥有者、跳过 shooting/attack 等动作片段，并按各自文件的 `ext_resource` id 空间重映射贴图引用。结果 `filled=72 still_empty=217`（残留都是攻击/眨眼占位精灵），游戏代码零改动。

验收：

| 项 | 结果 | 证据 |
|---|---|---|
| 五关 HD 背景 + 格线重合（白天/黑夜/泳池/浓雾） | ✅ | `docs/evidence/game2-r3pl-level-{day,night,pool,fog}-1280x720.png` |
| 屋顶斜砖 + 仿射格线 + 无割草机 | ✅ | `docs/evidence/game2-r3pl-level-roof-1280x720.png` |
| 割草条纹 / 关卡牌 / 旗标条 | ✅ | 同上五张（底部"黑夜 2-1"、右下 `1/10` + 僵尸头） |
| 泳池：水面必须睡莲、睡莲可承载植物 | ✅ | `docs/evidence/game2-r3pl-plants-lilypad-1280x720.png` |
| 屋顶：必须先放花盆、花盆可承载植物 | ✅ | `docs/evidence/game2-r3pl-plants-flowerpot-1280x720.png` |
| 多轨道植物动画完整（三线射手三头） | ✅ | `docs/evidence/game2-r3pl-plants-threepeater-1280x720.png` |
| 新植物混测（双发/三线/西瓜/地刺/火炬/大嘴花） | ✅ | `docs/evidence/game2-r3pl-plants-mix-1280x720.png` |
| `battle_features_smoke` | ✅ `pass=10 fail=0` | 命令行输出 |
| `-Action verify -Frames 150` | ✅ `exit=0 missing=0 script_errors=0` | 命令行输出 |

遗留：①屋顶棋盘是按砖面四角目测拟合的，个别格子中心仍偏几像素；②金币产出仍是"阳光替代"，经济系统未做；③冰车/气球僵尸等特殊僵尸、投石车/蹦极等 24 种僵尸只做了图鉴，未接战斗；④模仿者（`imitater`）只有卡面与数值，复制逻辑未做。


**补充（2026-11-20，用户反馈「卡片间距偏大 / 植物偏大 / 西瓜投手位置不对」）**：三处一并校准。

- 缩放：`ANIM_SCALE` 1.52 → **1.14**（= HD 格宽 91 / 原版格宽 80，原版 reanim 坐标就是 80×100 格内局部坐标）；新增 `PLANT_SCALE = 1.14` 供植物/承载位单独微调；割草机 `MOWER_SCALE` 0.74 → **0.99**（有效缩放仍约 1.13，观感不变）。
- 锚点：植物与承载位（睡莲/花盆）不再用「可见包围盒底边中点」对齐格底中点，改为按 PvZ 规则把 **reanim 原点对齐格子左上角**——`_cell_top_left(cell) = BoardGrid.cell_quad(cell)[0]`，`_instantiate_actor(scene, clip, PLANT_SCALE, p_origin_anchor = true)` 时 `offset = Vector2.ZERO` 不做包围盒偏移（依据 `PvZ-Portable` `Board.cpp:8846/8879` `GridToPixelX/Y = col*80/row*100 + LAWN_XMIN/YMIN`，`Plant.cpp` 里植物 reanim `mIsAttachment = true`、原点即格线交点）。僵尸/割草机仍用包围盒底边中点对齐地面点。
- 卡片：`CARD_GAP` 4 → **2**（6 张卡时疏密更接近原版，卡片全部落在 HD 木槽内）。
- 效果：西瓜投手此前的偏位根因是**包围盒不对称**（`Melonpult/idle` 可见包围盒 x -34..77.4、中心 21.7，旧逻辑把包围盒中心对格心 → 主体右偏约 31px）；改用原点对齐后身体落在本格中心、篮子按原版向左探到邻格，外观与原版一致。
- 证据：`docs/evidence/game2-r3sz-plants-1280x720.png`（1:1 比例后的战局）、`docs/evidence/game2-r3sz-plants-anchor-1280x720.png`（叠加格子边界核对锚点）。
- 回归：`import exit=0 missing=0 script_errors=0`；`battle_features_smoke RESULT pass=10 fail=0`；`verify exit=0 missing=0 script_errors=0`。

**补充（2026-11-20，用户反馈「植物眼睛有两对 / 没有攻击动画 / 僵尸各组件自转好几圈」）**：动画管线三处修正。

- **自转根因**：R2Ga 把 reanim 角度换算成弧度后又归一化到 [0, 2π)，相邻关键帧因此在 6.28 ↔ 0 之间跳变，Godot 线性插值就变成原地转一整圈（`Zombie_walk.tres` 的 `Anim_innerarm3:rotation` 原始首帧 = [6.181956, 0.008727, 0.122173, …]）。修复：`build/f32/fix_anims.py` 的 `unwrap_rotations()` 对所有 `.tres` 的 `:rotation` 关键帧做连续解缠（相邻差 > π 就补 ±2π），本次共修正 **5594 个关键帧**（`Zombie_walk` 解缠后首帧变为 6.182 → 6.292 → 6.405，单帧最大变化 0.143 rad）。
- **两对眼睛根因**：`*_blink*.png` 是眨眼/闭眼**覆盖层**，被合并进站立片段后一直 `visible=true`，盖在本来就已经画了眼睛的头贴图上（如 `Sunflower_head.png` 57×43 已含睁眼，`Sunflower_blink2.png` 30×16 是闭眼层）。修复：`hide_blink()` 把所有贴图名含 `blink` 的 Sprite2D 的 `:visible` 关键帧强制 `false`（**91 条 track**）。
- **没有攻击动画**：`build_attack()` 为每株植物从动作片段（`shooting / shooting1 / attack / bite / shoot / splitpea_shooting / grab / attract / block / jumpup` 里第一个存在的）离线合成 `<Scene>_attack.tres`：动作片段画出来的精灵整段搬进来，动作时不画的站立姿势精灵强制隐藏；再由 `patch_tscn()` 把该 Animation 注册进**基底片段那个 AnimationPlayer** 的 library（键名 `attack`、`load_steps` +1）。共生成 **27 个**攻击片段。
- **运行时接入** `game2/scripts/battle/battle.gd`：新增 `_play_plant_attack()`（播 `attack`、`loop_mode = LOOP_NONE`、时长取"最后一帧关键帧时间"而不是 R2Ga 统一的 `length = 2.0`）、`_restore_plant_idle()`（播完回站立片段，基底片段名在 `_find_clip_player()` 里存到 `player.set_meta("base_anim", ...)`）、`_update_actors()` 改收 `delta` 并递减 `attack_timer`；在 `_tick_shooter()` / `_tick_lobber()` / `_tick_aoe()` / `_tick_chomper()` / `_tick_squash()` 的出手点各调一次。
- **验证**：新探针 `game2/tests/probe_attack.gd`（`godot --headless --path game2 res://tests/probe_attack.tscn`）逐场景比对"站立 vs attack"在 5 个采样时刻的精灵可见性/贴图/位置/旋转/缩放，并检查站立片段里没有可见的 blink 精灵 → `RESULT scenes=27 ok=27 bad=0`；`import exit=0 missing=0 script_errors=0`；`battle_features_smoke RESULT pass=10 fail=0`；`verify -Frames 150 exit=0 missing=0 script_errors=0`。
- **证据**：`docs/evidence/game2-r3an-battle-anim-1280x720.png`（战局全景）、`game2-r3an-plant-attack-seq.png`（豌豆射手连发 8 帧，喷口/头部姿态逐帧变化）、`game2-r3an-zombie-walk-seq.png`（连续 10 帧走路，手臂不再整圈旋转）、`game2-r3an-plant-eyes.png`（向日葵/豌豆射手各只剩一对眼睛）。工具：`build/f32/fix_anims.py`、`build/f32/scan_clips.py`。

**补充（2026-11-20 第二轮，用户反馈「豌豆射手攻击时只剩头部、其他部位消失 / 每格植物相对画面偏下」）**

两处都是实现细节问题，与战斗数值无关：

1. **攻击动画只剩头部**：上一轮的 `build_attack()` 把动作片段当成"动作姿势的完整快照"，
   对"站立时可见、动作片段里不画"的精灵强制写 `visible=false`。但 R2Ga 导出的
   `shooting/attack/bite` 片段**只包含动作里真正变化的部件**，于是身体全被隐藏，只剩头。
   修正为"叠加式合并"：动作片段里**可见且带贴图**的精灵 → 用动作片段自己的 track；
   其余精灵 → 原样保留站立片段的 track。`probe_attack` 同步新增"攻击帧的贴图部件数
   不得少于站立帧"检查，27 个 `*_attack.tres` 全部通过（`RESULT scenes=27 ok=27 bad=0`）。

2. **植物相对画面偏下**：种植格几何 `ORIGIN/CELL` 是早期用 pak 重建图估的，
   与 HD 战斗背景（2800×1536）里的草坪不吻合——草坪上边 y≈134.5、下边 y≈688、
   左右 x≈183..1015，而旧棋盘从 y=178 开始、5 行只铺到 683，整体下移约 43px、
   行高也偏小。按 HD 背景实测重定 `BoardGrid.ORIGIN = (183, 134.5)`、
   `BoardGrid.CELL = (92.4, 110.7)`（5×110.7=553.5 铺满草坪高、9×92.4=831.6 铺满宽），
   植物、僵尸、割草机、格线、割草条纹、关卡牌随同一几何一起对齐；
   叠图核对见 `docs/evidence/game2-r3grid-align-1280x720.png`（红=旧格、蓝=新格）。

验证：`import exit=0 missing=0 script_errors=0`；`battle_features_smoke pass=10 fail=0`；
`verify -Frames 150 exit=0 missing=0 script_errors=0`。
证据：`game2-r3grid-align-1280x720.png`、`game2-r3grid-plant-cells-1280x720.png`、
`game2-r3grid-battle-1280x720.png`、`game2-r3atk-plant-shoot-seq.png`。
取舍：HD 背景草坪有轻微透视（上窄下宽约 3%），棋盘仍按平行四边形处理，
上下边留 ≤13px 误差；屋顶关继续走独立仿射 `LEVEL_TRANSFORMS["roof"]`。

## 4.7 打包与分发（R3.7，2026-11-19）

把 `game2/` 打成可直接运行的包，不需要安装 Godot 编辑器、也不需要散装的 `mods/assets/` 目录。

### 4.7.1 入口与产物

**入口**：`tools/pack-game.ps1`

```powershell
powershell -File tools\pack-game.ps1                 # 便携目录（默认）
powershell -File tools\pack-game.ps1 -Mode pck       # 只出资源包 build\dist\game.pck
powershell -File tools\pack-game.ps1 -Mode exe       # 单文件 exe（需先装导出模板）
```

**产物**：

| 产物 | 路径 | 体积 | 说明 |
|---|---|---|---|
| 资源包 | `build/dist/game.pck` | 65.9 MB | `--export-pack` 直接产出，含脚本/场景/`.godot/imported` 里的 `.ctex` 与全部素材 |
| 便携目录 | `build/dist/PvZ-Rewrite/` | 238.3 MB（4 个文件） | `PvZRewrite.exe`（Godot 4.7.2 引擎二进制）+ `game.pck` + `启动游戏.bat` + `README.txt` |
| 单文件 exe | `build/dist/PvZ-Rewrite.exe` | 约 66 MB（内嵌 pck） | 需导出模板 `%APPDATA%\Godot\export_templates\4.7.2.stable\` |

**便携包启动方式**：`PvZRewrite.exe --main-pack game.pck`（`启动游戏.bat` 已封装；引擎二进制同时支持编辑器模式和 `--main-pack` 运行时模式）。

### 4.7.2 验收（[已验证]）

**结论**：在 `build/dist/PvZ-Rewrite/` 里双击 `启动游戏.bat` 拉起游戏：

- 默认路由：TV 启动画面 → X360 主菜单（证据 `docs/evidence/game2-pack-portable-boot-splash-1280x720.png`、`game2-pack-portable-boot-menu-1280x720.png`）；
- `PvZ_MENU=1`：与编辑器内一致的 X360 主菜单，点击「额外」进入车库（`game2-pack-portable-menu-1280x720.png`、`game2-pack-portable-garage-1280x720.png`）。

### 4.7.3 已知限制

- 官方导出模板 `Godot_v4.7.2-stable_export_templates.tpz` 有 **1.22 GB**，本机下载约 0.3 MB/s（>1 小时），所以 `-Mode exe` 目前只是脚本入口、尚未产出单文件；便携目录方案已经可用。
- 当前 `game.pck` 是"全量包"（代码 + 素材）。Godot 4 的 `export_filter="customized"` 需要编辑器里逐文件勾选（或写 `[preset.N.files]`），命令行按 include_filter 过滤**不生效**（实测三种写法都还是 69 MB 全量），所以"代码包 / 素材包分离"暂未做——要做的话得生成 4333 行文件清单。
- 包内含从官方 `main.pak` 重建的美术与音效，按 §5 与 README 的版权约定**只可自用**，不入仓库、不再分发。

## 4.8 自适应超采样显示管线（R3.8）

需求来源：2560×1600/150% DPI 的屏幕上看 1280×720 原生画面会有明显锯齿/模糊，
需要"内部高分辨率渲染、再缩到窗口"。实现全在 `game2/scripts/router.gd`：

```
Window(root)
└─ SubViewportContainer（stretch=false, scale = 1/S）
   └─ SubViewport（size = 窗口 × S）
      └─ Control "LogicalCanvas"（1280×720，scale = 窗口×S / 1280）
```

- `_apply_layout()`：`container.size = win*S`、`container.scale = 1/S`、`viewport.size = win*S`、
  `host.size = DESIGN(1280×720)`、`host.scale = win*S/DESIGN`。
- **自动策略**：窗口正好 1280×720 → S=1（原生 1:1，实测截图字节数与改造前完全一致，无回归）；
  其它尺寸 → S=2（先 2× 渲染再降采样，锯齿明显减少）。思考见 `build/f24/cmp_ss.png`：
  在 1:1 窗口上强开 S=2 反而更糊（多了一次重采样），所以自动值必须按窗口尺寸判断。
- **强制覆盖**：环境变量 `PvZ_RENDER_SCALE=1..4`，或命令行 `--render-scale=N`（0 = 自动）。
- `game2/project.godot` 同步改为 `window/stretch/mode="disabled"`（否则引擎的 `canvas_items`
  拉伸会和自建缩放叠加，1920 下画面被放大 ~3 倍），并加 `window_width_override/height_override = 1280/720`。
- 踩坑：Router 是 autoload，`_ready()` 里直接 `get_tree().root.add_child()` 会报
  `Parent node is busy setting up children` → 必须 `add_child.call_deferred()`。

验收（[已验证]）：`build/f24/d1280_720-00.png`（与旧图字节数相同）、`build/f24/d1920_1080-00.png`
（1920×1080 铺满、文字干净、点击坐标映射正确）。

## 5. 风险

| 编号 | 风险 | 影响 | 应对 |
|---|---|---|---|
| RW-1 | HD 布局需自建（无 mainmenu.reanim） | R3 工期 +2-3 天，且还原度靠人工测量 | 已解包 80 张美术 + 视差层尺寸表；R3 先做"截图测量 + 分层拼装"，不追求逐像素还原；兜底：主界面退回 TV 素材（已有可用版本） |
| RW-1b | HD 贴图 alpha 是否预乘未定 | 合成时边缘发黑/发白 | R3 首屏时按 23% 抽样像素先验证，Godot 侧用 `CanvasItemMaterial.blend_mode` 或预乘校正 |
| RW-2 | ~~TV `mainmenu.reanim`/compiled 是 32-bit ARM 布局~~ | ~~启动界面动画不能直接用~~ | **已解除**（§4.6.2）：compiled 容器 + ARM32 payload 已按字节逆出，`tools/tv-reanim-decode.py` 可完整还原坐标 |
| RW-3 | 重写期间玩法进度落后 | 45 项改动迟迟不能开始 | R1 只做"原版 1-1"，玩法改动在 R1 之后按 `docs/design/30` 逐项加 |
| RW-4 | 字体授权 | 发布违规 | 只用 Noto Sans（OFL）；TV/HD 字体只在本地调试 |
| RW-5 | 存档格式重造 | 旧档不可用 | 重写版用自己的 JSON 存档，不承诺兼容旧 `.v4`/`.dmo`（回放后续再议） |

---

## 6. 下一步（R1 第二批）

R1 的核心闭环已经跑通（见 §4.1），第二批按"先看得像、再像原版"的顺序：

1. ~~**表现接入**：植物/僵尸静态帧贴图~~ ✅ 已完成。
2. ~~**动画方案**~~ ✅ 已完成：用户拍板用 R2Ga 重新转换（§4.2），植物/僵尸/割草机全部是真实 reanim 动画。
3. ~~**关卡数据外置**~~ ✅ 已完成：`game2/data/levels/1-1.json` + `LevelData`（build/f9/level-data-check.txt）。
4. ~~**结算**~~ ✅ 已完成：胜负跳 `settlement.tscn`，胜局写 `"1-1/cleared"` 存档（build/f10/settlement-report.md）。
5. **每步验收**：逐步出一张 `docs/evidence/` 图 + 更新能力表；前端/交互用引擎内驱动 `game2/scripts/debug_driver.gd`（`PvZ_SHOT_DIR`/`PvZ_CLICKS`/`PvZ_KEYS`，见 §4.3.3），纯逻辑用 `game2/tests/battle_features_smoke.tscn` 断言（headless）。
6. ~~**R1 收尾（本轮）**：僵尸死亡动画、波次播报、铲子、音效、土豆雷引爆反馈~~ ✅ 已完成（§4.1 末 5 行）。
7. ~~**R2 启动界面 + 主菜单**~~ ✅ 已完成（§4.3）：TV 启动画面、TV 系主菜单、选用户、引擎内截图驱动。
8. ~~**R3 主菜单**~~ ✅ 已完成（§4.4）：HD 2048 档素材管线 + 16:9 满屏主菜单 + hover 高亮 + 路由切换。
9. ~~**R3.6 主界面换 X360 版**~~ ✅ 已完成（§4.6）：compiled reanim 反解 + 34 层烘焙 + 8 按钮三态 + 原版焦点导航。
10. **R3 续**：①~~X360 第二/三屏（墓地/车库）~~ ✅ 已完成（§4.6.5），其余 7 个按钮仍是提示占位；②~~冒险 11 关列表~~ ✅ 已完成（§4.6.8，仅 1-1 可玩）；③~~图鉴 / 商店 / 选项 / 成就屏~~ ✅ 已完成（§4.6.9）；④~~选卡屏改用 HD 卡图~~ ✅ 已完成（战斗种子栏直接用 Pad HD `IMAGE_SEEDPACKETS` 卡图，§4.6.9）。
11. **R3.8 自适应超采样**：✅ 已完成（§4.8）；剩余只有「画质档位 UI」（选项屏目前只读展示 `--render-scale` 说明）。
12. **R3.6.4 战前选卡屏**：✅ 已完成（§4.6.10）；下一步是把其余 43 种植物的战斗实现补上，卡面与费用数据都已经就绪。
13. **R3.6.5 战斗界面 HD 化 + 棋盘对齐**：✅ 已完成（§4.6.11）；遗留「阳光银行不随卡片数伸缩」和「格线仍比原版多一层」。
14. **R3.6.6 动画循环 + HD 背景**：✅ 已完成（§4.6.12）；下一步可接黑夜/泳池/屋顶背景与割草条纹。
15. **R3.6.7 全 49 种植物 + 五关背景**：✅ 已完成（§4.6.13）；下一步是 24 种僵尸行为、金币经济、成就触发与音效。
9. **其他下一批**：阳光抛物线动画、卡片用原版卡图（`SeedPacket_Larger.png` + reanim 卡面）、更多植物/僵尸（按 `docs/design/30` 的 45 项改造逐个接）、触控适配。

> 已完成的两项"看起来像原版"补强：`Sun1.png` 替换种子栏/落地阳光图标、`LawnMower.tscn` 替换割草机红块（§4.2）。
