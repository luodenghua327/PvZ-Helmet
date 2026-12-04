# 06 · Godot 基底评估与新计划

> 触发：用户在 2026-11-19 拍板「**还是采用 pvz godot 的开源项目作为基底吧**」（m01395）。本文回答三件事：
> ① 这条路到底通不通；② 已经到哪一步、有什么证据；③ 接下来怎么走、哪些必须你拍板。
>
> 标记约定：**`[已验证]`** 本机实测有证据；**`[已有证据·部分]`** 只验证了一部分；**`[未验证]`** 仅有推断；**`[待拍板]`** 需用户决定。

---

## 0. 三十秒版

- **结论**：可行，且已经跑起来了。`[已验证]` 本机用你提供的官方 `main.pak` 自动重建了工程所需资产的 **96.4%**，Godot 4.7.2 成功启动到《PVZ-Godot-Dream》开始菜单（截图 `build/logs/godot-run5.png`）。
- **它替我们省掉的**：原版玩法（冒险/迷你/益智/生存关卡数据 + 全部植物僵尸行为）已有实现；工程**天生 16:9**（视图 1066×600、`canvas_items` 拉伸），宽屏不再是"改引擎"级别的事。
- **它带来的三个新问题**（必须知道）：
  1. **仓库不含素材**。作者因版权删了 `assets/`，代码里却有 1913 处引用。我们要自己从 `main.pak` 重建——**已自动化，96.4% 命中**，剩 3.6% 是作者自制 UI/BGM/字体。`[已验证]`
  2. **许可是非商用**。`LICENSE` = Custom Non-Commercial License v1.0（禁商用，允许同人改编/修改/免费分享）。免费公开分发没问题，但**整个改版从此受非商用约束，不能再改回 MIT**。`[已验证]`
  3. **鸿蒙没有可用的 Godot 4.7**。官方 OpenHarmony 移植 PR #108553 仍未合并且**只支持 Vulkan**，稳定分支是 Godot 4.4.1。鸿蒙首发从"SDL3 已有后端"变成"要自己移植引擎"，这是**当前最大风险**，需要你选路线（见 §6 D-G1）。`[已验证]`

---

## 1. 事实基础（全部本机实测）

### 1.1 工程

| 项 | 值 | 证据 |
|---|---|---|
| 仓库 | `hsk-dream/PVZ-Godot-Dream`，main @ `740691c` | `third_party/PVZ-Godot-Dream` |
| 规模 | 1961 文件 / 80.6 MB；GDScript 470 个（`scripts/` 393、`addons/` 76） | 本地统计 |
| 引擎要求 | Godot **4.7**、`GL Compatibility` 渲染器 | `project.godot` |
| 视图 | `viewport_width=1066`、`viewport_height=600`、`stretch/mode="canvas_items"` → **原生 16:9** | `project.godot` |
| 动画 | `animation/` 69.1 MB / 524 个 `.tres`（reanim 已转换） | 本地统计 |
| 关卡数据 | adventure 11、minigame 9、puzzle 30、survival 15 个 `.tres` | `resources/level_date_resource/` |
| 存档 | `SaveService` → `user://<用户名>/GlobalSaveGame.json` | `scripts/` |
| 许可 | Custom Non-Commercial License v1.0（2025-07-31） | `LICENSE` |
| 代码规范 | `AGENTS.md`：中文注释、所有变量注明用途、默认不新增/不运行测试 | 仓库根 |

### 1.2 引擎

- Godot **4.7.2-stable**（`ed1daf0bf`），已下载解压到 `tools/godot/`：`Godot_v4.7.2-stable_win64.exe` 180,858,888 B、`..._console.exe` 198,152 B。`[已验证]`
- 本机启动日志：`OpenGL API 3.3.0 NVIDIA 617.42 - Compatibility`（RTX 5060 Laptop）。`[已验证]`
- 导出模板 `Godot_v4.7.2-stable_export_templates.tpz`（1.28 GB）**尚未下载**，Android/鸿蒙导出前必须补。`[未验证]`

### 1.3 资产缺口与重建（关键路径）

