# 31 设计决策记录（Decision Log）

> 用途：记录**用户已拍板**的设计/工程决策，避免后续开发反复。编号 `D-##`。
> 与 `30-gameplay-design.md` 的 `Q-##` 对应：`Q` 是待确认问题，`D` 是已确认结论；确认后回填 `Q` 的状态。
> 倒序追加：新决策加在最上面。

---

## D-02 只重写/拼接 TV 版**主界面**；引擎与玩法继续 fork（不从零重写）

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（用户确认） |
| 状态 | **已确认（2026-11-19）**：范围 = **C 档全前端**；素材 = 有 TV 版 APK/解包目录；保真度 = **布局参考 TV、功能按原版** |
| 结论 | **不做全量重写**。引擎（`SexyAppFramework`/`PvzpLib`）、玩法与关卡（`Lawn`）继续基于 PvZ-Portable fork；**整层前端（标题/加载、主菜单、模式选择、选卡、商店、图鉴、结算、成就、制作人员）改为自研实现**，按 TV 版 16:9 布局重排，功能入口与原版一致。方案见 `docs/03-frontend-rewrite.md`。 |
| 理由 | 主界面不耦合玩法，是"自研代码"性价比最高的切入点；同时最早验证"宽屏布局 + TV 素材接入 + 自研 UI 层"三件事。全量从零需 8-14 人月且原版关卡数据在代码里（重写=重录），收益不足。 |
| 落地 | 新增 `src/ui/frontend/`（`FrontendScreen`/`UILayout`/`UIButton`…）+ `mods/ui/frontend/*.json`；`LawnApp::Show*/Kill*` 改为委托；保留 `--classic-ui` 回退；`LayoutContext` 由本层首次落地。按 A→B→C 增量交付，全前端约 **8-10 周（38-39 人日 + 缓冲）** |
| 仍未定 | ①是否保留 `--classic-ui`（建议保留）；②TV 版独有入口（对战/账号等）按"功能按原版"原则不做，若要保留需单独指定；③BGM/字体是否替换（建议沿用原版）；④TV 版 APK 存放路径（建议 `assets_private\tv\`） |

---

## D-01b（背景）曾经的“是否从零重写”评估

> 已被 D-02 取代（范围缩小为仅主界面）。保留结论备查：全量 clean-room 约 8-14 人月 vs fork 4.5-6 人月；且素材/IP 边界不因自研改变。详见 `01-tech-plan.md` ADR-009 的成本表。

---

## D-01 铁桶防具：血量与固定次数**并行**判定

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（用户确认） |
| 状态 | **已确认** |
| 决策 | 铁桶穿戴期间，`mHealth`（防具血量）与 `mHitCount`（受击次数）**两条判定同时生效，先到者触发掉落**。不是串联（不是"打够次数才开始掉血"），也不是只保留其中一条。 |
| 落地 | `Armor` 同时维护 `mHealth/mMaxHealth` 与 `mHitCount/mHitCountLimit`；`DamageArmor()` 每次命中同时扣血、累加计数；任一归零/达上限 → 进入 `FALLING`（掉落态）。 |
| 影响文档 | `30-gameplay-design.md`：C-05（已解决）、A-04（并行已确认）、Z04（✅，仅次数数值待定）、§2.1 `Armor` 字段表 |
| 仍未定 | ① `mHitCountLimit` 具体数值（Q-08 剩余项）；② 该并行规则是否也适用于**橄榄球头盔/铁门**（Q-08 剩余项）；③ 掉落时是否保留剩余血量比例（建议保留，待确认） |

---

## D-03 素材使用策略：GOTY pak 做游戏基线，TV 图只进自研前端，HD 卡只本地验证

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（Lead 基于实机验证提出） |
| 状态 | 建议，待用户确认 |
| 决策 | ①**游戏内资源**继续用玩家自备的中文 GOTY `main.pak`（实测可跑通到主界面）；②**TV 版素材**只作为自研前端（C 档）的图片来源，用我们自己的 `IMAGE_UI_*` id + JSON 布局引用，**不整树替换**（TV 清单比引擎少 300 个 id）；③**HD 卡片**只做本地提取/验证，发版不携带，必要时自绘替代；④发版字体用 OFL 字体（如 Noto Sans），商业字体（方正/华康等）只做本地预览。 |
| 理由 | 见 `05-official-archive-inventory.md`：中文 pak 实机跑通；TV 图为散装 png（无需转码）但清单不兼容；HD 图在 `main.rsb`（RSB v3）需解包；字体授权风险。TV 前端资产综合档位 **B**（背景/面板 A；主菜单是 reanim 场景需提取布局 B1；按钮 disabled 需补 B2），F0.5 约 2-3 人日。 |
| 落地 | 资源注入走 `20-asset-pipeline.md` 的清单重定向/多 pak 方案；前端资产映射表放 `mods/ui/frontend/assets-map.md`；CI 扫描安装包不含 `officialArchive/` 与商业字体。 |
| 仍未定 | HD 卡片的 RSB 解包器是否自研（1-3 天 spike）；TV 图风格与中文 GOTY 的混搭是否可接受（需 F0 资产表后 A/B） |

---

## D-04 基底切换：改用 Godot 开源复刻项目 PVZ-Godot-Dream

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（用户拍板：m01395「不行，还是采用 pvz godot 的开源项目作为基底吧」） |
| 状态 | **已确认** |
| 决策 | 实现基底从 PvZ-Portable（C++/SDL3）切换为 `hsk-dream/PVZ-Godot-Dream`（Godot 4.7 / GDScript）。`third_party/PvZ-Portable` 保留作对照与备选，不再作为主线。 |
| 理由 | 见 `docs/06-godot-basis-assessment.md`：工程已有原版玩法与全部界面、天生 16:9（1066×600 + `canvas_items`）；本机用自备 `main.pak` 自动重建 96.4% 资产后已跑到开始菜单（`build/logs/godot-run5.png`）。前端/宽屏/玩法迭代成本显著低于改 C++ 引擎。 |
| 落地 | 新工程目录 `game/`（从 `third_party/PVZ-Godot-Dream` fork）；资产重建三件套 `tools/godot-asset-gap.py`、`tools/godot-assets-build.py`、`tools/godot-assets-placeholder.py`；计划见 `docs/06` §7。 |
| 影响文档 | `00/01/02/03/10` 中 PvZ-Portable 专属实现章节降级为对照；`30`（玩法设计）与 `04/05/20`（素材盘点）继续有效。 |
| 仍未定 | 45 植物 + 防具/紫卡系统在 GDScript 下的落点（G4 阶段 spike）。 |

---

## D-05 接受非商用许可（Custom Non-Commercial License v1.0）

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（用户确认 D-G2） |
| 状态 | **已确认** |
| 决策 | 接受 PVZ-Godot-Dream 的非商用许可：项目可免费公开分发、修改、同人分享；**禁止任何商业用途**（含公司内部使用、SaaS/API）；不得把许可证改回 MIT。发布页与 README 写明许可、署名作者。 |
| 理由 | 用户目标是免费公开分发的同人改版，非商用约束不冲突。 |
| 落地 | README「许可与红线」章节；发布包附带 `LICENSE`（原样）与素材说明（不含官方素材）。 |
| 仍未定 | 是否需要在游戏内 Credits 页列出上游作者与素材来源（建议做）。 |

---

## D-06 鸿蒙暂缓：先跑通 Windows/Android，鸿蒙作为独立阶段

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（用户确认 D-G1） |
| 状态 | **已确认** |
| 决策 | 首发节奏调整：先做 Windows（开发/验证）与 Android（打包/触控），**鸿蒙推迟到 G6 独立阶段**。鸿蒙路线（Godot 4.4.1 降级 / 4.7 自移植）待 G5 后再拍板。 |
| 理由 | Godot 官方无可用 4.7 鸿蒙后端（PR #108553 未合并、仅 Vulkan、稳定分支 4.4.1），是当前最大不确定项；先用已验证的 Windows/Android 拿到可玩版本，避免被引擎移植卡住。 |
| 落地 | `docs/06` §7 里程碑顺序调整：G0→G1→G2→G3→G4→G5（Android）→G6（鸿蒙）。 |
| 仍未定 | G6 具体路线（A/B/C）与工期；Godot 4.4.1 降级可行性是否提前 spike（建议 G5 期间并行做 3 天验证）。 |

---

## D-07 发布形态：GDExtension 直读玩家自备 main.pak

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（用户确认 D-G3） |
| 状态 | **已确认** |
| 决策 | 发布版**不打包任何官方素材**；写一个 C++ GDExtension（Godot 扩展）在运行时从玩家自己的 `main.pak` 读取/映射资源，`assets/` 只存在于本地开发环境。 |
| 理由 | Godot 导出会把 `assets/` 打进 `.pck`，直接发导出包等于分发版权素材；GDExtension 方案合规且玩家体验最好（放 pak 即玩），还能顺带实现 TV/HD 素材覆盖（对应 `20-asset-pipeline` 的清单重定向/多 pak 思路）。 |
| 落地 | 新增 `game/addons/pvz_pak_loader/`（GDExtension，C++，读取 XOR + 记录表；GDVIRTUAL 资源加载钩子）；导出预设排除 `assets/`；发布说明写清"需自备合法游戏文件"。 |
| 仍未定 | 资源加载钩子的 Godot 4.7 API 方案（`ResourceFormatLoader` 扩展 vs 预解包到 `user://`）；工作量 2-4 周（G2/G3 之间做）。 |

---

## D-08 宽屏基准：先 1280×720 逻辑空间出可玩版

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（用户确认 D-G4） |
| 状态 | **已确认** |
| 决策 | 宽屏/大屏适配第一版按 **1280×720 逻辑空间**（= TV 版素材原生尺寸，16:9）实现；1080p/1440p 由 Godot 拉伸与 UI 锚点适配。是否升级到 1920×1080 逻辑空间，等可玩版验收后再定。 |
| 理由 | 工程现状是 1066×600（16:9），TV 素材原生 1280×720；直接上 1920×1080 需要整体重排 UI 且无对应素材。 |
| 落地 | `project.godot` 视图改 1280×720、`stretch/mode="canvas_items"` 保留；UI 锚点/容器逐屏校准（`docs/02` 的锚点清单仍可复用）。 |
| 仍未定 | 1080p 升版时机；4:3 经典模式是否保留。 |

