# 素材目录规范（game2/mods/assets）

> 2026-11-20 起，游戏用到的全部美术素材按"类别 / 场景"分目录存放。
> 这些文件都是**官方美术的再加工产物**，被 `.gitignore` 忽略：不入库、不随发布包分发，
> 换机器需要重跑"解包 + 转换"（见 `docs/20-asset-pipeline.md`）。

## 顶层

```
game2/mods/assets/
├── art/     美术（贴图、动画场景、UI 图、清单 JSON）
└── audio/   音频
    └── sfx/   ＊.ogg（169 个音效）
```

## art/ 二层

| 目录 | 内容 | 文件数 |
| --- | --- | --- |
| `art/plants/<植物>/` | 每株植物一个目录：`<植物>.tscn` + `<植物>_<片段>.tres` + 该植物的 reanim 零件 PNG | 1419 |
| `art/zombies/<僵尸>/` | 每类僵尸一个目录（`Zombie`、`Zombie_cone`、`Zombie_boss`、`Zombie_backup`…），结构同上 | 1882 |
| `art/characters/CrazyDave/` | 戴夫 | 112 |
| `art/scenes/<场景>/` | `SelectorScreen`（选卡背景）、`LoadBar`（启动进度条零件） | 121 |
| `art/effects/<效果>/` | 特效与阳光（`Sun/`、`ZombiesWon.jpg` 等） | 117 |
| `art/props/<道具>/` | 割草机、小推车、商店、老虎机、铲子、水桶等 | 205 |
| `art/scenery/` | 主菜单树、远景等布景 | 42 |
| `art/backgrounds/` | 5 张 HD 战斗背景 `bg_{day,night,pool,fog,roof}.png` + `battle_bg.json` | 11 |
| `art/portraits/` | 8 张植物/僵尸立绘（卡片与图鉴用） | 16 |
| `art/misc/` | 无法归入以上的零散图（勋章、成就图标等） | 68 |
| `art/shared/` | 被多个类别共用的零件（如 `Zombie_outerarm_*` 同时被 Chomper 与 Zombie 引用） | 4 |
| `art/ui/` | 界面 | 763 |

## art/ui/ 三层

| 目录 | 内容 |
| --- | --- |
| `ui/cards/` | 种子卡片图集切图 + `cards_index.json` |
| `ui/chooser/` | 选卡界面底板 |
| `ui/hud/` | 战斗 HUD：阳光条/铲子条/卡片底/旗标条/启动进度条 |
| `ui/levels/` | 冒险选关：关卡牌、锁、缩略图 |
| `ui/menu/` | 主菜单：`menu_bg.png`（HD 版式背景）、`pc_menu_bg.png`（PC 烘焙版）、`bg1_*`、按钮图标、`hd_ui.json`、`menu_buttons.json` |
| `ui/screens/` | 图鉴、商店、选项、成就、结算、字幕（`screens/ach/`、`screens/almanac_plants/`、`screens/almanac_zombies/`、`screens/credits/`） |
| `ui/splash/` | 启动画面：`splash_bg.jpg`、`splash_logo.png`、`splash_glow.png`、`splash_ball.png` |
| `ui/x360/` | Xbox 360（TV）版主菜单三房间的烘焙图与按钮三态 |

## 归类规则

1. **动画场景**：`<场景>.tscn` / `<场景>_<片段>.tres` 与它自己的 reanim 零件 PNG 放同一目录，
   一个场景一个目录（植物按株、僵尸按类型）。
2. **零件归属**：零件 PNG 归到"引用它的动画场景"所在目录；被多个类别引用时进 `art/shared/`。
3. **非动画 UI**：按界面归属分 `menu / hud / cards / chooser / levels / screens / splash / x360`。
4. **JSON 清单**跟随其描述的素材走：`cards_index.json` 在 `cards/`、`hd_ui.json` 与
   `menu_buttons.json` 在 `menu/`、`battle_bg.json` 在 `backgrounds/`。

## 代码侧入口

运行时统一从 `res://mods/assets/art/...` 取图：

- `game2/scripts/battle/battle.gd`：`ART_DIR`、`SCENE_ASSET_SUBDIR`、`static func anim_scene_path(scene_name)`；
  另有 `HUD_DIR`、`SPRITE_DIR`（立绘）、`CARD_ART_DIR`、`BG_DIR`、`SUN_TEX_PATH`、`SHOVEL_TEX_PATH`、
  `SHOVEL_BANK_TEX_PATH`、`SFX_DIR`。
- 其它界面脚本各自有常量：`seed_chooser.gd`（`CARDS_INDEX`）、`almanac.gd`、`store.gd`、`options.gd`、
  `achievements.gd`、`splash.gd`、`main_menu.gd`、`hd_main_menu.gd`、`x360_main_menu.gd`、`adventure_select.gd`。
- `tools/r2ga-convert.py` 重新转换 reanim 时按 `scene_subdir()` 自动落进对应目录，并把零件贴图路径
  重写成它在 `art/` 树里的真实位置。

## 验证

```powershell
powershell -NoProfile -File scripts\godot-run.ps1 -Action import -Project game2   # 期望 missing=0 script_errors=0
python build\f33\check_asset_refs.py                                              # 期望「OK: 全部存在」
python build\f33\shot_screens.py                                                  # 11 个界面逐屏截图 + 报错检查
```

2026-11-20 迁移结果：移动 5060 个文件、改写 2734 个文件里的 7315 处引用；静态检查 7336 条字面路径
全部存在；`import` / `verify` / `battle_features_smoke`（pass=10 fail=0）/ `probe_attack`（27/27）全绿；
11 个界面截图无 `Resource file not found`。