- 工程引用的资产唯一数 **1695** 条 `res://assets/...`（`.gd/.tscn/.tres` 全扫）。`[已验证]`
- 首次 headless 导入：145 条 `SCRIPT ERROR: Parse Error` + 134 条 `Parse Error`，**全部是缺资产导致**（preload 不存在），脚本本身能解析。`[已验证]`
- 自研脚本 `tools/godot-assets-build.py` 从 `officialArchive/中文年度加强版完整版/main.pak` 按引用路径重建：**1634 / 1695 = 96.4%**（suffix 1280 / basename 335 / stem 13 / stem-multi 6 / 未命中 61），落盘 1634 文件 / 13.3 MB。`[已验证]`
- 未命中 61 条分类：
  - 9 个 `audio/BGM/*.mp3`：pak 里音乐是 `.mo3`/`.ogg`，需转码；
  - 3 个字体：`Bake_Soda.otf`、`SIMSUN.TTC`、`方正少儿_GBK.ttf`；`[已有证据·部分]` 已用 `officialArchive/PvZ相关字体整理(30件)` 里的方正少儿 GBK 补上，另两个是本地占位（**宋体不可随包分发**）；
  - 45 张 png + 2 个无扩展名 reanim 记录：`*_Mask.png`（作者用 BitMap importer 导出）、`UI_BG/*`、`*_New.png`（作者为宽屏自制，官方 pak 无来源）。
- 给 36 个缺口写 1×1 占位图后，`res://scenes/main/01StartMenu.tscn` **通过解析并成功运行**：headless `--quit-after 300` 退出码 0，窗口标题 `GodotPVZ-Dream (DEBUG)`，画面见 `build/logs/godot-run5.png`（开始冒险模式/迷你游戏/益智模式/生存模式石碑 + 新用户输入框）。`[已验证]`
- 仍存在的非致命错误：`SoundManager` 因缺 BGM preload 而加载不全（`setup_ui_start_menu_sound` 等函数缺失）、部分动画纹理占位导致贴图缺失。→ 补 BGM/字体/自制 UI 后自然消失。`[已有证据·部分]`

### 1.4 结论

- 工程**能跑**、玩法**已有**、宽屏**天然支持**；缺的是**素材**与**鸿蒙**。素材已证明可自动化重建；鸿蒙是唯一需要"工程实现"而不是"管线补洞"的风险。`[已验证]`

---

## 2. 已跑通的证据链（可复现）

```powershell
# 1) 引擎
tools\godot\Godot_v4.7.2-stable_win64_console.exe --version    # 4.7.2.stable.official.ed1daf0bf

# 2) 重建 assets（读你自己的 main.pak，只读不修改）
python tools\godot-assets-build.py            # 1634/1695 = 96.4%
python tools\godot-assets-placeholder.py      # 给作者自制 UI 补 1x1 占位（本地验证用）

# 3) 导入 + 运行
tools\godot\Godot_v4.7.2-stable_win64_console.exe --headless --path third_party\PVZ-Godot-Dream --import
tools\godot\Godot_v4.7.2-stable_win64.exe --path third_party\PVZ-Godot-Dream --resolution 1600x900
```

| 产物 | 说明 |
|---|---|
| `build/logs/godot-import.txt` | 首次导入日志（缺资产基线：1300 唯一缺失） |
| `build/f0/godot-asset-map.csv` | 缺失引用 → pak 记录映射（97.3%） |
| `build/f1/godot-assets-map.csv` | 全引用 → pak 记录映射（96.4%） |
| `build/logs/godot-run4.txt` / `godot-run5.png` | 修完资产后的运行日志与开始菜单截图 |
| `tools/godot-asset-gap.py`、`tools/godot-assets-build.py`、`tools/godot-assets-placeholder.py` | 资产重建三件套（自研，可入库） |

> 说明：assets 目前落在 `third_party/PVZ-Godot-Dream/assets/`，**不入库、不发布**；后续会迁到自研 `game/` 工程并做外置。

### 2.1 G0 工程转正 + G1 进关记录（2026-11-19 实跑）

```powershell
robocopy third_party\PVZ-Godot-Dream game /E /XD .git .godot assets
powershell -File scripts\godot-run.ps1 -Action assets -Project game    # 1634 真实资产 + 占位 + 静音 BGM
powershell -File scripts\godot-run.ps1 -Action import -Project game    # exit=0
powershell -File scripts\godot-run.ps1 -Action shot   -Project game -Resolution 1280x720
```