---

## D-09 代码重写：新主线 `game2/`，旧工程 `game/` 降为参照实现

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（用户"同意"重写路线） |
| 状态 | **已确认** |
| 决策 | 不再往 `third_party/PVZ-Godot-Dream` 的 fork（`game/`）里加功能；新建自研工程 `game2/` 作为唯一主线，重写骨架/主循环/实体/UI/存档/触控。资产层（pak→assets 管线）与玩法规格（`docs/design/30`）**不重写**。 |
| 理由 | 旧工程 36 个自制 UI 素材缺失、骨架耦合、宽屏硬改、45 项玩法改动无处落；但它的资产重建、动画、关卡数据和已验收的 G1 行为可作参照。 |
| 落地 | `game2/`（`project.godot` 1280×720 + `AssetDB`/`Router`/`SaveStore` autoload）；`game/` 只读参照；方案文档 `docs/08-rewrite-plan.md`；R0 已验收（启动壳/路由/资产/字体/锚点，证据在 `docs/evidence/game2-r0-*.png`）。 |
| 仍未定 | 关卡数据是否复用旧工程 65 个关卡文件——倾向"复制数据文件、重写驱动代码"；动画方案已由 D-11 定案（用 R2Ga）。 |

---

## D-10 界面素材目标：启动界面用 TV 版，主界面用 Pad HD 美术与排版

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（用户拍板，原文："游戏的主界面使用 Pad HD（ipa）的美术素材和排版，游戏的启动界面使用 TV 版的美术素材"） |
| 状态 | **已确认**（推开此前 D-03"HD 只补卡片"） |
| 决策 | ①**启动界面**（Logo/标题/加载）用 TV 版素材；②**主界面**（主菜单/模式选择/选卡/商店/图鉴/结算）用 iPad HD 版（`main.rsb`）的美术素材并按其排版重做；③游戏内素材继续 pak 重建 + 自绘。 |
| 理由 | TV 素材原生 1280×720、与启动界面 16:9 契合；HD 素材分辨率高、界面上限更好，主界面按 HD 排版能显著提升观感。 |
| 落地 | TV：`build/f0/tv-apk/assets/files/` 散装 png（背景 1280×720 已确认）+ 覆盖层 `game2/mods/assets/`；HD：`officialArchive` 的 ipa `main.rsb`（RSB v3）已由 `tools/rsb-extract.py` **100% 解包**（880.8MB、80 张导出，见 `docs/07-hd-rsb-spike.md`），解出后只做**本地**排版参照与验证，不随包分发。 |
| 仍未定 | HD 主菜单布局需自建（无 reanim，截图测量 2-3 天）；HD 无中文、按钮文案烤图 → 中文走 TV 素材或叠字；4:3→16:9 重排方案；alpha 预乘待验证。 |

---

## D-11 动画统一用 R2Ga 转换（不接旧工程 `.tres`，不再用静态帧）

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（用户拍板，原文："把动画用R2Ga重新转换。顺便把123都做了"） |
| 状态 | **已确认**（替代 D-09"仍未定"里的动画方案，也替代 R1 先期的静态帧方案） |
| 决策 | 植物/僵尸/割草机/太阳的动画一律用 R2Ga（`third_party/PVZ_reanim2godot_animation`，作者 hsk-dream）从 pak 的 reanim 现场转换成 Godot 场景（`<Name>.tscn` + `Anim_<场景>_<片段>.tres`），在 `game2` 里实例化播放；旧工程 `game/` 的 524 个 `.tres` 动画**不接**；`tools/reanim-bake.py` 的静态帧管线降为备用（截图/图鉴/低端兜底）。 |
| 理由 | ①R2Ga 是 reanim→Godot 的成熟转换器（同一作者、商用项目在用），比自己写的烘焙器还原度高；②转换全自动、可重跑，游戏内动画与 reanim 数据同源；③避免两套表现数据（旧工程 `.tres` + 新烘焙帧）长期分叉。 |
| 落地 | `tools/pak-extract-bulk.py`（解 reanim/零件）、`tools/r2ga-convert.py`（批量转换 + 大小写补齐）、`build/f8/r2ga/r2ga.exe`（MSVC 本地构建）、`game2/mods/assets/{anim,reanim}/`（官方美术，`.gitignore` 忽略）、`game2/scripts/battle/battle.gd` 的 `_instantiate_actor`/`_find_clip_player`/`_mask_zombie_accessories`。 |
| 仍未定 | ①R2Ga 转换器是第 3 方代码，需在 `docs/20` 补一次合规核对（是否允许随工程分发其源码/二进制；当前只本地构建、不入库）；②同一 reanim 的多段动画名与游戏状态映射（walk/eat/death 等）只接了 walk/eat，死亡/受击动画待接；③转出场景体积偏大（`Zombie.tscn` 4.4MB），打包时需评估是否按需拆分。 |

---

## D-12 R2 前端实现方式：reanim 烘焙静态版式 + 透明热区 + 引擎内截图驱动

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（Lead 在 R2 实施中定，随后交付用户验收） |
| 状态 | **已确认**（R2 落地路径；R3 仍按 D-10 用 HD 素材重排） |
| 决策 | ①启动画面：TV `titlescreen.jpg` + `PvZ_Logo.png` + `LoadBar_dirt/grass` 进度条，代码搭建（`splash.gd`）；②主菜单：不接运行期 reanim 动画，改用 `tools/reanim-bake.py` 把 GOTY `SelectorScreen.reanim` 的 frame=70 烘成 1280×720 静态背景 `menu_bg.png`，按钮热区由逐轨道烘焙的包围盒导出 `menu_buttons.json`，界面用透明 `Button` 叠热区；③前端验收一律用引擎内 `debug_driver.gd`（`Input.parse_input_event` 模拟点击/输入 + `get_viewport().get_texture().get_image()` 截图）。 |
| 理由 | ①R2Ga 转出的 `SelectorScreen.tscn` 贴图由动画轨道赋值（节点无 `texture`），量不到按钮热区；②TV 主菜单只有 32-bit ARM `.compiled`，不能直接用；③本机桌面锁屏时 Win32 点击与屏幕截图全部失效，必须走引擎内驱动。 |
| 落地 | `game2/scenes/ui/{splash,main_menu}.tscn`、`game2/scripts/ui/{splash,main_menu}.gd`、`game2/scripts/debug_driver.gd`、`game2/scripts/root.gd`（`FIRST_SCREEN=splash`、`PvZ_MENU`、挂载驱动）、`build/f12/bake_menu.py`、`game2/mods/assets/ui/{menu_bg.png,menu_buttons.json,splash_bg.jpg,splash_logo.png,loadbar_*.png}`；证据 `docs/evidence/game2-r2-{splash,main-menu,menu-to-battle,change-user-dialog,user-switched}-1280x720.png`。 |
| 仍未定 | ①主菜单两侧 160px 是模糊延展（TV 素材 4:3），待 R3 HD 16:9 版式解决；②"点击这里，更改用户"是烘焙进背景的中文，与自绘对话框并存，R3 重排时统一；③迷你/益智/生存入口尚无对应关卡选择屏。 |

## D-13 R3 主菜单：HD 2048 档素材 + 自建 16:9 版式

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（Lead 执行用户 m05011 "先做R3"） |
| 状态 | 已确认 |
| 决策 | 主菜单改用 Pad HD（ipa）的 2048 档美术；版式自建，比例 16:9 满屏 1280×720；素材由 `tools/hd-ui-assets.py` 从 `main.rsb` 抽取并合成，不随发布包分发 |
| 理由 | HD 版没有可用的布局数据（坐标在加密二进制里、`compiled/reanim` 无 SelectorScreen/mainmenu）；HD 的四个模式是**独立墓碑图**而不是一整块石碑，正好可以自由排版；`BG1_A`+`BG1_B`(2048×1536) 拼起来铺满 16:9 优于 R2 的 4:3 烘焙图（R2 两侧是 160px 模糊延展） |
| 落地 | `tools/hd-ui-assets.py`（MANIFEST 29 项、`--group '_2048'`、`compose_background()`、`hd_ui.json`）；`game2/scenes/ui/hd_main_menu.tscn` + `game2/scripts/ui/hd_main_menu.gd`；`splash.gd` 默认跳 HD 菜单（`PvZ_TV_MENU=1` 回 R2 TV 版）；`root.gd` 的 `PvZ_MENU=1`、`settlement.gd` 的 `BOOT_SCENE`、战斗"返回"按钮全部指向 HD 菜单；`debug_driver.gd` 新增 `PvZ_MOTIONS` 验证 hover；证据 `docs/evidence/game2-r3-hd-menu*.png` |
| 仍未定 | ①HD 石头上的英文刻字要不要清掉重刻中文（现在中文是墓碑下方小标签）；②背景是 BG1 静态一帧，HD 原版是视差 + 昼夜循环；③迷你/益智/生存与图鉴/商店/选项/成就的选择屏 |

---

## 模板（复制用）

```
## D-XX 标题

| 项 | 内容 |
|---|---|
| 决策日期 | YYYY-MM-DD（谁拍板） |
| 状态 | 已确认 / 待确认 / 已废弃（替代 D-YY） |
| 决策 | 一句话结论 |
| 理由 | 依据（代码行号/文档/用户原话） |
| 落地 | 涉及的文件/字段/接口 |
| 仍未定 | 子问题（关联 Q-##） |
```

## D-14 R3 主菜单按 iPad HD 参考图复刻构图（2026-11-19）

- **背景**：用户给出 iPad HD 版主菜单截图并说"主界面大概是这个样子"（`m05298`/`m05299`），
  以此为准重排：左列宣传牌 + 排行榜木牌、左下戴夫、右侧岩石纪念碑
  （ADVENTURE 拱石 + MORE WAYS TO PLAY 石板），底部商店/图鉴/选项/成就图标。
- **岩石本体**：HD `main.rsb` 里没有整块岩石、也没有主菜单 reanim（`compiled/reanim/` 只有
  植物/僵尸/道具），因此用 `IMAGE_PUZZLE_PATCH`（石墙+三块墓碑+草地）当岩石体，
  用草叶/土堆压边弱化贴图直切边。
- **戴夫**：GOTY `CrazyDave.reanim` 经 R2Ga 转 Godot 动画后实例化到场景里（可播 idle），
  不用静态图；R2Ga 精灵是 reanim 坐标，需按可见包围盒底边中点对齐脚底。
- **中文名**：石块上保留 HD 的英文刻字，中文名放悬停提示行（不额外压标签，避免和原版版式冲突）。
  中文刻字重绘留作后续。
- 落地：`tools/hd-menu-compose.py`（背景合成）、`game2/scripts/ui/hd_main_menu.gd`（场景/热区/戴夫）、
  `tools/hd-ui-assets.py`（素材导出）。官方美术仍不入库（`game2/mods/assets/` 被 .gitignore 忽略）。

## D-15 主界面使用 TV 版美术与版式（2026-11-19，推翻 D-13/D-14 的默认地位）

- **背景**：User said (m05642)："算了，重新调整开发目标，主界面改为使用TV版的吧"。
  即主界面（启动画面之后的第一个屏）用 **TV 版美术与版式**，不再以 Pad HD 版式为主界面。
- **落地**：默认路由回 `game2/scenes/ui/main_menu.tscn`（TV 主菜单，背景是 GOTY `SelectorScreen.reanim`
  的 `frame=70` 烘焙图 `menu_bg.png`，1280×720，4:3 美术居中 + 两侧模糊延展）；
  `splash.gd`/`settlement.gd`/`battle.gd` 的返回目标同步改回；HD 版主菜单保留，用 `PvZ_HD_MENU=1`/`--hd-menu` 进。
- **定稿打磨**：hover 用金色描边框（不是整块色块）；用户名写进"欢迎回来，"木牌空白条；
  "点击这里，更改用户"用透明热区（美术里已烘焙该文字）；去掉 Godot tooltip 与多余的更改用户按钮。
- **理由**：TV 版主菜单美术与版式就是用户要的"原版那一屏"，而且已经在 R2 验证过（选择屏烘焙 + 透明热区）；
  HD 版式虽然分辨率更高，但 HD 没有整块岩石/主菜单 reanim，需要大量手工拼贴（见 D-14），
  且石块是英文刻字，与"TV 版界面为主"的原始目标不符。
- **影响**：R3 的原定义（"HD 主界面重排"）作废，R3 改为"主界面定稿（TV 版）+ 其余屏逐步落地"；
  HD 素材管线（`tools/hd-ui-assets.py`、`tools/hd-menu-compose.py`、`hd_main_menu.*`）保留备用。


## D-16 主界面定稿为 Xbox 360 版（美术与坐标来自 TV reanim 反解）

| 项 | 内容 |
|---|---|
| 决策日期 | 2026-11-19（用户 m06161 纠错） |
| 状态 | 已确认 |
| 决策 | 默认主界面 = **Xbox 360 版**（`game2/scenes/ui/x360_main_menu.tscn`）；美术与按钮坐标全部取自 TV APK（渡维移植的 X360 版）的 `reanim/mainmenu3`，经 compiled reanim 反解得到，不做"照截图重画/目测摆位" |
| 理由 | ①用户明确要 X360 版，并指出此前用 GOTY/PC 的 `SelectorScreen.reanim` 烘的版式"搞错了"；②`docs/00-prep-report.md`、`docs/20-asset-pipeline.md` §6.1 已确认 TV 版 = 渡维移植自 Xbox 360，所以 TV APK 内就是 X360 版式；③X360 主菜单是 reanim 场景（三屏连续、232 轨道），坐标与按钮三态都在文件里，反解比目测精确；④X360 版自带中文刻字，省掉 HD 版"清英文 + 刻中文"的工作 |
| 技术要点 | 外层 `[u32 0xDEADFED4][u32 解压大小][zlib]`；payload = `schema占位 + ReanimatorDefinition(ARM32) + i32 trackStructSize=20 + tracks + 每 track: name + i32 transformStructSize=48 + transforms + 每 transform 6 个 length-prefixed string`；校验=读完正好等于解压大小；`camera` 轨道证明是三屏场景，主菜单房间 `camera.x=1280`，取 `frame=340` |
| 落地 | `tools/tv-reanim-decode.py`、`tools/x360-menu-bake.py` → `game2/mods/assets/ui/x360/x360_menu_bg.png`（34 层）+ 8×3 按钮三态图 + `game2/data/ui/x360_main_menu.json`；`game2/scenes/ui/x360_main_menu.tscn` + `game2/scripts/ui/x360_main_menu.gd`（三态 `TextureButton`、`LINKS` 抄 `SetGameLinks`、`PvZ_PRESS` 驱动验证焦点）；路由默认改指 X360 版，TV/HD 版降为 `PvZ_TV_MENU`/`PvZ_HD_MENU` 可选 |
| 仍未定 | ①~~其余 7 个按钮与第二/三屏（墓地/车库）~~（第二/三屏已接，见 R3.6.1 补充）何时接其余按钮；②背景要静态烘焙还是改成运行期 reanim 播放（云飘/阳光）；③左下角"用户/存档"是移植版自加，样式是否保留 |

> D-15（主界面用 TV 版）由此被取代；D-13/D-14（HD 版式）保留为可选皮肤。

- **补充（R3.6.1）**：X360 前端是**一个 reanim 场景里的三个房间**（camera.x = 0/1280/2560），
  因此墓地屏（更多游戏方式）与车库屏（商店/图鉴/花园/邮件）不需要新美术，只需换 `camera_x` 重烘
  （`tools/x360-menu-bake.py --room graveyard|garage`），坐标仍全部来自 reanim 轨道而不是截图目测。
  焦点导航照抄 `menu/MainMenu.menu.txt` 的 `SetGameLinks`，其签名是 `<上> <下> <左> <右>`。

### D-17 冒险选关屏是移植版自加页面（R3.6.2）

- **决定**：在 X360 主菜单与战斗之间补一屏"冒险模式选关"，4×3 卡片网格、11 个关卡入口。
- **理由**：
  1. X360 原版没有选关列表，点"开始冒险模式"直接进关卡；但重写版要逐步实现 11 关（对应旧工程
     `game/resources/level_date_resource/mode_adventure/` 的 11 个 `.tres`），没有选关屏就无法表达进度。
  2. 素材沿用 TV 版（`Challenge_Background.jpg` 模糊压暗作底 + `background1..6boss.jpg` 裁缩略图 + `lock.png`），
     与旧工程选关界面的素材思路一致，视觉上仍是"这一套官方美术"。
- **落地文件**：`tools/adventure-select-assets.py`、`game2/data/levels/index.json`、
  `game2/scenes/ui/adventure_select.tscn`、`game2/scripts/ui/adventure_select.gd`、
  `game2/scripts/battle/level_choice.gd`（关卡 id 传参）。
- **边界**：只有 1-1 有重写版关卡数据，其余 10 关显示"尚未实现"挂锁；Boss / 测试关是否保留待定。
- **仍未定**：卡片翻页（超过 12 关时）、已通关徽章样式用不用 TV `trophy` 素材、选关屏的进场动画。


## D-18 打包与分发：`--export-pack` + 便携目录，暂不追单文件 exe（2026-11-19）

- **决定**：交付形态定为「`game.pck`（全量）+ 引擎二进制 + 启动脚本」的便携目录，入口脚本 `tools/pack-game.ps1`；`-Mode exe` 只保留脚本分支，等导出模板可用再启用。
- **理由**：
  - `godot --export-pack` **不需要导出模板**（实测直接产出 65.9 MB 的 pck），而 `--export-release` 需要 1.22 GB 的 `export_templates.tpz`，本机下载约 0.3 MB/s，等待成本过高；
  - 引擎二进制本身支持 `--main-pack` 运行时模式，便携目录已验证可独立启动（X360 主菜单 + 车库都正常），不需要编辑器工程目录，也不需要安装 Godot；
  - Godot 4 的 `export_filter="customized"` 在命令行下按 include_filter 不生效（三种写法都产出全量包），所以「代码包 / 素材包分离」暂缓，先保证"能打包、能运行"。
- **落地文件**：`tools/pack-game.ps1`、`game2/export_presets.cfg`（单预设 `Windows Desktop`、`binary_format/embed_pck=true`）、产物 `build/dist/game.pck` 与 `build/dist/PvZ-Rewrite/`。
- **边界/仍未定**：① 单文件 exe 依赖模板下载；② 素材与代码分离（需要文件清单独 pck，或改成运行时 `ProjectSettings.load_resource_pack()` 挂载 `mods/assets.pck`）；③ 包内含官方素材 → 只可自用，发布包最终应做成"玩家自备 main.pak"的形态（与 GDExtension 直读 pak 的路线相关）。

## D-19 R3 剩余四屏用"TV 美术 + 自建版式"（R3.6.3）

- **决定**：图鉴 / 商店 / 选项 / 成就四屏沿用 D-17 做法——美术从 TV(X360) 包取，
  版式与数据自建；成就徽章用 §4.6.2 的 compiled reanim 解析 + `tools/tv-reanim-bake.py` 烘成 PNG。
- **理由**：TV 包 `menu/` 只有 6 个菜单脚本（主菜单/帮助/对战），这四屏是主机引擎代码里画的，
  没有可解析的布局数据；但美术齐全（背景/卡片/按钮/价格牌/纸张），自建布局能直接复用原版观感。
- **代价**：数值与文案是"按原版常识填 + 中文自拟"，不是引擎原值；图鉴"已收录"是简化语义。
- **仍未定**：金币产出（没做经济系统）、音乐/音效接 `AudioServer`、成就的游戏内触发条件。

## D-20 显示管线：自适应超采样（R3.8）

- **决定**：`Router` 自建 `SubViewport` 链路；窗口=1280×720 时 1×（原生），其它尺寸 2× 超采样，
  并支持 `PvZ_RENDER_SCALE` / `--render-scale=N` 强制；`project.godot` 的 `stretch/mode` 改为 `disabled`。
- **理由**：在 1:1 窗口上强开 2× 只会多一次重采样、更糊（`build/f24/cmp_ss.png` 可证）；
  真正需要超采样的场景是"窗口被拉伸/放大"，那时 2× 渲染再降采样能明显减少锯齿。