| 证据 | 结果 |
|---|---|
| `build\logs\godot-verify2-out.txt` / `-err.txt` | headless **exit=0 / missing=0 / script_errors=0** |
| `build\logs\godot-g1-menu.png` | 开始菜单（1280×720，中文） |
| `build\logs\godot-g1-adventure.png` | 冒险模式关卡选择，"白天"已解锁 |
| `build\logs\godot-g1-level.png` | 进入白天 1-1：草坪、路障/铁桶/撑杆僵尸正常渲染 |
| `build\f2\godot-missing-report.csv` | 缺失引用 51 条 → pak 候选统计（norm 20 / strip-digits 4 / stem 3 / unmatched 24） |

- 这轮修复：① 3 个音效按"去尾数字"从 pak 补齐（`shieldhit1←sounds\shieldhit.ogg`、`splat1←splat.ogg`、`throw1←throw.ogg`）；② 11 个 BGM 用 0.5s 静音 WAV 占位并把引用改 `.wav`（`tools/godot-bgm-placeholder.py`）；③ `scripts/main_game_item/scary_pot.gd` 的失效 `preload("uid://bcaaxvox84hq5")` 改为路径 `res://assets/image/main_game_item/Scary_Pot_water.png`。
- **仍未解决**：种子栏/卡片 UI 不可见——作者自制 `*_Mask.png`、`UI_BG/*`、`*_New.png` 在官方 pak 无对应源，只能用透明占位。这不阻塞"能进关"，G3 换 TV 前端时整体重做（见 D-02/D-03）。
- 新工具（均可入库）：`tools/godot-assets-missing-report.py`、`tools/godot-bgm-placeholder.py`、`tools/make-blank-png.py`、`scripts/godot-run.ps1`。

### 2.2 G2 资产管线产品化（2026-11-19 完成）

一条命令（内部 = `--apply` 落盘 + `--validate --strict` 校验）：

```powershell
powershell -File scripts\godot-run.ps1 -Action assets -Project game
```

核心是 `tools/pvz-assets-pipeline.py`，能力：

| 能力 | 说明 |
|---|---|
| 引用扫描 | 扫 `.gd/.tscn/.tres/.json/.cfg/.gdshader`，共 1695 条 `res://assets` 引用 |
| pak 匹配梯度 | 路径 → 文件名 → 去扩展名 → **去尾部数字**（`shieldhit1←shieldhit`）→ 多候选 stem |
| 覆盖层钩子 | `<project>/mods/assets/<相对路径>` 优先级最高（TV 素材 / HD 卡片注入点），**实测覆盖生效**（报告 `source=override`） |
| 占位补齐 | 缺 PNG → 1x1 透明；缺 BGM（`.mp3` 或 `.wav`）→ 0.5s 静音 WAV 并改引用；仍缺 ogg → pak 最小音效兜底 |
| 字体策略 | 3 个字体标注授权：`方正少儿_GBK`（商业）、`SIMSUN`（微软）、`Bake_Soda`（来源不明，暂用 Pico12 占位）→ **发布前必须换 OFL** |
| 校验/报告 | `build/f3/asset-report.json` + `.csv`（ref / used_by / source / pak / method / exists / placeholder），`--strict` 有缺失返回码 1 |

验收记录（本机实测）：

| 场景 | 结果 |
|---|---|
| 现有 `game/`：`--apply` + `--validate --strict` | `missing=0`，exit=0 |
| **空 assets 全新副本**（robocopy 排除 assets/.godot） | 1639 从 pak + 44 透明 PNG + 9 静音 WAV + 3 字体 → `missing=0`；首次 import 有 145 个首次解析错误，**第二次 import 起 0 错误**；headless run exit=0 |
| 覆盖层优先级 | 报告 `source=override` ✅ |
| `game/` import / verify | `exit=0 missing=0 script_errors=0` |

> 结论：**换机器/删 assets 后，只需"自备 main.pak + 一条命令"即可恢复到可运行状态**（G2 达标）。剩余人工项是 TV 素材替换与 HD 卡片逐张验证（G3），以及发布前把 3 个占位字体换成 OFL 字体。

### 2.3 G1 战斗 UI（种子栏）打通（2026-11-19 实跑）

| 证据 | 结果 |
|---|---|
| `build\logs\godot-a2-battle.png` | 进入 1-1 后**种子栏可见**：阳光 50、出战卡（豌豆射手，100）、右侧铲子、左下"当前僵尸数量：0" |
| `build\logs\godot-a2-choose.png` | 选卡页底部开始按钮显示"开始游戏"（原来只有图标、无文字） |
| `build\logs\godot-a13-planted.png` | 选向日葵（50）→ 点卡 → 点草坪格：**向日葵成功种下，阳光 50→0，卡进入冷却** |