- **代价**：窗口≠720p 时 GPU 负载约 ×4；4K 窗口 + 2× 对低端机偏重（后续可加画质档位）。
- **仍未定**：是否把渲染倍率做成选项屏可选项（现在只读展示 + 启动参数）。

## D-21 战前选卡屏：移植版自加，选卡结果注入战斗（R3.6.4）

- **决定**：补上原版“CHOOSE YOUR PLANTS”选卡屏；美术全部取 Pad HD 的 `IMAGE_SEEDCHOOSER_*` + 已切好的
  `IMAGE_SEEDPACKETS` 卡面，版式照 HD 参考图自建；路由改成 冒险选关 → 选卡 → 战斗，选卡结果经
  `LevelChoice.pending_seeds` 传给战斗的 `_seed_order`。
- **理由**：原版这步是玩家策略的一部分（选 9 张带进关卡），而移植版之前是固定 6 张，玩法上缺一环；
  HD 素材里选卡屏是少数“成套”的界面资源（面板三段 + 按钮 + 卡图都在），照参考图摆即可，不必反解布局数据。
- **代价**：只能开放已经实现的 6 种植物（其余卡可见不可选）；提示文案、页码按钮、顶部种子槽是自绘，
  与原版像素级不一致；模仿者附加槽、拖拽排序未做。
- **仍未定**：其余 43 种植物何时补实现（这是“扩玩法”的主线）；是否记忆上次选卡。

## D-22 战斗界面用 HD 一体图 + 棋盘坐标以引擎常量为准（R3.6.5）

- **决定**：战斗 HUD 用 Pad HD 的 IMAGE_SUNBANK(1026x298) / IMAGE_SHOVELBANK 原图按比例放置；棋盘格不再目测，直接用 PvZ-Portable GameConstants.h（LAWN_XMIN=40、LAWN_YMIN=80、BOARD_OFFSET=220、格 80x100）配合背景铺满缩放换算。
- **理由**：HD 一体图自带木框与太阳徽章，拉伸 PC 版 SeedBank.png 必然变形；目测坐标在换背景/换分辨率时必然漂，引擎常量是唯一可复算来源（背景 1400x600 以 KEEP_ASPECT_COVERED 铺 1280x720 -> x1.2、偏移 -200）。
- **落地**：	ools/hd-hud-assets.py；game2/scripts/battle/battle.gd（BANK_RECT/CARD_AREA/CARD_ASPECT/SHOVEL_RECT/MOWER_SCALE）、game2/scripts/battle/battle_config.gd（MOWER_X=96）、game2/tests/battle_features_smoke.gd（铲子坐标取 SHOVEL_RECT.get_center()）。
- **仍未定**：阳光银行不随卡片数伸缩；格线是否彻底去掉；僵尸/植物影子是否统一补一层。

## D-23 棋盘跟随 HD 背景几何 + 窗口用等比裁切（R3.6.6）

- **决定**：战斗背景改用 Pad HD `IMAGE_BACKGROUND1`(2800x1536)，棋盘 `BoardGrid` 的 `ORIGIN/CELL` 直接由 `tools/hd-battle-bg.py` 量出的草坪矩形换算（`ORIGIN=(200,178)`、`CELL=(91,101)`），不再沿用旧 pak 图的比例；显示管线从"拉伸铺满"改为 cover（等比铺满 + 居中裁切）。
- **理由**：HD 背景画幅是旧图的两倍，若继续用旧棋盘会与草地错位；拉伸铺满在非 16:9 窗口会把画面压扁，cover 保证比例正确且拖动窗口是连续缩放。
- **代价**：格子从 96x120 变成 91x101，植物/僵尸缩放要跟着从 1.6 调到 1.52（目测调平）；HD 背景没有烤好的割草条纹。
- **落地**：`tools/hd-battle-bg.py`、`tools/hd-battle-bg.py` 产出的 `battle_bg.json`、`game2/scripts/battle/board_grid.gd`、`game2/scripts/battle/battle.gd`（`_build_background` / `_find_clip_player`）、`game2/scripts/router.gd`。
- **仍未定**：割草条纹要不要自己画；其他关卡背景（`IMAGE_BACKGROUND2..6`）；窗口尺寸变化时 HUD 是否需要额外适配。

## D-24 通用仿射棋盘 + 水面睡莲 / 屋顶花盆种植规则（R3.6.7，2026-11-20）
- **决定**：`BoardGrid` 不再是"原点 + 列向量 + 行向量"的轴对齐写法，而是通用仿射（`_u/_v/_origin` + `configure(background)`），屋顶用 `u=(113.3,-12.2) v=(10,95) origin=(250,225)`；种植前置校验独立成 `_planting_block_reason()`——泳池水面必须先种睡莲、屋顶必须先放花盆，睡莲/花盆存 `_bases` 承载位（不占 `_plants`，可被铲子单独铲掉）。
- **理由**：HD 五关背景里只有屋顶是斜的（每列约 -12px），若继续轴对齐按 `rect_of()` 取包围盒会让格子与砖面错位一整行；睡莲/花盆在原版就是"承载体"语义（植物种在其上、承载物不单独占位），拆成 `_bases` 最贴近原版也能让铲子行为自然。
- **代价**：屋顶几何是目测拟合，个别格子仍偏几像素；`_bases` 与 `_plants` 是两套字典，凡是统计/铲除/渲染的地方都要记得两边都看（`_hint_text()` 的"已种"已改 `_plants.size() + _bases.size()`）。
- **落地**：`game2/scripts/battle/board_grid.gd`、`game2/scripts/battle/battle.gd`（`_plant_at` / `_planting_block_reason` / `_attach_base_actor` / `_kill_base` / `_draw_bases`）、`game2/data/levels/{1-1,2-1,3-1,4-1,5-1}.json`（`"background"` 字段）。
- **未定**：屋顶格子中心的精修（要不要用砖面对应点做最小二乘）、是否给承载位单独画高亮。

## D-25 植物行为按 archetype 数据驱动 + R2Ga 多轨道动画离线合并（R3.6.7，2026-11-20）
- **决定**：49 种植物的数值与行为参数全部进 `BattleConfig.PLANT_DEFS`（`kind` = shooter/producer/wall/instant/mine/lobber/aoe/spike/base/support/chomper/squash/torch），`battle.gd` 只按 kind 分派，不写 49 个 `match plant_id` 分支；R2Ga 多轨道动画问题**不在运行时解决**，而是用离线工具 `build/f30/merge_idle_anims.py` 把各轨道组的贴图/可见性 track 合并进基底 `idle`/`full_idle`。
- **理由**：①数据驱动让"再加一种植物"只需往 `PLANT_DEFS` 加一条，行为由已有 kind 覆盖；②已在运行时试过 4 种多 AnimationPlayer 组合策略（含 companion-first / idle-last），最终 textured/shown 反而更差，且每个 `.tres` 都会把其它精灵 texture 覆盖为 null，运行时无解；离线合并只在导入阶段跑一次，游戏代码零改动、帧开销为零。
- **代价**：`merge_idle_anims.py` 依赖 R2Ga 的 tres 结构（`tracks/N/keys` 多行字典、`ext_resource` id 空间），R2Ga 升级要重验；合并后 `idle` 片段变长（`length` 取最大值），攻击片段里的姿态变化不会出现在待机循环里（符合预期）。
- **落地**：`game2/scripts/battle/battle_config.gd`、`game2/scripts/battle/battle.gd`（`PLANT_CARD`/`PLANT_SPRITE`/`PLANT_ANIM`/`PLANT_CLIP` + `_tick_plants` 分派）、`build/f30/merge_idle_anims.py`、`build/f30/anim-backup-before-merge/`。
- **未定**：加载/进食/死亡等状态动画要不要也做同样的片段合并（目前僵尸多轨道仍靠 R2Ga 原始分组，Zombie 未参与合并）。

## D-26 角色缩放统一 91/80、植物按 reanim 原点对齐格子左上角

**背景**：R3.6.7 之后用户反馈「卡片间距偏大、种在草坪上的植物偏大、西瓜投手位置不对」。

**决定**：
1. 所有 reanim 角色统一按 **1.14（= HD 格宽 91 / 原版格宽 80）** 缩放，不再用 1.52；割草机额外 `MOWER_SCALE = 0.99` 保持有效缩放不变。理由：原版 reanim 坐标就是 80×100 的格内局部坐标，按格宽比缩放才是 1:1。
2. 植物/承载位的放置改用**原点对齐格子左上角**（`_cell_top_left()`），不再用可见包围盒做偏移；僵尸与割草机仍用可见包围盒底边中点对齐地面点。
3. 种子卡间距 `CARD_GAP` 由 4 收到 2。

**理由**：包围盒对齐对非对称美术不成立——西瓜投手 `Melonpult/idle` 的可见包围盒是 x -34..77.4（中心 21.7），按包围盒中心对格心会把主体整体右偏约 31px，画面里看起来"长在隔壁半个格子上"。PvZ 本体是把植物 reanim 当 attachment、原点画在格线交点（`Board.cpp:8846/8879`），只有按原点对齐，"身体在本格、篮子探向左邻格"才是原版构图。

**代价**：僵尸走路时的脚底仍依赖包围盒，重行动画若可见包围盒变化可能轻微抖动（当前 `walk` 已循环，暂未观察到）。

## D-27 动画修正：角度关键帧解缠 / blink 覆盖层隐藏 / 攻击片段离线合成

**背景**：R3.6.7 之后用户反馈「植物的眼睛动画有问题，眼睛有两对，而且没有攻击动画，僵尸走路时的各个组件都会自转好几圈」。

**决定**：
1. 角度 track 在导出的 `.tres` 里统一做**连续解缠**（相邻关键帧差 > π 时连续补 ±2π），不在运行时修正。理由：R2Ga 写盘时把弧度归一化到 [0, 2π)，"6.28 → 0"在原版语义里是"继续同向转"，解缠之后 Godot 的线性插值才是原版动作；否则每跨一次 2π 边界就多转一整圈。
2. `blink` 这类**覆盖层**精灵在离线阶段就 `visible = false`，不做运行时眨眼。理由：真正的头贴图已经画了睁眼，blink 层只用于眨眼那一瞬间；在没有眨眼时间表的情况下保留它必然出现"两对眼睛"。
3. 攻击动作**不新增播放器**，而是离线合成一个 `attack` Animation 注册进**同一个** AnimationPlayer 的 library，运行时 `play("attack")`，计时结束再 `play(meta["base_anim"])`。理由：R2Ga 每个片段一个 player（见 D-25），并行播放会互相把 texture 覆盖成 null；单 player 附加片段最稳。

**代价**：攻击动作是"动作片段的整帧快照"，没有骨骼混合，播完回站立片段会有一次跳帧；`blink` 精灵永久隐藏（暂无眨眼）。


## D-28 种植格几何以 HD 战斗背景实测为准（不再用 pak 重建图估算）

**决定**：`game2/scripts/battle/board_grid.gd` 的 `ORIGIN`/`CELL` 直接按 HD 战斗背景
（`res://mods/assets/ui/hd/battle/bg_*.png`，2800×1536，绘制缩放 `BG_SCALE=0.5501`、
偏移 `BG_OFFSET=(-77.25,-85.498)`）里草坪的实际像素范围标定：
`ORIGIN = Vector2(183.0, 134.5)`、`CELL = Vector2(92.4, 110.7)`。

**理由**：
- 旧值 `ORIGIN=(200,178)`、`CELL=(91,101)` 来自早期 pak 重建的草坪图，与 HD 背景不是同源，
  整体偏低约 43px、行高偏小 10px，植物看起来"相对画面偏下"（用户 m09564 反馈）。
- HD 背景才是玩家真正看到的画面；格子必须跟着画面走，而不是反过来。
- 实测方法：把 bg 按 `BG_SCALE/BG_OFFSET` 合成到 1280×720 画布，
  量草坪上/下边与左右边（上边 y≈134.5、下边 y≈688、左右 x≈183..1015），
  据此反解 5 行 9 列；叠图核对见 `docs/evidence/game2-r3grid-align-1280x720.png`。

**代价 / 已知偏差**：
- HD 草坪有轻微透视（上边宽 825px、下边宽 854px），棋盘仍按平行四边形处理，
  上下边和左右列各留 ≤13px 误差；若将来要像素级对齐需引入单应变换。
- 屋顶关几何不同源，继续使用独立仿射 `LEVEL_TRANSFORMS["roof"]`。
- 改 `ORIGIN/CELL` 会影响所有依赖 `BoardGrid` 的锚点（植物/僵尸/割草机/格线/条纹），
  已整体回归（smoke 10/10、verify 0 错）。

## D-29 美术素材按"类别/场景"分目录（art/ + audio/）

- **决定**：`game2/mods/assets/` 只保留两个顶层目录 —— `art/`（美术）与 `audio/`（音频）；
  `art/` 下按类别分 `plants/ zombies/ characters/ scenes/ effects/ props/ scenery/ backgrounds/
  portraits/ misc/ shared/ ui/`，植物/僵尸/角色/场景各自再按名字一个目录，动画场景（tscn/tres）
  与它自己的 reanim 零件 PNG 放在同一个目录里；`ui/` 再分 `cards chooser hud levels menu screens splash x360`。
- **理由**：迁移前 `anim/`（380 个 tscn/tres）与 `reanim/`（3658 张零件散图）是两层扁平目录，
  想改某株植物的美术要在两个目录里按文件名猜；分类后"一株植物 = 一个目录"，找图、换图、
  删除某角色都只动一个文件夹，也方便按类别做批量处理（打包、压缩、替换）。
- **代价**：一次性大搬迁（5060 个文件、7315 处引用），需要同步改 `.tscn/.tres` 的 `ExtResource`、
  `*.gd` 常量、`tools/*.py` 输出目录与文档路径；`tools/r2ga-convert.py` 增加"按场景归类 + 用零件索引
  重写贴图路径"的逻辑。目录规范写在 `docs/21-asset-layout.md`，静态检查脚本
  `build/f33/check_asset_refs.py`，逐屏截图脚本 `build/f33/shot_screens.py`。

## D-30 改版方向切换：PvZ-Portable C++ 代码分支（不改 pak、不改界面）

- **决定**（用户 m10028）：改版基座改为 `third_party/PvZ-Portable`（C++20 + SDL3，读取玩家自备的 `main.pak` + `properties/`），只改代码重新编译；**不修改 `main.pak`、不修改界面**（美术与布局数值都不动，只改玩法逻辑与数值）。`game2/`（Godot 重写）冻结保留、不再投入。
- **理由**：
  - PvZ-Portable 是成熟、可编译、能运行的完整实现（10.9 万行、原版资源直读），改玩法只需改一处数值再重编，反馈周期分钟级；重写路线要自建美术/动画/UI 全链路，成本高且永远追不上原版完成度。
  - 基座**没有 mod/插件机制**（grep `ModLoader|mods/|plugin` 无命中），"只改代码"落地为维护本仓库内的源码分支 + 补丁，CI 侧用增量编译。
  - 用户明确不做美术/界面改动，因此没有"改 pak 内资源"的需求，避免版权与分发风险。
- **落地**：
  - 构建：`tools/pvz-mod-build.ps1`（内部 `call vcvars64.bat` + `cmake --build build\windows\cmake`），依赖已在 `tools/vcpkg/installed/x64-windows-static`；运行目录 `build\windows\dist`（`main.pak` + 从 pak 导出的 `properties/`）。
  - 数值入口：新增 `src/ModConfig.h`（改版数值集中、原版值写在注释）、`src/ModConfig.cpp`（启动时把生效值打印到 stderr，用于验证 exe 含改动），`src/Lawn/Board.cpp` 起始阳光分支与 `src/main.cpp` 接线。
  - 首版改动：冒险 1-1 初始阳光 150→500、其余关 50→200。
- **代价 / 注意**：
  - 每次改动都要重新编译（冷编译约数分钟，增量约 30 秒）；必须进 `vcvars64.bat` 环境，否则 `cl.exe` 报 `C1083 cstdint`。
  - 不能加新美术：新植物/新僵尸只能复用 pak 内已有 reanim 与贴图，用代码组合出不同数值/行为。
  - 基座是 LGPL-3.0-or-later，分发改版需公开对应源码、保留许可与致谢；素材仍不入库。

## D-31 植物改动走「ModConfig 常量 + Fire/Update 钩子」模式

- **决定**：植物玩法改动统一用「src/ModConfig.h 加一个常量 + 在原版逻辑的对应函数里加一段带原版注释的 if」实现，例如豌豆射手攻击掉落阳光 → PEASHOOTER_SUN_PER_ATTACK + Plant::Fire() 里 mBoard->AddCoin(...COIN_SUN, COIN_MOTION_FROM_PLANT)。不新增美术、不改 UI、不改 pak。
- **理由**：ModConfig.h 是唯一数值入口，改一个常量就能回滚/调值；钩子放在原版已有函数里，能复用原版的判定（射程、目标、开火时机、动画），行为与其它植物天然一致；掉落用「阳光币」而不是直接加钱，和向日葵一致、可被玩家捡，视觉上也能直接看出改动生效。
- **边界**：掉落只对 SEED_PEASHOOTER 生效，且排除 GAMEMODE_INTRO（片头装饰性豌豆射手不掉落）；阳光币面值固定 25，所以配置值要求是 25 的整数倍（PEASHOOTER_SUN_PER_ATTACK / 25 个）。
- **代价**：每次调值都要重新编译（增量约 30 秒，必须先 cvars64.bat）；连续开火时 stderr 会打 [PVZ-MOD] peashooter attacked: ... 日志（便于自动化断言，也可在正式发布版关掉）。

## D-32 向日葵做成「右键主动技能 + 被啃食掉阳光」，数值全走 ModConfig

- **决定**：向日葵新增两条改版行为——①右键点击消耗 200 阳光发射一枚阳光弹（100 伤害）；②被僵尸啃食时按「我是僵尸」模式的规则掉阳光（每 40 血一阶段掉 25）。两条都只在 `src/ModConfig.h` 暴露常量，设置为 0 即恢复原版。
- **理由**：向日葵原版只产阳光、不参战，右键是唯一不增加新 UI 的"主动技能"入口（原版 `Plant::MouseDown` 的右键分支本来就是空实现，改动面最小）；被啃食掉阳光直接复用原版 I,Zombie 的掉落形状，等于把已存在的机制搬到普通模式，不需要新美术。数值集中在 ModConfig，方便按反馈调参（每次改值重编约 30 秒）。
- **代价**：阳光弹复用 `REANIM_SUN` 作为外观、"阳光币"样式的弹丸与原版任何弹丸都不同，视觉上需要玩家接受；右键技能对触屏/手柄不友好，后续若要上移动端需要另给入口；被啃食掉阳光会让向日葵变成"送阳光"的植物，数值过高会明显影响平衡（当前 25/阶段，向日葵 300 血即最多 8 枚 = 200 阳光）。
## D-33 防具（头盔）改造成"可掉落的独立物体"，复用 GridItem 体系

- **决定**：路障血量做成 ModConfig 常量（默认 3000）；挨打 `CONE_HELM_DROP_HITS`（默认 20）次后把头盔从僵尸身上摘下，作为一个新的 `GridItemType::GRIDITEM_DROPPED_CONE` 掉在脚下；地面物体有独立血量、能被直线弹丸打掉、能被经过的僵尸捡起重新戴上。
- **理由**：GridItem 是原版就有的"地面物体"体系（墓碑、梯子、阳光等），自带绘制、碰撞查询和存档条目，不需要给僵尸或 Board 新增需要同步的存档字段；植物打地面物体也只需要在弹丸碰撞里加一次查询，不用改植物逻辑。
- **代价**：新增的 `mModHelmHits` / `mModPickupCooldown` / `mModPickupDelay` 故意不写进存档（旧档兼容，但中途存读档会丢失"已经挨了几下"和短暂拾取冷却）；掉落物是"格子中心"的静态物件，不是物理散落；捡起后的头盔血量按剩余比例折算。
## D-34 防具系统泛化：路障 / 铁桶共用"掉落物"实现，铁桶额外支持被击退

决定：