- 根因与修复：
  1. **1×1 点击遮罩**：作者的按钮都用 `*_Mask.png`（BitMap importer）做点击区域，官方 pak 里没有这些图，被补成 1×1 透明图后按钮只剩 1 像素可点。全工程 15 个场景共 39 处 `texture_click_mask` 已移除（`texture_click_mask = ExtResource(...)`），按钮恢复整块可点。
  2. **战斗阶段被棋盘盖住**：`game/scripts/main_game_canvas_layer/canvas_layer_card_slot.gd` 在 `MAIN_GAME` 阶段把 `layer` 设为 -1，改为 10（常驻），并在鼠标移出恢复逻辑里同步改回 10。
  3. **开始按钮没有文字**：`game/scenes/card_slot/card_slot_norm.tscn` 的 `CardSlotCandidate/TextureButton` 增加子 `Label`（"开始游戏"，绿色 18px 描边）。
  4. **pak 里的 JPEG 伪装成 PNG**：11 张 `.png` 实际是 JPEG（`ffd8` 头）/1 张 OLE2，Godot 导入直接 `valid=false`。`tools/pvz-assets-pipeline.py` 新增 `png_payload()`：JPEG → Pillow 转 PNG、非法内容 → 透明占位，并在 `--apply` 时 `repair_png_payloads()` 扫描修复已有文件（实测 11 张全部修复）；`scripts/godot-run.ps1` 自动挑带 Pillow 的 Python。
- 已知问题（其中新建用户叠画已在 §2.4 修复）：
  - `assets/audio/BGM` 仍是静音占位；字体仍是 SIMSUN 等本地占位（不可分发，发布前换 OFL）。
  - "好玩/平衡"和 45 项玩法改动尚未开始。

### 2.4 G1 收尾：结算链路验证 + 新建用户对话框修复（2026-11-19 实跑）

| 证据 | 结果 |
|---|---|
| `build\logs\godot-z3-trophy.png` | 1-1 内触发胜利 → 草坪出现金色奖杯（带拾取光晕） |
| `build\logs\godot-z3-anim.png` | 点奖杯 → 5 秒光芒动画 → 自动切回冒险地图；"白天"格出现奖杯徽章、"黑夜"解锁 |
| 存档 `%APPDATA%\Godot\app_userdata\GodotPVZ-Dream\1\GlobalSaveGame.json` | `"101_0_0001": { "IsSuccess": true }` |
| `build\logs\godot-u2-dialog.png` | 首次启动只显示一个"新建用户"对话框（不再与用户列表叠画） |

- 结算链路（已核对）：`main_game_manager.gd` `create_trophy()` → `try_claim_round_end()`（仅 `MAIN_GAME` 状态接受一次）→ `_finish_round_victory()`（末轮实例化 `TROPHY`，非末轮 `_advance_to_next_round()`）→ 奖杯 `_on_trophy_button_pressed()` 播 `winmusic`、1.5 秒居中、5 秒光芒 → `EventBus "win_main_game"` → `win_main_game()` 写 `IsSuccess` 并存档 → 切回 `MainScenesMap[game_mode]`。
- 新建用户叠画根因与修复：`scripts/start_menu/user.gd` 在"无用户"分支打开了 `panel_create_new_user`，但没有隐藏用户列表面板 `$Panel`（`custom_minimum_size` 617×492，锚点居中）→ 两个面板叠在同一中心。修复：空用户时 `$Panel.visible = false`；有用户时先恢复 `$Panel.visible = true` 再建按钮；`取消` 在无用户时直接 `return`（首次启动必须建用户）。
- 自动化验证用的两个调试钩子（只在 debug 构建 / 环境变量下生效，发布版无效）：
  - `main_game_manager.gd` 末尾 `#region 调试`：F9 强制生成奖杯（`OS.is_debug_build()` 且 `main_game_progress == MAIN_GAME`）。
  - `trophy.gd`：设置环境变量 `PVZ_AUTOWIN=1` 时，奖杯生成 2 秒后自动模拟点击 `_on_trophy_button_pressed()`。
- 未验证 / 遗留：
  - "点好按钮建用户"的端到端点击没能在自动化里稳定复现：本机 Godot 窗口 client 实测 853×480（画布 1066×600 → 0.8 缩放，系统 150% DPI，截图坐标需 ×0.666 才是物理坐标），且开始菜单有入场动画、对话框位置随动画移动；鼠标点输入框可以聚焦并粘贴文字，但底部"好/取消"两键位置漂移，未稳定命中。结论：**外观已修，按钮点击路径 `[未验证]`**。
  - BGM/字体占位与玩法改动见上。

---

## 3. 与 PvZ-Portable 路线对比（为什么这次切换是值得的）

| 维度 | PvZ-Portable（C++/SDL3） | PVZ-Godot-Dream（Godot 4.7） |
|---|---|---|
| 玩法完成度 | 原版完整（源码即关卡数据） | 除僵王/部分小游戏外基本完整 `[已有证据·部分]`（README 声明 + 关卡数据齐全，未逐关实测） |
| 前端/UI | 需自研重排（C 档，38-39 人日） | 已有全部界面场景，改布局即改场景/主题 |
| 宽屏 | 800×600 逻辑坐标 + 4:3 letterbox 硬编码，要改三层 | 视图 1066×600 + `canvas_items`，**天生 16:9**，UI 用锚点/容器 |
| 1080p60 | 要动 GLInterface/视口/输入换算 | 改 viewport 尺寸 + 渲染分辨率即可（GL Compatibility 本机验证可跑） |
| 玩法改造（45 植物+防具/紫卡/地砖） | C++ 改起来重、编译慢 | GDScript 迭代快，资源/类结构清楚 |
| 鸿蒙首发 | SDL3 官方 OHOS 后端 + 工具链已验证；SDL3 pin 到 main 即可 | **无 4.7 支持**：PR #108553 未合并且只支持 Vulkan，需自移植引擎 |
| 许可 | LGPL-3.0-or-later（可商用，须开源） | 非商用许可（免费同人分发 OK，禁商用） |
| 素材 | 复用 main.pak，合规清晰 | 同上，但需重建 assets（已自动化 96.4%） |
| 包体/性能 | ~8.7 MB exe + pak | 引擎 ~180 MB（导出后 ~100 MB 级），2D 够用 |
| 团队门槛 | C++/SDL/GLES | GDScript + Godot 场景系统 |

**结论**：Godot 在"前端、宽屏、玩法迭代速度"上决定性占优，正好对应用户最在意的两件事（TV 版宽屏界面 + 大量植物改版）；代价是**鸿蒙风险**与**非商用许可**。若鸿蒙必须首发且不愿承担引擎移植风险，则 PvZ-Portable 是更稳的底座（这条路我们已完整验证过，随时可回）。

---

## 4. 素材方案（合规是红线）

### 4.1 本地开发/验证（已通）

- 从用户自备的 `main.pak` 重建 `assets/`：`godot-assets-build.py`（96.4%）+ 手工补 3.6%。
- **不入库**：`assets/` 已加进 `.gitignore`（待补）；`third_party/` 只是工作副本。

### 4.2 公开分发（必须解决，关系到能不能发）

Godot 导出会把 `assets/` 打进 `.pck`，所以**不能直接发布导出包**。三条路，见 §6 D-G3：

| 方案 | 做法 | 合规 | 玩家成本 | 工作量 |
|---|---|---|---|---|
| A 发工程+脚本 | 发源码与 `tools/`，玩家自己放 pak 并运行导入脚本，再用 Godot 导出 | 完全合规 | 高（要装 Godot） | 低 |
| **B GDExtension 读 pak**（推荐） | 写一个 GDExtension（C++）在运行时从玩家自己的 `main.pak` 读资源，`assets/` 不随包 | 完全合规 | 低（放 pak 即玩） | 中（2-4 周） |
| C 发空壳+素材目录 | 发布不含 assets 的包，玩家把 assets 目录放到指定位置 | 合规但易被"一键打包"绕过 | 中 | 低 |

> B 方案还能顺带解决"HD 卡片逐张替换"与"TV 素材覆盖"——都在 pak 读取层做覆盖，符合 `docs/20` 的"清单重定向/追加挂载"思路。

### 4.3 HD 卡片 / TV 界面 / 字体