1. 原来只给路障写的 `GRIDITEM_DROPPED_CONE` 与 `ModDropConeHelm/ModDamageDroppedCone` 一套函数泛化成"防具"通用实现（`GRIDITEM_DROPPED_BUCKET` + `ModDropHelm/ModDamageDroppedArmor`），避免第二件防具再抄一遍。
2. 掉落物血量用"头盔剩余血量 / 最大血量 × 地面最大血量"等比折算，捡起时反向折算，保证血量守恒（用户在 R4.3 提过"捡起后血量恢复"的问题）。
3. 铁桶额外支持"被植物打中时向远离植物方向滑一段距离"：撞退距离存 `GridItem::mModKnockbackX`（不参与存档同步），`GridItem::Update()` 每帧最多滑 3 像素直到用完，并同步 `mGridX`。

理由：防具的掉落/受击/拾取三条链路与"哪件防具"无关，只有血量、贴图、是否可撞退这三个参数不同，用两个枚举值 + ModConfig 常量区分足够；新字段不同步存档是为了不破坏旧存档（`SaveGame.cpp` 逐字段显式同步、无版本号）。

代价：`GridItem` 多了一个只有铁桶会用的字段；撞退是"匀速滑行"而不是物理模拟，视觉上比较简化。

## D-35 阳光自动收集复用「模拟玩家点击」，植物掉阳光统一走 Board::ModDropSunCoins

- 决定：
  1. 自动收集不新写拾取逻辑，而是在 `Board::Update()` 的 coin 循环里对满足 `mCoinAge >= AUTO_COLLECT_SUN_DELAY` 的阳光调用 `Coin::MouseDown(mPosX, mPosY, 0)`，等价于玩家点了一下；
  2. 所有植物"掉阳光"统一走新增的 `Board::ModDropSunCoins(x, y, amount)`，内部按 25 阳光一枚生成 `COIN_SUN` + `COIN_MOTION_FROM_PLANT`。
- 理由：拾取涉及音效、飞行动画、阳光计数、教学提示、成就统计等多条原版逻辑，复用 `MouseDown` 能一次性继承；掉阳光统一入口则让数值全在 `ModConfig.h` 里调，不用再逐处改生成参数。
- 代价：自动收集与手动点击走同一条路径，无法区分"自动"与"手动"（统计上都是玩家拾取）；掉币数量固定按 25 的倍数取整，给 30 阳光会变成 1 枚（25 阳光）。

## D-36 第三批植物改动：叠种/成长/形态切换都走"植物自身状态 + ModConfig 常量"

- 决定：阳光菇叠种、小喷菇成长、双发射手叠种这类"同一张卡在不同放置方式下有不同行为"的改动，统一用 `Plant` 上的运行时布尔/计时字段（`mModOverlapPlanted`、`mModGrowTimer`、`mModGrown`、`mModPeaStacked`）+ `ModConfig` 常量表达，判定时机放在 `Board::AddPlant()`（放置瞬间）与 `Plant::UpdateAbilities()`（逐帧成长）。
- 理由：不改动种子卡/种植 UI，也不新增存档字段（`SaveGame.cpp` 是无版本号的逐字段同步，新字段一律不写入以免破坏旧存档）；所有数值集中可调。
- 代价：缺少视觉反馈（阳光菇/小喷菇不换贴图、双发射手无三线美术），且这些新增字段在存档-载入后会归零（本局内有效）。

## D-37 投手打防具走"弹丸落点找僵尸"，而不是"僵尸命中回调"

- 决定：西瓜/冰瓜的"打掉头盔"逻辑放在 `Projectile::DoImpact()` 开头，按弹丸落点 `mPosX` 找同行 70px 内的僵尸，而不是放在"命中僵尸"分支里。
- 理由：投掷类弹丸（`MOTION_LOBBED`）落地时 `DoImpact` 的 `theZombie` 参数常常为空（先落地再溅射），放在僵尸分支里逻辑不会触发（自测时"melon knocked"日志缺失就是这么发现的）；用落点找目标也能顺带覆盖溅射命中。
- 代价：一次爆炸最多打掉一只僵尸的头盔（`break`），且判定用固定 70px，与原版的溅射范围不完全一致。

## D-38 大嘴花/土豆雷/卷心菜投手：先"复用原版结算点"，再补 ModConfig 覆盖

三条改动都落在原版已有的结算点上，而不是新造一套流程：

- 大嘴花：复用 `STATE_CHOMPER_BITING` 的结算分支与 `DropHelm`，只加"吃掉戴甲僵尸后死亡"的分支；
- 土豆雷：在 `DoSpecial()` 的爆炸结算之后扫一遍地面防具，与樱桃炸弹/火爆辣椒的写法保持一致；
- 卷心菜投手：投掷伤害通过 `Projectile::mModDamageOverride` 覆盖，避免为"大卷心菜"新增 `ProjectileType` 与美术。

代价：大卷心菜没有独立美术（复用普通卷心菜），大嘴花吃戴甲僵尸没有额外特效。

## D-39 三线射手追踪：复用引擎已有的 MOTION_HOMING，而不是新写弹道

引擎里本来就有一套 homing 弹道（仙人球用），`Projectile::UpdateNormalMotion()` 每帧把速度朝目标偏转、
并用 `PixelToGridYKeepOnBoard` 自动换行，天然支持"上下左右拐弯"。所以三线射手只做两件事：

1. `Fire()` 里把三颗豌豆的 `mMotionType` 从 `MOTION_THREEPEATER`（三条斜线）换成 `MOTION_HOMING`，
   并给每颗分配 `mTargetZombieID`；
2. 在 homing 分支里补"目标死亡后重新索敌"（`mModRehome` 标记，只对本改版的三线豌豆生效，不影响仙人球）。

代价：追踪豌豆没有原版斜线的抛物线观感；好处是不用新增 `ProjectileMotion` 枚举、不用改存档、美术零改动。

## D-40 小喷菇"长大"用重绘缩放，而不是新画一套大形态美术

背景：原版美术里只有阳光菇有大形态（`anim_bigidle`），`PuffShroom.reanim` 只有 `anim_sleep/shooting/idle/face/blink` 和小喷菇各部件轨道，没有大形态轨道。

选择：在 `Plant::UpdateReanim()` 的 scale 计算链里乘 `PUFFSHROOM_GROWN_SCALE`，让同一套美术按 1.35 倍绘制。

代价：贴图细节与阴影不随之放大（阴影走 `DrawShadow` 的固定尺寸），看起来是"放大版的同一只蘑菇"，而不是新美术。若要更好效果，需要另画大形态贴图或在阴影处也按比例放大。

## D-41 胆小菇的恐惧行为以原版状态机为唯一判定源

- 背景：改版前"恐惧掉阳光"走的是 `FindTargetZombie` + 150 px 距离判断，和原版"缩起来"的判定（±1 行、120 px 圆）不一致，会出现视觉与掉阳光不同步。
- 决定：把掉阳光改成读 `Plant::UpdateScaredyShroom()` 里的状态（`STATE_SCAREDYSHROOM_LOWERING` / `STATE_SCAREDYSHROOM_SCARED` 视为缩着），并删掉 `UpdateAbilities()` 里的旧距离判定；远距攻速也只在 `STATE_READY` 生效。
- 理由：一个状态机只做一次判定，视觉、停火、掉阳光都挂在同一个布尔值上，后续再改恐惧范围只需要动原版那一处；也避免"缩着仍攒发射计数"导致站起瞬间连发。

## D-42 窝瓜回卡做成"砸罐子式立即恢复"，而不是"回卡后冷却"

- 背景：`docs/design/30-gameplay-design.md` 的 Q-36 原先写的是"回原卡槽并进入冷却"；用户随后明确要求"类似于砸罐子模式的那种效果"。
- 决定：砸完瞬间把卡牌恢复成可用状态（`mActive = true; mRefreshing = false; mRefreshTime = 0`），不进入冷却；同时保留 `SQUASH_CARD_INSTANT = 0` 的旧分支（`SQUASH_CARD_COOLDOWN = 600` 帧冷却）作为可选方案。
- 理由：窝瓜是"一次性防守"植物，砸完立刻回卡等于把"用掉一张牌"变成"占一格+一段部署时间"，和砸罐子里种子包随时能再拿一张的节奏一致；冷却会让这个植物的定位退化成普通一次性植物。


## D-43 睡莲同归于尽做成"接触即互毁"，不做"踩上去持续掉血"

- 背景：`docs/design/30-gameplay-design.md` P31 要求"接触僵尸立刻同归于尽"，没有给出可调参数。
- 决定：`Plant::UpdateLilypad()` 里做窄带判定（同一行 + 水平中心距 ≤ 42 px），命中就把僵尸打落水并让睡莲 `Die()`；不引入新的计时器或血条。
- 理由：睡莲原本没有任何战斗属性，做成"一触即毁"最接近"同归于尽"的字面意思，也避免玩家用它当便宜的无限小地刺；判定放在原版状态机更新里，不额外占用 `UpdateAbilities()` 的分支。

## D-44 窝瓜"变回卡牌"改成空闲超时原地掉一张免费卡

- 背景：`docs/design/30-gameplay-design.md` P12 只写了"变回卡牌"，先做的是"砸完回卡"（D-42）；用户随后明确：**"窝瓜是放置一段时间没有攻击僵尸后消失，原地掉落一个不消耗阳光就可以种植的窝瓜卡片"**。
- 决定：砸中僵尸仍按原版直接消失；只有"一直没砸到"（`SQUASH_IDLE_FRAMES`）才消失并掉一张 `COIN_USABLE_SEED_PACKET`（复用砸罐子/老虎机的地上种子卡机制），卡存在 `SQUASH_IDLE_CARD_LIFETIME` 帧。旧的"砸完回卡"逻辑用 `SQUASH_RETURN_CARD = 0` 关掉但保留。
- 理由：既保留"窝瓜是一次性防御植物"的定位，又避免玩家摆一株窝瓜空等整局；掉卡用原版 coins 机制，不需要新写一套拖拽/放置代码，砸罐子关的手感也天然一致。

## D-45 缠绕水草做成"周期性拖拽 + 缠绕水面防具"，而不是一次性消耗