- HD 卡片：工程里卡面资源在 `assets/image/ui/ui_card/`（及卡底/卡面拼接逻辑），逐张替换可行；仍需先解 RSB（`docs/05` §HD，`main.rsb` 需解包器）`[未验证]`。
- TV 界面：工程 UI 是作者自制的 TV 风格；要用 TV 原图，替换 `ui_start_menu/*`、`ui_main_game_menu/*` 对应 png 并校准锚点 `[未验证]`。
- 字体：**只发 OFL**（Noto Sans Hans 已确认 OFL）；方正/华康/宋体仅本地验证，不进发布包。`[已验证]`

---

## 5. 玩法改动怎么落（`docs/design/30` 仍然有效）

- 45 植物 + 14 僵尸 + 4 系统（防具实体化/地砖/紫卡/铲子升级）的**设计规格不变**，只是实现语言从 C++ 换成 GDScript、挂点从 `Lawn/` 换成工程的 `scripts/` + `resources/`。
- 防具实体化（`SYS-A`）与工程现有的 zombie/armor 资源结构冲突最小，建议作为**第一个玩法 spike**：选铁桶僵尸做"防具独立血量 + 掉落 + 可被捡起"（D-01 已确认铁桶为并行规则）。
- 紫卡体系（`SYS-C`）依赖"基底植物"判定，工程里卡片/植物是资源驱动，改动集中。
- **平衡性不做**（用户明确）；先保"规则正确、可演示"。

---

## 6. 需要你拍板的 6 件事

| 编号 | 问题 | 选项 | 建议 |
|---|---|---|---|
| **D-G1** | 鸿蒙首发怎么走 | A 自移植 Godot 4.7（Vulkan+OHOS，25-40 人日，高不确定）；B 用 Godot 4.4.1 + kdada `openharmony` 分支（现成可跑，但项目需从 4.7 降级，15-25 人日）；C 双基座（Win/Android 用 Godot，鸿蒙保留 PvZ-Portable C++ 版本，双份玩法维护） | **先做 B 的 3 天 spike**：用 4.4.1 验证工程能否降级编译/运行；能则 B，不能则评估 A。C 不推荐（双份玩法成本失控） |
| **D-G2** | 接受非商用许可吗 | 接受（免费公开分发、署名作者、禁商用）；不接受（回 PvZ-Portable） | **接受**；在 README/发布页写明许可与素材红线 |
| **D-G3** | 发布形态 | A 发工程+脚本；**B GDExtension 直读 pak**；C 空壳+素材目录 | **B**（最合规且玩家体验最好，2-4 周） |
| **D-G4** | 宽屏基准 | 1280×720 逻辑空间（TV 素材原生，省事）；1920×1080 逻辑空间（1080p 目标最直接，UI 需重排） | **1920×1080 逻辑 + 4K 素材放大容忍**；先按 1280×720 出可玩版，再决定是否升 |
| **D-G5** | 先做界面还是先做玩法 | 先 TV 界面+宽屏；先玩法改造 | **先界面+宽屏**（用户最在意；工程量小、见效快），玩法 spike 并行 |
| **D-G6** | TV 界面替换程度 | 只换背景/面板图；连按钮/菜单一起重排 | 先"只换图 + 校准锚点"，重排放到宽屏阶段 |

> 另：`docs/design/30` 里 Q-01/Q-02（紫卡基底名单）、Q-04（单格迫击炮）、Q-08（铁桶次数数值）仍未拍板，不阻塞 G0/G1。

### 6.1 已拍板（2026-11-19，用户问答确认）

| 编号 | 结论 | 落地 |
|---|---|---|
| **D-G1** | **鸿蒙暂缓**：先跑通 Windows/Android，鸿蒙作为 G6 独立阶段，路线 G5 后再定（D-06） | 里程碑顺序改为 G0→G1→G2→G3→G4→G5(Android)→G6(鸿蒙) |
| **D-G2** | **接受非商用许可**：免费公开分发/修改/署名，禁商用，不改回 MIT（D-05） | README 许可与红线章节 + 发布包附原 LICENSE |
| **D-G3** | **GDExtension 直读玩家 main.pak**：assets 不随包（D-07） | 新增 `game/addons/pvz_pak_loader/`（C++），导出排除 assets |
| **D-G4** | **先 1280×720 逻辑空间**（TV 素材原生），1080p 由拉伸/锚点适配（D-08） | `project.godot` 视图改 1280×720，逐屏校准锚点 |

> 仍未定：D-G5（先界面还是先玩法，建议先界面+宽屏）、D-G6（TV 图替换程度）。这两项不阻塞 G0，可边做边定。

---

## 7. 新计划（里程碑 G0-G6）

| 阶段 | 内容 | 交付物 | 估算（单人） |
|---|---|---|---|
| G0 工程转正 ✅ | 把 `PVZ-Godot-Dream` fork 到 `game/`；assets 外置 + `.gitignore`；一键导入/运行脚本；保留 `third_party/` 只读 | `game/` 可独立开跑 | 2-3 天（**2026-11-19 已完成，见 §2.1**） |
| G1 可玩基线 ✅ | 用自备 pak 跑通：开始菜单 → 冒险关卡 → 选卡 → 对战 → 结算；修 BGM/字体/自制 UI 缺口 | 3 分钟实机录像 + 验收清单 | 已完成主链路（§2.1-2.4）；建用户按钮点击 `[未验证]`，BGM/字体仍占位 |
| G2 资产管线产品化 ✅ | 导入器（pak→assets）带校验报告、缺资产清单、字体替换、TV/HD 覆盖钩子 | `tools/` 一条命令全流程 | 5-8 天（**2026-11-19 已完成，见 §2.2**） |
| G3 宽屏/1080p60 | 逻辑空间/视口/UI 锚点；TV 素材替换；60fps 验证 | 1920×1080 截图与帧率数据 | 8-12 天 |
| G4 玩法改造 | 防具实体化 → 紫卡 → 地砖 → 45 植物/14 僵尸逐项 | 可玩的改动版 | 20-30 天 |
| G5 Android | 装 SDK/NDK/JDK17；导出 APK；触控适配 | APK + 实机测试 | 5-8 天 |
| G6 鸿蒙（**已推迟**，见 D-06） | G5 验收后再定路线（A 4.7 自移植 / B 4.4.1 降级） | HAP + 实机 | 待定 |

**当前排期（2026-11-19 用户确认）**：G0 → G1 → G2 → G3 → G4 → G5（Android），鸿蒙移到 G6、等 G5 后再拍板。
不含鸿蒙约 **8-11 周**；鸿蒙另计（B 路线约 15-25 天，A 路线 25-40 天）。

---

## 8. 下一步（2026-11-19 已确认，按 G0 开工）

1. ~~D-G1/D-G2/D-G3 先回~~ → **已拍板**：鸿蒙暂缓、接受非商用、GDExtension 发布形态、先 1280×720（见 §6.1）。
2. ~~把工程 fork 到 `game/`，写 `scripts/godot-run.ps1`（导入/运行/截图一条命令）~~ → **已完成（G0）**；素材管线也已产品化（G2，`tools/pvz-assets-pipeline.py`）。
3. ~~跑通"开始冒险 → 选卡 → 对战 → 结算"（G1）~~ → **主链路已通**（§2.3 种子栏/种植，§2.4 结算+建用户对话框修复）；剩 BGM/字体占位与"建用户按钮点击"未验证。下一步进入 G3：TV 素材替换 + 前端宽屏重排（或先做 G4 玩法改动的第一个 spike：铁桶防具实体化）。
4. 之后接 G3：TV 版种子栏/选卡 UI 重排（覆盖层 `game/mods/assets` 注入 TV 图，场景按 TV 布局改锚点），再验 1080p60。
4. 鸿蒙方案移到 G5 之后；届时先做 Godot 4.4.1 降级 3 天 spike，再定 A/B。
5. 更新交接文档：基底从 PvZ-Portable 切换到 Godot 后的"哪些文档还有效/哪些作废"。

---

## 9. 速查

| 项 | 值 |
|---|---|
| Godot 引擎 | `tools/godot/Godot_v4.7.2-stable_win64.exe`（4.7.2 `ed1daf0bf`） |
| 工程 | `third_party/PVZ-Godot-Dream`（main `740691c`，非商用许可） |
| 运行 | `tools\godot\Godot_v4.7.2-stable_win64.exe --path third_party\PVZ-Godot-Dream` |
| 导入 | 同上加 `--headless --import` |
| 资产重建 | `python tools\godot-assets-build.py`（96.4%） |
| 占位补齐 | `python tools\godot-assets-placeholder.py` |
| 缺口映射 | `build/f1/godot-assets-map.csv` |
| 实机截图 | `build/logs/godot-run5.png` |
| 已废弃路线 | PvZ-Portable（C++/SDL3）代码保留在 `third_party/PvZ-Portable`，构建脚本与 `docs/10` 仍可复用 |