- 背景：`docs/design/30-gameplay-design.md` P32 要求"每隔一段时间把前后一格僵尸缠入水下、对水上防具加缠绕效果、僵尸被缠绕的水上防具阻拦"。
- 决定：`Plant::UpdateTanglekelp()` 整段替换成周期逻辑（`TANGLEKELP_INTERVAL`），水草抓到僵尸后**不自毁**；防具用 `GridItem::mModTangleCounter` 计时，缠绕期间不可拾取且阻挡僵尸移动（`Zombie::UpdateZombieWalking()` 里 `aSpeed = 0`）。
- 理由：水草在原版是"一次性秒杀"，做成周期后才是"水域的持续控制"；挡僵尸必须先禁拾取，否则僵尸会直接把缠绕的防具捡起来戴上，阻挡形同虚设（第一个版本就是这么失败的）。
## D-46 墓碑吞噬者的"回血地砖"用 GridItem 新类型实现，而不是新开一套地砖系统

- 背景：`docs/design/30-gameplay-design.md` P42 / SYS-B 要求"墓碑吞噬者吞墓碑后留下带回血量的回血地砖"，原设计里 SYS-B 是一整套地砖系统。
- 决定：只新增 `GridItemType::GRIDITEM_HEAL_TILE` 一个枚举值，复用 `GridItem` 现有字段（`mGridItemCounter` 存寿命、`mGridX/mGridY` 存格子），`Board::AddHealTile()` 照 `AddAGraveStone()` 的写法实现；渲染用 `Graphics::FillRect` 画半透明绿块 + 十字。
- 理由：目前只有"回血地砖"这一种地砖需求，先按最小可用实现落地；`GridItem` 已经有完整的更新/绘制/存档流程，新增枚举值的代价远小于新写一套系统。等真的出现第二种地砖（如减速砖、传送砖）再抽公共系统。
- 代价：美术是临时画的方块，不是正式资源；`GridItem::DrawGridItem()` 的 `default` 分支带 `PVZP_ASSERT(false)`，以后新增地砖类型必须记得加 case。

## D-47 魅惑菇走"提高啃咬伤害倍率"，而不是"打乱僵尸行为/额外控制"

- 背景：`docs/design/30-gameplay-design.md` P20 要求"大幅提高被魅惑僵尸攻击力"，原版魅惑僵尸每口只 4 点，磨得太慢。
- 决定：只在 `Zombie::EatZombie()` 里对 `mMindControlled` 的僵尸把每口伤害乘以 `CHARMED_ZOMBIE_DAMAGE_MULT`（默认 5），不改 AI、不改移动速度、不加新状态。
- 理由：魅惑菇的价值本来就是"把一只僵尸变成我方输出"，原版之所以磨得慢是数值问题，不是机制问题；改一个倍率就能达到"大幅提高"的效果，风险最小（万一手感过强，只改这个常量即可）。
- 代价：倍率对所有僵尸一视同仁，没有按僵尸类型区分。

## D-48 咖啡豆的"加快蘑菇生长"做成"直接推进成长计时"，而不是全局加速成长

- 背景：`docs/design/30-gameplay-design.md` P33 要求咖啡豆"唤醒蘑菇 + 加快蘑菇生长"。
- 决定：在 `Plant::DoSpecial()` 的咖啡豆分支里，对同格的阳光菇 / 小喷菇直接 `mModGrowTimer += COFFEEBEAN_GROW_JUMP`（900 帧 = 原成长阈值），即"一颗咖啡豆让蘑菇立刻长大"。
- 理由：我们的成长系统只存在于阳光菇 / 小喷菇两种植物上，且都是"累计计帧到阈值就长大"的简单模型；直接加满计时最直观、也最好测（日志能直接打印 100 -> 1000）。做成"成长速度 ×2"反而要引入额外状态字段。
- 代价：效果是"立刻长大"而不是"长得快"，如果以后想要渐进加速，需要改成倍率字段。

## D-49 金盏花 / 磁力菇的金币结算放在"消化完成 / 种下瞬间"，不新增独立经济系统

- 决定：金盏花种下瞬间结算一次金币（按防具血量 + 种类加权），磁力菇在 `STATE_MAGNETSHROOM_CHARGING` 结束那一帧按吸到的防具种类给金币；两者都直接 `Board::AddCoin`。
- 理由：改版的金币只是"阳光等价物"，没有独立经济；复用 `AddCoin` 能自动拿到掉落动画、自动收集、存档兼容。
- 代价：金币数量是写死的常量，后续调平衡只能改 `ModConfig.h`；金盏花不清僵尸头上戴着的防具（那需要动僵尸装备状态与 reanim）。
- 弃案：给磁力菇保留"每 N 帧直接摘头盔"的旁路 —— 实测绕过原版吸力动画，观感像凭空消失，已删除。

## D-50 三种特殊卡牌复用"地上可捡种子卡"（砸罐子机制），而不是新做一套卡牌系统

金盏花产出的支援卡 / 炮弹卡 / 灰烬组合包，本质都是"免费、可捡起、点格子生效"的卡。引擎里已有 `CoinType::COIN_USABLE_SEED_PACKET` 这一套（砸罐子、老虎机都在用）：捡起→光标持有→点击种植，且不消耗阳光。

做法：给 `Coin` 和 `CursorObject` 各加一个 `mModCardKind`，`Board::MouseDownWithPlant()` 在 `CanPlantAt` 之前拦下特殊卡，按 kind 分派到齐射 / 炮弹 / 组合包三个函数。

这样做的理由：①免费种植、卡牌寿命、拾取提示、光标预览全部复用现成逻辑；②不用动 `SeedBank`（冒险模式的卡槽类型在选卡结束才写入，运行时塞卡很难）；③以后再加新卡种，只需要新增一个 kind 分支。

代价：①卡牌的外观要在 `Coin::Draw()` 里按 kind 手画（kind1/2 是自定义图标，kind3 借樱桃炸弹卡面）；②`Board::MouseDownWithPlant()` 的拦截必须放在种植合法性检查之前，否则占位种子（卷心菜投手）的种植条件会先把点击挡掉——这是本轮踩过的坑。

## D-51 荷叶击杀改用缠绕水草的动画，而不是新做一套

需求是「机制不变、表现换成缠绕水草」。缠绕水草的击杀动画在引擎里本来就有完整序列（`DragUnder` → `REANIM_SPLASH` 水花 reanim → `PARTICLE_PLANTING_POOL` → `FOLEY_ZOMBIE_ENTERING_WATER` → `DieWithLoot`），只是分散在原版 `UpdateTanglekelp()` 的状态机里。

做法：在 `Plant::UpdateLilypad()` 命中的那一帧把这条序列一次性全部触发（不引入倒计时状态机），并用 `ModConfig::LILYPAD_KELP_ANIM` 留回退开关。

理由：①机制要求「接触即同归于尽」，加倒计时会让判定延后、与该机制冲突；②动画资源全部复用，不需要新美术；③开关保证以后想退回普通水花只需改一个常量。

代价：水花动画的落点固定在睡莲位置（不再跟随僵尸尸体漂移），因为僵尸已经被 `DragUnder` 收走。

## D-52 隐藏突袭格子复用原版墓碑升起的僵尸状态机

- 决定：新机制只负责"选格 + 倒计时 + 触发"，冒出动画直接调原版 `Zombie::RiseFromGrave(col, row)`
  （`PHASE_RISING_FROM_GRAVE` / `mAltitude -200 -> 0` / 原版音效粒子），生成后不再改僵尸状态。
- 理由：墓碑升起是引擎已有的完整表现，自己再写一套"地下钻出"既重复又容易与僵尸 AI 打架；
  咬植物也只调原版 `Die()` + 既有啃食音效/粒子，保持与其它植物的死亡一致。
- 代价：视觉上借用的是"土堆"而不是真正的墓碑贴图；要让僵尸从土里钻进钻出，
  必须走 `RiseFromGrave` 的固定时长（150 帧）而不是自定义曲线。

## D-53 大嘴花吃防具撑死后，用"未出土的土豆雷"当防具堆实体

- 背景：需求要求防具堆"挡僵尸（含矿工僵尸）、可被僵尸啃掉、可被铲子铲除"。这三条同时满足的最省事方案，是找一个"僵尸默认不会穿过、但仍可被啃"的植物实体。
- 决策：防具堆用 `SEED_POTATOMINE` 的 `STATE_NOTREADY` 状态做实体（`Plant::UpdatePotato()` 里对 `mModArmorPile` 直接 return，永不武装/爆炸）。
  - 挡普通僵尸：未出土的土豆雷是合法植物，僵尸会停下啃它。
  - 挡矿工僵尸：`Zombie::CanTargetPlant()` 在 `PHASE_DIGGER_TUNNELING` 时只对 `SEED_POTATOMINE && STATE_NOTREADY` 返回 true，正好命中。
  - 可被啃：`Zombie::EatPlant()` 对 `potatomine && mState != NOTREADY` 才 return，所以 NOTREADY 状态可被吃。
- 代价：外观必须自己画（`Plant::Draw` 里拦截），且"缠绕水草"只能用绿色藤蔓色块示意（缠绕水草没有静态贴图资源，reanim 在草地上不可见）。

## D-54 紫卡合并用「基底消失 + 新植物记录基底类型」实现

- 决策：合并时让基底植物正常消失，紫卡植物在 `mModMergedBase` 里记住基底类型，运行时按基底改弹型/产出。
- 理由：引擎原本的升级流程就是「基底 Die() 后放新植物」，沿用它可以避免维护两套植物实体、也天然继承冷却与卡槽逻辑。
- 代价：外观只剩紫卡本体，需要后续单独做叠加外观；合并信息不写进存档（重新读档后退化为独立紫卡）。

## D-55 忧郁菇合并保留原版 4 个开火帧，只替换伤害形式

- 决策：合并后 `Plant::Fire` 跳过 `DoRowAreaDamage(20, 2U)`，改走紫卡共用的弹型继承块；4 发仍由 `UpdateShooting` 里原版的 126/98/70/42 帧触发，投手基底在每发前调用 `FindTargetZombie`。
- 理由：①原版忧郁菇的节奏本来就是「4 次云 + 4 次伤害」，沿用开火帧能保持攻速和手感，不需要新计时器；②弹型继承块已经覆盖豌豆/寒冰/小喷菇/卷心菜/玉米/西瓜，合并只需换伤害入口；③合并后抑制 `PARTICLE_GLOOMCLOUD`，避免玩家误以为范围伤害还在。
- 代价：合并后完全失去 3×3 范围伤害，只对单行目标输出；投手基底需要每发重新索敌，目标死亡时该发可能空放。

## D-56 玉米加农炮用同一植物实体的 `mModCobMortar` 表示形态

- 决策：不新增玉米炮植物类型或第二张卡；双格加农炮与单格迫击炮共用 `SEED_COBCANNON`，由 `Plant::mModCobMortar` 区分。占格由 `Board::GetPlantsOnLawn` 按形态决定，右键在 `Plant::MouseDown` 的 `theClickCount < 0` 分支切换，单格形态在 READY 时优先打正在啃自己的僵尸，否则打全屏最靠左的活僵尸。种在基底上时，单格迫击炮的炮弹落地会以落点为圆心、向四周随机角度炸成 N 颗基底子弹（杨桃式 `MOTION_STAR`，可跨行）；双格加农炮仍发射原版 COBBIG。
- 理由：①原版玉米炮本来就占两列，用 bool 切换比维护两套植物/卡牌/存档字段省事；②右键处理已有向日葵/卷心菜/土豆雷先例，输入路径现成；③卡槽用 `SeedPacketSlotSpan` 只在选卡与卡槽排布层做文章，避免改 `SeedType` 枚举和美术资源；④玉米炮分形态继承：双格加农炮不继承基底（手动选点用 COBBIG），单格迫击炮把 COBBIG 当载荷、落点按基底弹型炸成 N = ⌈300 / 基底单发伤害⌉ 颗，既保留全屏落点，又让合并有实际收益；⑤单格形态更靠前，给 150 帧首次预装填 + 1000 血，并把自动索敌的落点夹在草坪内，解决「低行炮还没开炮就被啃掉 / 贴边僵尸把炮弹引出界」。
- 代价：形态不写进存档，读档后退回双格加农炮；单格自动索敌除「啃自己」外只按「全屏最靠左」选目标，不做血量/威胁加权；单格形态仍沿用原版 3000 帧装填，所以它的定位是「省一格 + 自动索敌 + 更快首装」而不是高频迫击炮；载荷子弹从落点上方错峰落下，不是从炮口逐颗飞出，落地时会按最近同排僵尸重新对中，但目标换行或死亡时仍可能少命中；关卡内玉米炮后面会固定留一个空槽，卡槽看起来不是连续的。
- 追加（2026-11-23）：单格迫击炮改用「缩小玉米炮车架 + 基底植物头部」的拼接外观——`InitModCobVisuals()` 建基底 reanim（设 `mIsAttachment = true` 避免 Board 在左上角重复绘制，并在 `UpdateModCobVisuals()` 中手动 `Update()` 驱动头部动画）、隐藏玉米炮的炮身/玉米/引信/表情，只留车架和轮子；`Plant::Draw` 用 `Reanimation::OverrideScale` 把车架拉成 `(0.66,0.48)`、左移 8px、下移 53px，头部放大到 1.30（投手 `-22`、豌豆 `10`），并按「后层车架 → 头部 → 前层车架」画三次；后层用 `CobCannon_log2 + backwheels`（log2 的 y 更小，在上），前层用 `CobCannon_log1 + outerwheels`（通过 `AssignRenderGroupToTrack` 切换），让前车架遮住头部下缘，整体仍只占一格；豌豆基底用 `anim_head_idle`/`anim_head_shooting`（其身体与头部是两个 reanim）。单格迫击炮每次射击后装填 `COBCANNON_MORTAR_RELOAD=40` 帧，加 206 帧开火和 90 帧装填动画约 3.36 秒一发，比投手 300 帧稍慢；双格仍 3000 帧。单格迫击炮 READY 时最多锁 4 个全屏目标，一次开火每个目标一发带基底载荷的 COBBIG。双格加农炮不拼接，只把 COBBIG 贴图换成基底投手弹。玉米投手基底的迫击炮载荷改成 `PROJECTILE_BUTTER`（8 颗），加农炮炮弹设 `mModCobButter`，`DoSplashDamage` 命中后 `ApplyButter`。


## D-57 游戏内调试面板用 F1-F8，默认隐藏

- 决策：不引入外部调试器/控制台，直接在 `Board` 上做半透明覆盖层；`ModConfig::DEBUG_PANEL=1` 控制编译，`mModDebugPanel` 默认 false，F1 开关。
- 理由：①需求是“边玩边测试”，面板与鼠标格/植物/僵尸同帧读取，最直观；②F1-F8 不与原版操作冲突，且 F3 用鼠标行刷怪、F6/F7 改状态，能覆盖大部分回归场景；③面板只读 `Board` 字段，不改游戏逻辑，失败时按 F1 隐藏即可。
- 代价：面板固定占左下角，会遮住部分草坪；默认关闭，需要时手动按 F1。

## D-58 回归修复：撑杆跳防具/落地、双发精准、埋伏与阳光限定

- 决策：撑杆跳戴防具时不再依赖 reanim 的 `anim_cone/anim_bucket` 轨道，而是在 `Zombie::Draw` 里用 `GetTrackPosition("anim_head1")` 取头部位置后手画 `IMAGE_REANIM_ZOMBIE_CONE1/BUCKET1`；落地时若 `mHelmType != NONE`，取落点格最上层植物并 `Die()`。
- 决策：双发的 `mModPrecise` 从「只限双发种在豌豆上」放宽到所有 `SEED_REPEATER`；第二发保留原版的 25 帧延迟，由 `UpdateShooter` 触发、`UpdateShooting` 生成。
- 决策：1-10 埋伏点继续沿用「最右 4 列、2-5 格、24~60 秒」的规则，但把 `ModUpdateHiddenAmbush()` 的调用从编码事故中恢复，并在 `mModAmbushCount > 0` 后才置 `mModAmbushReady`，允许行初始化前失败后重试。
- 决策：阳光掉落只保留「豌豆射手」和「以豌豆射手为基底的机枪豌豆」，寒冰/双发/三线/分裂/左向/普通机枪都不再掉阳光。
- 理由：①撑杆跳的 reanim 没有头盔轨道，手画是唯一不改 pak 的方案，头部位置用 `anim_head1` 能跟随跳跃/啃食动画；②玩家反馈「双发打防具」本质是精准只给了堆叠形态，放宽到全部双发更符合「双发射手」的定位；③埋伏点由 `Board::Update()` 驱动，调用被注释后整局都不会触发，恢复调用并允许重试最稳；④阳光限定是用户明确要求，避免所有豌豆类都变成经济作物。
- 代价：撑杆跳防具是 2D 贴图，不随头部旋转/缩放，头部大幅倾斜时可能轻微错位；双发第二发仍有 25 帧延迟，不是同一帧双弹；埋伏点首帧偶发 `count=0`，会在下一帧重试；阳光限定后寒冰/双发/三线不再有额外经济收益。

## D-59 双发射手与豌豆类基底合并

- 决策：把「双发种在豌豆类上」写进 `Plant::IsUpgradableTo`，基底类型为 `SEED_PEASHOOTER / SEED_SNOWPEA / SEED_THREEPEATER / SEED_SPLITPEA / SEED_LEFTPEATER` 时返回 true；走原版升级分支，`Board::MouseDownWithPlant` 记录 `mModPendingMergeBase` 后让基底 `Die()`，`Board::AddPlant` 给新双发写 `mModMergedBase/mModMerged`。
- 理由：①用户明确要求「其他豌豆射手作为基底植物与双发射手合并」，基底必须消失；②复用紫卡合并管线（`mModPendingMergeBase` → 基底移除 → 新植物记录基底），不再需要 `mModStackedOnPeashooter` 的叠种特例；③叠种会让 `GetPlantsOnLawn` 的「一格一株」语义变复杂，合并更符合现有铲子/南瓜/AI 逻辑。
- 精确弹：合并后的双发每次射击同时打两颗精确弹；单独种植时每次射击一颗。精确弹只绕过头盔（路障/铁桶），遇到报纸/铁门/梯子等护盾仍先打护盾。
- 代价：双发外观仍是双发本体；三线/分裂/左向基底只继承弹型，不复制三行/前后/向左的攻击方向；合并信息不存档。

## D-60 锤僵尸：波次加速与 Z/X 键盘挥锤
- 选择把 `WhackAZombieSpawning` 的波次重置常数抽到 `ModConfig::WHACK_A_ZOMBIE_WAVE_INTERVAL`，默认 1000 帧，是原版 2000 的一半；代价是关卡总时长缩短、压力更高，但可通过改回 2000 恢复。
- Z/X 不复制挥锤逻辑，而是复用 `Board::KeyDown` 已有的鼠标坐标换算，直接调 `Challenge::MouseDownWhackAZombie`，保证键盘与鼠标命中判定完全一致；鼠标位置仍需玩家自己对准。

## D-61 锤僵尸：僵尸数量 ×10、开场戴夫提示暂停
- 数量：`WhackAZombieSpawning` 的 `aZombieCount` 乘 `WHACK_A_ZOMBIE_ZOMBIE_MULTIPLIER = 10`，单次上限 60；同一墓碑可重复冒出，避免只有 5~9 个墓碑时把数量钳回去。该倍率独立于设置面板的全局僵尸数量倍率，因为用户希望锤僵尸单独高密度、不被全局倍率影响。
- 提示：开场由 `Challenge::WhackAZombieUpdate` 调 `CrazyDaveEnter()` + `CrazyDaveTalkMessage`，文本「点僵尸挥锤，Z / X 也行！」并附 `{SHOW_HAMMER}{MOUTH_BIG_SMILE}`；`Board::IsScaryPotterDaveTalking` 对锤僵尸也返回 true，从而复用戴夫绘制/更新。
- 暂停：`Board::Update` 在锤僵尸且戴夫未离场时直接 return，冻结阳光、僵尸、波次、植物；玩家点击任意处/空格/回车或 900 帧后 `CrazyDaveLeave()`，离场动画结束才恢复。
- 2026-11-24 调整：锤僵尸单次数量倍率从 10 改为 6，单次上限 60 不变。
- 2026-11-24 补充：小鬼僵尸的 reanim 也没有头防具轨道，复用撑杆跳的手画防具逻辑（0.62 缩放）；双发种在三线射手上改为两发都向上下行补发，形成 3 行弹幕。
