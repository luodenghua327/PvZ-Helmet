# 22 · PvZ-Portable 改版工程（只改代码）

> 2026-11-22 起，改版方向从「Godot 重写（`game2/`）」切换为「在成熟开源实现上做 C++ 代码改版」。
> 用户要求：**只改代码，不修改 `main.pak`，不修改界面（美术与布局数值都不动）**。
> `game2/` 冻结保留，不再投入；仅作历史参考与素材/UI 实验备份。

## 1. 基座

| 项 | 值 |
|---|---|
| 项目 | PvZ-Portable（社区 C++ 重实现，LGPL-3.0-or-later） |
| 位置 | `third_party/PvZ-Portable` |
| 源码 commit | `730dbce` |
| 语言/框架 | C++20 · SDL3 · OpenGL ES 2.0 |
| 规模 | `src/` 246 个文件，约 10.9 万行 |
| 运行时素材 | 需要玩家自备的 `main.pak` + `properties/`（本仓库不收录，见 §5） |

基座**没有任何 mod/插件机制**（`grep -i "ModLoader|mods/|plugin"` 无命中），所以「只改代码」= 直接维护本仓库内的源码分支/补丁，通过 CMake 重新编译出 exe。

## 2. 构建环境（本机已就绪）

| 工具 | 路径 | 版本 |
|---|---|---|
| Visual Studio | `D:\vs` | 2026，MSVC 14.51.36231 |
| vcpkg | `tools/vcpkg`（仓库内，已装好依赖） | triplet `x64-windows-static` |
| CMake | `D:\vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe` | 4.3.1-msvc1 |
| Ninja | `tools/ninja/ninja.exe` | 1.13.2 |
| 构建树 | `build/windows/cmake`（已配置，增量编译） | — |
| 输出 | `build/windows/cmake/pvz-portable.exe` → 复制到 `build/windows/dist/` | — |

依赖（`tools/vcpkg/installed/x64-windows-static/lib`）：`SDL3-static`、`SDL3_mixer-static`、`libpng16`、`jpeg`、`turbojpeg`、`zlib`（`libzs`）、`openmpt`、`mpg123`、`ogg`、`vorbis*`。

### 编译命令（必须先进 MSVC 环境，否则找不到标准库头）

```powershell
cmd /c 'call "D:\vs\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 && "D:\vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --build "D:\PvZModified\build\windows\cmake"'
```

或直接用封装脚本：`powershell -File tools/pvz-mod-build.ps1`

> 踩坑记录：直接在普通 PowerShell 里 `cmake --build` 会以 `fatal error C1083: 无法打开包括文件: "cstdint"` 失败 —— 因为 `INCLUDE/LIB` 环境变量只在 vcvars 里才有。构建树本身是好的，缺的只是环境。
> CMake 用 `file(GLOB ...)` 收集源文件，**新增 .cpp 后重新构建会自动 Re-running CMake**（本次新增 `src/ModConfig.cpp` 就触发了 `GLOB mismatch!` → 自动重配）。

## 3. 运行

```powershell
# 目录里必须有 main.pak + properties/
cd build\windows\dist
.\pvz-portable.exe            # 或 .\pvz-portable.exe -resdir <素材目录>
```

- 存档/缓存：`%APPDATA%\io.github.wszqkzqk\PvZPortable\`（`userdata\`、`cache64\`、`registry.regemu`）。
- 启动日志走 **stderr**：`First Draw Time: …`、`LOADING:Long reanim …`、以及本改版加的 `[PVZ-MOD] …` 行。

## 4. 改版数值入口（本仓库新增）

`src/ModConfig.h` —— **所有改版数值集中在这里**，原版数值写在注释里，便于对照/回滚。

```cpp
namespace ModConfig
{
constexpr int ADVENTURE_FIRST_LEVEL_SUN = 500;   // 原版 150
constexpr int ADVENTURE_START_SUN       = 200;   // 原版 50
void LogSummary();                               // 启动时打印生效值到 stderr
}
```

接线位置：

| 文件 | 改动 |
|---|---|
| `src/Lawn/Board.cpp` | `#include "ModConfig.h"`；`Board::Board` 里起始阳光分支改用两个常量（约 1352–1360 行） |
| `src/main.cpp` | `#include "ModConfig.h"`；`gLawnApp->Init();` 之后调用 `ModConfig::LogSummary();` |
| `src/ModConfig.cpp` | 新增；`fprintf(stderr, …)` 打印生效数值，用于验证 exe 是否包含本次改动 |

### 首批验证改动（2026-11-22）

- 冒险模式 **1-1 初始阳光 150 → 500**；
- 冒险模式 **其余关初始阳光 50 → 200**。

验证方式：重新编译后启动，stderr 出现

```
[PVZ-MOD] mod config loaded (code-only mod build)
[PVZ-MOD] adventure first level start sun = 500 (vanilla 150)
[PVZ-MOD] adventure normal level start sun = 200 (vanilla 50)
```

说明新 exe 已包含改动；进游戏新开冒险 1-1 时天空阳光为 500 即玩法层生效。

## 5. 素材（不入库）

`build/windows/dist/` 需要：

- `main.pak` —— 来自本机合法购买的《植物大战僵尸 中文年度加强版》，路径 `officialArchive/中文年度加强版完整版/main.pak`（171,001,938 B）；
- `properties/` —— 原版 GOTY 的 `properties/` 目录。中文年度版归档里**没有**这个目录，本次用仓库自研工具从 pak 内直接导出：

```powershell
python tools/pak-extract-bulk.py build\windows\dist\main.pak --out build\windows\dist --prefix properties/
# extracted 10 files, 194340 bytes
```

导出结果：`default.xml`、`Gameid001WD.xml`、`LawnStrings.txt`、`Layout.xml`、`partner.xml(.sig)`、`partner_logo.jpg`、`resources.xml`、`Thumbs.db`、`ZombatarTOS.txt`。
> 这些文件属于 EA/PopCap，**不得入仓库、不得随发布包分发**（见 `docs/20-asset-pipeline.md`）。仅本机开发/自测使用。

## 6. 现有资源可改动的位置（后续改玩法时的入口清单）

| 想改什么 | 看哪里 |
|---|---|
| 植物数值（费用/冷却/伤害/血量/攻击间隔） | `src/Lawn/Plant.cpp:48` `constinit const PlantDefinition gPlantDefs[SeedType::NUM_SEED_TYPES]` |
| 僵尸数值（血量/速度/伤害/啃食） | `src/Lawn/Zombie.cpp`、`Zombie.h`（`ZombieDefinition` 表） |
| 全局常量（网格、波次、阳光上限等） | `src/GameConstants.h` |
| 关卡/波次生成 | `src/Lawn/Board.cpp`（`InitZombieWaves`、`ProcessGameObjects`）、`src/Lawn/Challenge.cpp` |
| 弹道/命中判定 | `src/Lawn/Projectile.cpp`、`Board.cpp` 的 `Projectile` 相关分支 |
| 小游戏/生存/益智规则 | `src/Lawn/Challenge.cpp`、`src/Lawn/System/*` |
| 界面 | **不动**（`src/Lawn/Widget/*`、`src/Lawn/System/*Screen*`、`properties/Layout.xml`、pak 内 UI 图） |

## 7. 边界规则（用户确定）

1. **不修改 `main.pak`**：不改 pak 里的图/音/界面资源，也不重新打包 pak。
2. **不修改界面**：菜单、图鉴、选卡、商店等界面的美术与布局数值都不动；只改玩法逻辑与数值。
3. 因此「新植物/新僵尸」只能复用 pak 内已有 reanim 与贴图，通过代码组合（例如同一外观不同数值/行为）。
4. 每次改动都要能重新编译出可运行 exe，并保留原版数值注释以便回滚。

## 8. 验证记录（2026-11-22 首次跑通）

| 步骤 | 结果 |
|---|---|
| vcpkg 依赖 | `tools/vcpkg/installed/x64-windows-static` 已有全部依赖，无需联网安装 |
| 增量编译 | `[4/5] Linking CXX executable pvz-portable.exe`，exit 0 |
| 运行 | 窗口标题 `Plants vs. Zombies 0.1`，`First Draw Time: 1498 ms`，无素材缺失弹窗 |
| 改版生效 | stderr 三行 `[PVZ-MOD] …`，数值 500 / 200 |

## 9. 自动化截图与输入（本机实测）

**窗口截图**（远程/锁屏时也能取到画面）：用 Win32 `PrintWindow(hwnd, hdc, 2)`（`PW_RENDERFULLCONTENT`）把窗口内容画到 Bitmap 再存 PNG，P/Invoke 封装见 `build/f34_cap.cs`：

- 窗口客户区 2670×1200，游戏画面 4:3 居中：内容矩形 x=535..2134、y=0..1199（即 800×600 逻辑坐标 ×2 缩放）；
- 客户端坐标 → 游戏逻辑坐标：`lx = (cx - 535) / 2`、`ly = cy / 2`。
- 证据：`docs/evidence/portable-mod-title-1280x960.png`（标题画面，"点击开始！"）、`docs/evidence/portable-mod-startup-log.txt`（stderr 的 `[PVZ-MOD]` 行）。

**合成输入**：`PostMessage(WM_MOUSEMOVE → WM_LBUTTONDOWN → WM_LBUTTONUP)` 能被 SDL3 接收（实测点击标题条后画面变为"读取中…"），但**菜单过场后的画面抓取会拿到旧帧**（`PrintWindow` 对 GL 交换链有时返回上一帧），锁屏状态下也无法用真实输入或屏幕截图。因此"进游戏看数值"这一步建议由人在本地跑一次确认；自动化验证以启动日志 + 源码接线为准。

## 10. 关卡内验证：初始阳光 500（2026-11-22 实测通过）

**结论**：进入冒险模式 1-1 后，阳光计数显示 **500**（原版 150），改版数值入口生效。

- 日志证据：[PVZ-MOD] board created: level=1 mode=0 sun=500（同时可见 level=0 mode=72 sun=200 的片头板）
- 截图证据：docs/evidence/portable-mod-level1-sun500.png（800×600 关卡画面，左上角阳光 500）
- 日志全文：docs/evidence/portable-mod-level1-board-log.txt

**自动化配方（本机实测可复现）**

1. 以 PVZ_MOD_WINDOWED=1 启动 uild\windows\dist\pvz-portable.exe（main.cpp 里的窗口化开关；全屏模式下 PrintWindow 会一直拿到旧帧，因为 GL 交换链不重绘）。
2. SetWindowPos(hwnd, 0, 20, 10, 1100, 800)，再 SetForegroundWindow(hwnd)。
3. 用**真实输入**点击：ClientToScreen(hwnd, 客户区坐标) → SetCursorPos → mouse_event(LEFTDOWN/LEFTUP)。
   - (400, 570) = 标题页点击开始！
   - 等约 7s，(570, 127) = 主菜单开始冒险模式/冒险模式
4. 等约 12s 后 PrintWindow(hwnd, hdc, 2) 截图（窗口化下正常刷新）。

**主菜单控件矩形**（PVZ_MOD_DUMPRECTS=1 时由 GameSelector::Update() 第 90 帧打印，逻辑坐标 800×600）：

| 控件 | 矩形 |
|---|---|
| adventure | (405, 65) 329×125 |
| minigame | (406, 173) 313×130 |
| puzzle | (410, 257) 286×121 |
| survival | (413, 328) 266×124 |
| zombatar | (32, 191) 279×83 |
| options | (565, 475) 81×54 |
| store | (405, 482) 130×89 |
| almanac | (327, 428) 99×99 |

注意：PostMessage 合成点击在窗口未获得前台焦点时常被忽略，必须 SetForegroundWindow 后用真实鼠标事件。

**存档会影响验证**：%APPDATA%\io.github.wszqkzqk\PvZPortable\userdata\game1_0.v4 是进行中关卡存档；它存在时点冒险模式会弹继续游戏？并沿用旧棋盘（阳光仍是旧值）。要验证新的起始阳光，需删除该存档或点确定想要重新开始。

**调试日志**：[PVZ-MOD] board created: level=%d mode=%d sun=%d 保留在 src/Lawn/Board.cpp 的 Board::InitLevel()，后续改动可用它做无侵入断言。

## 11. 植物改动：豌豆射手攻击掉落 25 阳光（2026-11-22）

**改动**：豌豆射手每攻击一次（每发射一发豌豆），在自身脚下生成一个 25 阳光的阳光币（与向日葵同款 CoinType::COIN_SUN + CoinMotion::COIN_MOTION_FROM_PLANT，玩家点击收集后 +25）。

**代码位置**

| 位置 | 内容 |
|---|---|
| src/ModConfig.h | constexpr int PEASHOOTER_SUN_PER_ATTACK = 25;（原版 0；设为 0 即关闭；必须是 25 的整数倍，阳光币面值 25） |
| src/Lawn/Plant.cpp Plant::Fire() | 在早期分支之后、生成弹丸之前：SeedType::SEED_PEASHOOTER 且非 GAMEMODE_INTRO 时 mBoard->AddCoin(mX, mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT)，并打印 [PVZ-MOD] peashooter attacked: spawned N sun coin(s) |
| src/ModConfig.cpp LogSummary() | 启动日志多一行 peashooter sun per attack = 25 (vanilla 0) |

**边界**：只作用于 SEED_PEASHOOTER（双发射手/机枪射手等不加，如需扩展改那一行 mSeedType 判断即可）；片头动画板（GAMEMODE_INTRO，标题画面里那些装饰性豌豆射手）不参与掉落，避免过场动画里冒阳光。

**测试步骤（手工）**：双击 uild\windows\dist\pvz-portable.exe → 点点击开始 → 冒险模式（若弹继续游戏？选重新开始）→ 1-1 起始阳光 500 → 种下豌豆射手（1-1 只有这一张卡，100 阳光）→ 等僵尸进入射程，每发豌豆脚下冒一个阳光币，点掉 +25。

**自动化取证工具**（本机实测可用）：PVZ_MOD_WINDOWED=1 窗口化；PVZ_MOD_DUMPCELLS=1 打印格子原点/种子包矩形（grid origin = 40,80 cell=80x100、1-1 的包 
ect=85,8 size=50x70）；stderr 里的 [PVZ-MOD] peashooter attacked: ... 可直接断言开火掉落。

## 12. 向日葵改动（2026-11-22）

### 12.1 右键发射「阳光弹」

**玩法**：右键点击草坪上的向日葵 → 扣 200 阳光 → 朝右发射一枚阳光形态的弹丸，直线飞行，命中僵尸造成 100 伤害。阳光不足时发射失败并打印拒绝日志。

**代码位置**

| 位置 | 内容 |
|---|---|
| src/ModConfig.h | `constexpr int SUNFLOWER_SUNSHOT_COST = 200;`（设为 0 即关闭）、`constexpr int SUNFLOWER_SUNSHOT_DAMAGE = 100;`（豌豆 20） |
| src/ConstEnums.h | 新增 `PROJECTILE_SUNSHOT = 14`，`NUM_PROJECTILES = 15` |
| src/Lawn/Projectile.cpp | `gProjectileDefinition` 增一行（伤害取 ModConfig）；`ProjectileInitialize` 为阳光弹挂 `REANIM_SUN` 的 reanim 作为外观；`Draw` 返回 `aImage = nullptr`（画面交给 reanim）；`DrawShadow` 直接 `return`；`DoImpact` 命中时打印 `[PVZ-MOD] sun shot hit zombie for %d damage` |
| src/Lawn/Board.cpp/.h | 新增 `ModFireSunflowerSunShot(Plant*)`：校验植物存活 → 校验阳光足够（否则打印 `sunflower sun shot refused`）→ 扣阳光 → `AddProjectile(..., PROJECTILE_SUNSHOT)` → 打印 `sunflower fired sun shot: -%d sun (left %d), damage %d` |
| src/Lawn/Plant.cpp `Plant::MouseDown` | 原本 `if (theClickCount < 0) return;`（右键无行为），改为右键时若 `mSeedType == SEED_SUNFLOWER` 调 `mBoard->ModFireSunflowerSunShot(this)` |

**关键坑**：弹丸的 `mDamageRangeFlags` 必须设成 `thePlant->GetDamageRangeFlags()`（向日葵返回 `1` = `DAMAGES_GROUND`）。若留 `0`，`Zombie::EffectedByDamage()` 会判定"吃不到伤害"，弹丸笔直穿过僵尸——第一次实现就踩了这个坑。

### 12.2 被僵尸啃食时掉落阳光

**玩法**：向日葵被僵尸啃食时掉阳光，规则照抄「我是僵尸」模式：每被咬掉 40 点生命（一个阶段）掉落一枚 25 阳光的阳光币；被咬死的那一口也掉一枚。

**代码位置**

| 位置 | 内容 |
|---|---|
| src/ModConfig.h | `constexpr int SUNFLOWER_SUN_WHEN_EATEN = 25;`（每阶段阳光数，必须 25 的整数倍；0 = 关闭，恢复原版普通模式） |
| src/Lawn/Zombie.cpp `Zombie::EatPlant` | 原版 `if (mApp->IsIZombieLevel() && SEED_SUNFLOWER)` 的掉落块，扩成 `SEED_SUNFLOWER && (IsIZombieLevel() || ModConfig::SUNFLOWER_SUN_WHEN_EATEN > 0)`；非 I,Zombie 模式按 ModConfig 数量掉币，并打印 `[PVZ-MOD] sunflower chewed: dropped %d sun coin(s)` |

**边界**：「我是僵尸」模式的原有行为完全不变（仍是一阶段一枚）；只影响普通模式；`SUNFLOWER_SUN_WHEN_EATEN = 0` 即回到原版。

### 12.3 调试钩子（环境变量，保留在源码里）

| 变量 | 作用 |
|---|---|
| `PVZ_MOD_WINDOWED=1` | 启动后强制窗口化（全屏下 PrintWindow/截屏会拿到旧帧，自动化必须窗口化） |
| `PVZ_MOD_TESTLEVEL=<n>` | 点冒险模式时直接跳到第 n 关（免选关） |
| `PVZ_MOD_TESTSUN=<n>` | 覆盖关卡起始阳光 |
| `PVZ_MOD_AUTO_PLANT_SUNFLOWER=1` | 进关后在第 2 列第 1 行自动种一株向日葵 |
| `PVZ_MOD_AUTO_SUNSHOT=1` | 每 90 帧让第一株向日葵自动发射一次阳光弹 |
| `PVZ_MOD_DUMPCELLS=1` | 打印格子原点、种子包矩形 |

> 这些钩子只在设置了对应环境变量时生效，正常启动无任何影响；发布前可按需删掉。

**验证记录**：右键发射日志 `sunflower fired sun shot: -200 sun (left 750), damage 100` / `(left 500)` / `(left 300)`，截图里可见阳光形态弹丸在草坪上飞行；吃咬掉落的日志 `sunflower chewed: dropped 1 sun coin(s) (+25 sun when collected)`。

## 13. 防具系统第一件：路障（交通锥，2026-11-22）

路障按"血量大幅提高 + 挨打够次数就整块掉落成地面物体 + 地面防具可被植物打掉 + 被经过的僵尸捡起戴上"实现。

### 13.1 数值（全部在 `src/ModConfig.h`）

| 常量 | 默认 | 说明 |
|---|---|---|
| `CONE_HELM_MAX_HEALTH` | 3000 | 路障血量（原版 370，约 8 倍） |
| `CONE_HELM_DROP_HITS` | 20 | 挨打这么多次后整块掉落；0 = 关掉掉落（退回原版"打碎才掉"） |
| `CONE_DROPPED_MAX_HEALTH` | 800 | 掉在地面后作为可攻击物体的血量（约 40 发豌豆） |
| `CONE_DROPPED_PICKUPABLE` | 1 | 是否允许路过的僵尸捡起；0 = 只当靶子 |

### 13.2 代码位置

| 位置 | 内容 |
|---|---|
| `src/ConstEnums.h` | 新增 `GridItemType::GRIDITEM_DROPPED_CONE = 13`（地面掉落物走原版 GridItem 体系，存档天然兼容） |
| `src/Lawn/Zombie.h` | `mModHelmHits`（挨打计数）、`mModPickupCooldown`（刚掉过防具的僵尸 240 帧内不会把自己掉的再捡回来）；两者**故意不参与存档同步** |
| `src/Lawn/Zombie.cpp` 构造 | 路障僵尸 `mHelmHealth = ModConfig::CONE_HELM_MAX_HEALTH` |
| `src/Lawn/Zombie.cpp TakeHelmDamage` | 路障挨打递增计数，到 `CONE_HELM_DROP_HITS` 就 `mBoard->ModDropConeHelm(this)` + `DropHelm()` + 240 帧拾取冷却，并打日志 `[PVZ-MOD] cone helm dropped after N hits` |
| `src/Lawn/Zombie.cpp ModTryPickupDroppedCone` | 每帧（在 `Zombie::Update` 里）找同行、无冷却、位置重叠的地面路障 → 恢复 `HELMTYPE_TRAFFIC_CONE`、按剩余血量比例折算 `mHelmHealth`、复原 `anim_cone`/`anim_hair` 外观、删掉地面物体，打日志 `[PVZ-MOD] zombie picked up dropped cone` |
| `src/Lawn/Board.cpp` `ModSpawnDroppedCone` / `ModDropConeHelm` | 在僵尸所在格生成 `GRIDITEM_DROPPED_CONE`（`mGridItemCounter` = 血量、`mModPickupDelay = 90` 帧） |
| `src/Lawn/Board.cpp ModDamageDroppedCone` | 扣地面路障血量，≤0 就 `GridItemDie()`，打日志 `[PVZ-MOD] dropped cone took N damage` / `destroyed by plants` |
| `src/Lawn/GridItem.cpp` | `Update()` 里递减 `mModPickupDelay`；`DrawGridItem()` 新增 `GRIDITEM_DROPPED_CONE` 分支，用 `IMAGE_REANIM_ZOMBIE_CONE1` 原地画一只路障 |
| `src/Lawn/Projectile.cpp CheckForCollision` | 直线弹丸（豌豆等）在找僵尸之前先查同格地面路障，命中就扣防具血量并消失（**不击退**，符合"防具被植物攻击"的设定） |

### 13.3 边界与已知简化

- 原版其它头盔（铁桶、铁门、橄榄球头盔…）保持原样，只有交通锥接入了新机制。
- 地面路障按"格子中心"摆放并原地绘制，不做物理散落；视觉上是"掉在那一格"。
- 捡起后血量按 `掉落时剩余 / 掉落上限` 比例折算回 3000 上限。
- 新字段不写进存档：老存档照常读取（字段归零），也避免影响原版存档格式。
- 调试钩子 `PVZ_MOD_TEST_CONE=1`：第 2 行自动种 3 株豌豆射手 + 一只路障僵尸 + 一只普通僵尸，第 3 行种 1 株豌豆射手 + 放一块地面路障，用于一次跑通"掉落 / 受击 / 拾取"三条链路。

### 13.4 验证记录（自动化冒烟）

一次运行内的关键日志序列：

```
[PVZ-MOD] cone helm dropped after 20 hits (zombie at x=525)
[PVZ-MOD] dropped cone took 20 damage (left 780)
...
[PVZ-MOD] zombie picked up dropped cone at grid x=6 (helm hp 2700)
[PVZ-MOD] cone helm dropped after 20 hits (zombie at x=431)
[PVZ-MOD] zombie picked up dropped cone at grid x=4 (helm hp 2625)
[PVZ-MOD] dropped cone destroyed by plants
```

说明：掉落 → 地面被豌豆打掉血 → 后续僵尸捡起并拿到 2700/2625 血的路障 → 地面路障被彻底打碎，四条链路全部跑通。

### 13.5 第二轮调整（2026-11-22 晚）

用户实测反馈两点，已改：

1. **捡起后血量"看起来恢复了"** → 之前掉落物血量和头盔剩余血量无关（掉出来就是满 800），捡起再按 800 折算回 3000，等于白赚。现在改为：**掉落物的血量 = 头颅剩余血量 × 800 / 3000**，捡起时再等比折算回 3000，全程守恒。
   - 实测日志：`cone dropped behind zombie: helm 2600/3000 -> item 693/800`，捡起后 `helm hp 1998/3000`（中途被豌豆又打掉两发）。
   - 顺带确认：**僵尸本体血量不会被重置**（头盔吸收伤害，本体全程 `body hp 270/270`），捡起前后一致。
2. **掉落位置** → 僵尸朝左走，"身后"是它的右侧。现在落点取 `僵尸当前 x + 30px`，再换算到所在格，视觉上就是掉在僵尸身后。
   - 实测日志：`cone helm dropped after 20 hits (zombie at x=546, body hp 270/270)` 之后紧跟 `cone dropped behind zombie: ... at grid x=6`。

现在整套行为：

- 头上路障 3000 血，挨打 20 次整块掉到**僵尸身后**那一格
- 地面路障血量 = 掉落时头盔剩余血量等比折算（最多 800），能被直线弹丸打掉，不击退
- 僵尸经过捡起后，戴上的路障血量 = 地面血量等比折算回 3000（不增不减），本体血量不变
- 掉落者自己 240 帧内不会立刻捡回

### 13.6 第三轮调整：植物会主动打地面上的防具（2026-11-22）

用户反馈："防具掉落后，植物没有主动攻击防具。"

原因：原版射手只要**本行前方没有僵尸就不开火**（`Plant::FindTargetAndFire` 里 `FindTargetZombie() == nullptr` 直接 return），所以地面上的防具即使摆在射程里也不会挨打——之前测试能看到它掉血，是因为那一行刚好有僵尸，豌豆在打到僵尸之前先撞上了防具。

改法（新增开关 `ModConfig::CONE_ATTRACTS_PLANTS`，默认 1）：

- `Plant::FindTargetAndFire()`：找不到僵尸时，如果本行前方存在"地面上的掉落防具"（`Board::ModHasDroppedConeAhead(theRow, mX)`），仍然继续走开火流程（射手会播放射击动作并发射子弹，子弹本身由碰撞逻辑去打防具）。
- `Board::ModHasDroppedConeAhead(int theRow, float theX)`：遍历 `mGridItems`，同行且 `mPosX > theX` 的 `GRIDITEM_DROPPED_CONE` 即视为前方目标。
- 弹丸仍按"更靠左的优先"判断：防具挡在僵尸前面才拦子弹，不会越过僵尸去打后面的防具。

开关设为 0 即恢复"只有僵尸才触发开火"的原版行为（防具仍然能被飞过的子弹打到，只是植物不会主动对着它开枪）。

## 14. 防具系统第二件：铁桶（2026-11-22）

铁桶僵尸（`ZOMBIE_PAIL`，`HelmType::HELMTYPE_PAIL`）复用路障那一套"防具掉落到地面"的机制，并额外加了一条：**掉在地上的铁桶被植物打中时会被撞退一段距离**。

### 14.1 数值（全部在 `src/ModConfig.h`）

| 常量 | 值 | 原版 | 说明 |
|---|---|---|---|
| `BUCKET_HELM_MAX_HEALTH` | 5000 | 1100 | 戴在僵尸头上的铁桶血量 |
| `BUCKET_HELM_DROP_HITS` | 30 | — | 挨打多少次后整块掉落（0 = 关闭） |
| `BUCKET_DROPPED_MAX_HEALTH` | 1500 | — | 掉落在地后铁桶自身血量（植物可打掉） |
| `BUCKET_DROPPED_KNOCKBACK` | 36.0 | — | 每次被植物打中向远离植物方向撞退的像素（0 = 不动） |

路障仍是：`CONE_HELM_MAX_HEALTH=3000` / `CONE_HELM_DROP_HITS=20` / `CONE_DROPPED_MAX_HEALTH=800` / 不会后退。

### 14.2 代码位置

- 防具实现从"只支持路障"泛化成通用防具，命名统一成 Armor：
  - `Board::ModSpawnDroppedArmor(gridX, gridY, health, pixelOffsetX, GridItemType)`
  - `Board::ModDropHelm(Zombie*)`（按头盔类型自动选路障 / 铁桶的血量与掉落物类型）
  - `Board::ModFindDroppedArmorAt()` / `Board::ModHasDroppedArmorAhead()` / `Board::ModDamageDroppedArmor()`
  - `Zombie::ModTryPickupDroppedArmor()`（没戴防具的僵尸路过即捡，路障和铁桶都能捡）
- `src/ConstEnums.h` 新增 `GRIDITEM_DROPPED_BUCKET = 14`（路障是 `GRIDITEM_DROPPED_CONE = 13`）。
- `src/Lawn/GridItem.h/.cpp` 新增 `float mModKnockbackX`（剩余撞退距离，故意不参与存档同步）；`GridItem::Update()` 里每帧最多移动 3 像素直到用完，并把 `mGridX` 同步成新的格子；`DrawGridItem()` 用 `IMAGE_REANIM_ZOMBIE_BUCKET1` 画地上的铁桶。
- `src/Lawn/Projectile.cpp` 的碰撞逻辑对两种掉落防具一视同仁：先判断"地面防具是不是比僵尸更靠左"，是则打防具。
- 调试钩子 `PVZ_MOD_TEST_CONE=1` 现在会同时布置：第 2 行 3 株豌豆射手 + 铁桶僵尸(x=940) + 路障僵尸(x=700) + 普通僵尸(x=860)；第 3 行 1 株豌豆射手 + 地上的路障(5,3) + 地上的铁桶(7,3)。

### 14.3 已知效果 / 边界

- 铁桶被连续射击时会一路被推向右侧，直到 760 像素处停住或被植物打空血量；
- 撞退只影响地面物体，不影响僵尸本体，也不会改变"谁更靠左先挨打"的判定；
- 因为 M10979 起的"植物也会主动打地面防具"逻辑（`CONE_ATTRACTS_PLANTS`）对铁桶同样生效，所以没僵尸时射手也会对着地上的铁桶打，正好能看出撞退效果；
- 连带现象：豌豆射手"每次攻击掉 25 阳光"对"打防具"同样触发，所以对着防具狂射会掉一地阳光币。

### 14.4 验证记录（`build\logs\r3cone\run11.err.txt`）

```
[PVZ-MOD] bucket helm dropped after 30 hits (zombie at x=238, body hp 270/270)
[PVZ-MOD] bucket dropped behind zombie: helm 4400/5000 -> item 1320/1500 at grid x=2
[PVZ-MOD] dropped armor took 20 damage (left 1300, knockback 36.0)
```

同时确认路障链路未受影响（`cone dropped behind zombie` / `zombie picked up dropped cone` 照旧）。


## 15. 阳光自动收集 + 第二批植物改动（2026-11-22）

### 15.1 数值表（全部在 `third_party/PvZ-Portable/src/ModConfig.h`）

| 常量 | 值 | 原版 | 说明 |
| --- | --- | --- | --- |
| `AUTO_COLLECT_SUN` | `1` | — | 阳光自动收集开关（`0` = 关闭，恢复手动点击） |
| `AUTO_COLLECT_SUN_DELAY` | `60` | — | 阳光出现后多少帧自动收走（60 帧 ≈ 1 秒） |
| `SNOWPEA_SUN_PER_ATTACK` | `25` | `0` | 寒冰射手每次攻击掉多少阳光（25 的倍数） |
| `REPEATER_SUN_PER_ATTACK` | `25` | `0` | 双发射手每次攻击掉多少阳光 |
| `WALLNUT_SUN_WHEN_EATEN` | `0` | `0` | 坚果墙被啃食时掉阳光（已关闭，恢复原版不掉阳光） |
| `CHERRYBOMB_SUN_ON_EXPLODE` | `125` | `0` | 樱桃炸弹爆炸掉多少阳光 |
| `POTATOMINE_SUN_ON_EXPLODE` | `75` | `0` | 土豆雷爆炸掉多少阳光 |
| `CHOMPER_SUN_PER_KILL` | `50` | `0` | 大嘴花吞掉一只僵尸掉多少阳光 |

所有"掉阳光"最终都走同一个入口，保证行为和向日葵产阳光一致（一枚币 25 阳光、`CoinMotion::COIN_MOTION_FROM_PLANT`、可被自动收集）。

### 15.2 代码位置

- `src/Lawn/Board.h/.cpp` 新增 `void Board::ModDropSunCoins(int theX, int theY, int theSunAmount)`：
  按 `theSunAmount / 25` 计算币数（至少 1 枚），在 `(theX + 5*i, theY)` 附近依次 `AddCoin(..., COIN_SUN, COIN_MOTION_FROM_PLANT)`，并打印 `[PVZ-MOD] dropped %d sun coin(s) (+%d sun) at (%d,%d)`。
- 阳光自动收集写在 `Board::Update()` 的 coin 更新循环里，紧跟 `aCoin->Update();` 之后：

  ```cpp
  if (ModConfig::AUTO_COLLECT_SUN > 0 && aCoin->IsSun() && !aCoin->mIsBeingCollected &&
      aCoin->mCoinAge >= ModConfig::AUTO_COLLECT_SUN_DELAY)
  {
      aCoin->MouseDown(static_cast<int>(aCoin->mPosX), static_cast<int>(aCoin->mPosY), 0);
  }
  ```

  直接复用 `Coin::MouseDown()`（内部 `PlayCollectSound(); Collect();`），等价于玩家点了一下，因此拾取音效、阳光飞向左上角、教学提示等原版行为都保持一致。
- `src/Lawn/Plant.cpp`：
  - `Plant::Fire()` 里原来只给豌豆射手掉阳光的代码改成按 `mSeedType` 分派：`SEED_PEASHOOTER / SEED_SNOWPEA / SEED_REPEATER` 分别取对应 ModConfig 常量，`GAMEMODE_INTRO`（片头动画板）不掉，避免过场下阳光雨；
  - 大嘴花进入 `STATE_CHOMPER_DIGESTING` 时掉 `CHOMPER_SUN_PER_KILL`；
  - `Plant::DoSpecial()` 的 `SEED_CHERRYBOMB` / `SEED_POTATOMINE` 分支在爆炸判定之后各掉一份阳光。
- `src/Lawn/Zombie.cpp` 的"被啃食掉阳光"块只对向日葵生效（原版 I,Zombie 模式 + 本改版的 `SUNFLOWER_SUN_WHEN_EATEN`）；坚果墙的 `WALLNUT_SUN_WHEN_EATEN` 已改为 `0`，普通关卡被啃不再掉阳光。

### 15.3 验证记录

启动自查（12 行 `[PVZ-MOD]`）：

```
[PVZ-MOD] auto collect sun = on (delay 60 frames)
[PVZ-MOD] sun per attack: snow pea 25, repeater 25
[PVZ-MOD] sun drops: wallnut eaten 25/stage, cherry bomb 125, potato mine 75, chomper 50/kill
```

实机（`build\logs\r3cone\run12.err.txt`，1-2 + 调试钩子）：

```
[PVZ-MOD] board created: level=2 mode=0 sun=200
[PVZ-MOD] peashooter attacked: spawned 1 sun coin(s) (+25 sun when collected)
...
[PVZ-MOD] auto collected sun coin #1   (一直到 #8，之后日志静默但收集仍在继续)
```

即"射手掉阳光 + 自动收集"链路已验证；樱桃炸弹 / 土豆雷 / 大嘴花 / 坚果墙四条新路径因为 1-2 的种子栏只有豌豆射手和向日葵两张卡，尚未在实机点出来，代码路径与已验证的 `ModDropSunCoins` 完全一致，等后续批次实机确认。

### 15.4 边界与已知现象

- 自动收集只作用于**阳光**（`Coin::IsSun()` 为真），金币 / 银币仍要手动点；
- 自动收集走的是 `MouseDown`，所以如果玩家同时也在点同一枚阳光，后到的那一下会因为没有 `mIsBeingCollected` 保护而自然忽略（原版逻辑已处理）；
- 豌豆射手打地面上的防具（§14）同样会触发"每次攻击掉阳光"，对着防具连射会掉一地阳光币，目前认为属于可接受的"玩家收益"现象，先保留。

## 16. 第二批植物改动（2026-11-22 晚）

### 16.1 已实现并自测通过的条目

| 植物 | 改动 | 关键常量（`src/ModConfig.h`） | 自测日志 |
|---|---|---|---|
| 高坚果 | 血量 8000 → 16000 | `TALLNUT_PLANT_HEALTH` | `test tallnut health=16000 max=16000` |
| 火炬树桩 | 血量 300 → 600 | `TORCHWOOD_PLANT_HEALTH` | 同上（启动日志） |
| 坚果 / 高坚果 / 火炬 | **累计被啃伤害到阈值**后，对同排 100px 内的僵尸造成范围伤害（先扣头盔再扣本体） | `WALLNUT_REFLECT_THRESHOLD=100` / `WALLNUT_REFLECT_AREA_DAMAGE=50`；`TALLNUT_...=100/80`；`TORCHWOOD_...=60/40`；`REFLECT_AREA_RADIUS=100` | `wallnut area reflect: 1 nearby zombie(s) took 50 damage` |
| 花盆 | 花盆上的植物每 30 帧回 5 血 | `FLOWERPOT_REGEN_PERIOD`、`FLOWERPOT_REGEN_AMOUNT` | `flowerpot regen: plant health now 150/300 → 300/300` |
| 海蘑菇 | 每次攻击回血（白天蘑菇在睡眠，需咖啡豆或夜晚；测试里手动唤醒） | `SEASHROOM_HEAL_PER_SHOT=25` | `seashroom healed 50 -> 75/300` |
| 杨桃 | 每次攻击掉阳光 | `STARFRUIT_SUN_PER_ATTACK=25` | `starfruit attacked: dropping 25 sun` |
| 大蒜 | 被啃时让僵尸换行 + 减速 | `GARLIC_CHILL_FRAMES=600` | `garlic chilled zombie (row 3)` |
| 路灯花 | 种下立刻卸掉全屏僵尸防具并冻结 | — | `plantern stripped 3 armor(s) and froze all zombies` |
| 冰菇 | 冻结全屏僵尸 + 地上防具（延长可捡起延迟） | — | `iceshroom froze N dropped armor(s)` |
| 仙人掌 | 尖刺穿过地面防具和僵尸继续飞（同一目标只结算一次） | `CACTUS_PIERCE=1` | `dropped armor took 20` 与 `cactus spike pierced a zombie` 交替 |
| 地刺 / 地刺王 | 持续对同一格地面防具造成伤害（不击退） | `SPIKEWEED_ARMOR_DAMAGE=40` | `dropped armor took 40 damage` |
| 土豆雷 | 种下立即就绪；3×3 爆炸；右键花 50 阳光手动引爆 | `POTATOMINE_INSTANT_ARM`、`POTATOMINE_BLAST_RADIUS=115`、`POTATOMINE_MANUAL_COST=50` | `dropped 3 sun coin(s) (+75 sun) at (140,120)`（踩雷即炸） |
| 金盏花 | 种下清空全屏地面防具，按血量与数量给金币 | `MARIGOLD_STRIP_ARMOR=1` | `marigold stripped 3 armor(s) (1200 hp) -> 5 gold coin(s)` |
| 磁力菇 | 每 300 帧吸走一个铁桶头盔，消化 240 帧后掉金币 | `MAGNET_ABSORB_INTERVAL=300`、`MAGNET_ABSORB_COIN=25` | `magnet-shroom absorbed a metal helmet` → `digested a helmet -> gold coin` |
| 大喷菇 | 攻击距离改为一整行（右侧全屏），仍只打本行；群攻时同时伤害该行地面防具（铁桶会被击退） | `FUMESHROOM_FULL_ROW=1`、`FUMESHROOM_ARMOR_DAMAGE=40` | 见 16.3 |
| 全局僵尸数量/血量 | 设置面板滑条：数量 100%~1000%（默认 500%）、血量 100%~1000%（默认 200%），均只影响新开的关卡 | `LawnApp::mZombieCountMultiplier`、`mZombieHealthMultiplier`（注册表持久化） | 无 |

### 16.2 实现方式（约定）

- 所有数值集中在 `src/ModConfig.h`，改完必须 touch 全部源码时间戳再重编（CMake 对头文件依赖跟踪不可靠）。
- 新增的运行时字段（`Plant::mModMarigoldDone` / `mModMagnetTimer` / `mModMagnetDigest` 等）一律**不写入存档**，保持旧存档兼容。
- 新增日志统一以 `[PVZ-MOD]` 前缀打到 stderr，便于自动化自测与玩家问题定位。

### 16.3 自测方法（开发用环境变量）

```powershell
$env:PVZ_MOD_WINDOWED='1'; $env:PVZ_MOD_TESTLEVEL='2'; $env:PVZ_MOD_TESTSUN='3000'
$env:PVZ_MOD_TEST_WAVE2='1'    # 第二批第 1~2 波
$env:PVZ_MOD_TEST_BATCH3='1'   # 土豆雷 / 金盏花 / 磁力菇 / 大喷菇
$env:PVZ_MOD_TEST_ICE='1'      # 冰菇冻结防具
$env:PVZ_MOD_TEST_CONE='1'     # 路障 / 铁桶掉落链路
```

用真实鼠标点击进入关卡（窗口化 816×639 时客户区正好 800×600：标题 `(400,570)`、冒险模式 `(715,125)`），
再用 `PrintWindow(hwnd, hdc, 2)` 截图；日志在进程 stderr 里。细节见 §9、§10。

### 16.4 已知未完成

- 大喷菇打地面防具的日志待补一次带僵尸的布置验证。
- 土豆雷"手动引爆"路径未在实机点到（需要右键点击已就绪的土豆雷）。
- 剩余约 14 项植物改动尚未实现（成长/形态、投手、防具互动、特殊四组）。

## 17. 第三批植物改动：阳光菇 / 小喷菇 / 胆小菇 / 双发射手（2026-11-22 深夜）

> 全部数值都在 `third_party/PvZ-Portable/src/ModConfig.h`，置 0 即恢复原版行为。

| 植物 | 改动 | 关键常量 | 自测日志 |
| --- | --- | --- | --- |
| 阳光菇 | 可以叠种在已有植物上：种下立刻给 25 阳光并消失（不占格） | `SUNSHROOM_OVERLAP=1`、`SUNSHROOM_SUN_ON_PLANT=25` | `sun-shroom stacked on another plant: gave 25 sun and disappeared` |
| 阳光菇（单独种植） | 3600 帧后长大，再过 300 帧给 3 枚大阳光（每个 50）后消失 | `SUNSHROOM_GROW_FRAMES=3600`、`SUNSHROOM_GROWN_SUN_COUNT=3` | `sun-shroom grew up` / `grown sun-shroom gave 3 big sun(s) and disappeared` |
| 小喷菇 | 3600 帧后"长大"，之后每次射击一次吐 3 发孢子在原弹道上下方 | `PUFFSHROOM_GROW_FRAMES=3600`、`PUFFSHROOM_GROWN_BURST=3` | `puff-shroom grew up: burst = 3` |
| 胆小菇 | ①附近（170px 内）没有僵尸时攻速加快；②僵尸靠近（150px 内）时每 300 帧掉 25 阳光；③被铲除/被吃死亡时掉 25 阳光 | `SCAREDY_FAR_EXTRA_TICK=1`、`SCAREDY_FEAR_SUN_INTERVAL=300`、`SCAREDY_SUN_ON_DEATH=25` | `scaredy-shroom is scared: dropped 25 sun` / `scaredy-shroom dies: dropped 25 sun` |
| 双发射手（单独种植） | 攻速加倍（每帧多走 1 点发射倒计时） | `REPEATER_ALONE_EXTRA_TICK=1` | 通过豌豆密度观察 |
| 双发射手（种在豌豆射手上） | 变为"**精确双发射手**"：子弹无视路障/铁桶，直接扣僵尸**本体**血量（防具血量不减） | `REPEATER_PRECISE=1` | `precise repeater fired (peashooter stack)` / `precise shot hit zombie body (helm hp 2980/3000, body hp 250)` |
| 双发射手（种在三线射手以上） | 变为"**三线连射双发**"：一次攻击连续射出 3 枚跟踪精确弹，攻击间隔 150 帧（与豌豆射手一致） | `REPEATER_PRECISE=1`、`REPEATER_THREE_BURST=3`、`REPEATER_THREE_INTERVAL=90` | `merged repeater threepeater burst: 3 homing precise` |

### 17.1 实现要点

- 叠种判定改在 `Board::AddPlant()` 里做：新建植物后遍历 `mPlants`，同格存在其它植物就置 `aPlant->mModOverlapPlanted = true`（早先在 `Plant::UpdateAbilities()` 里用 `GetPlantsOnLawn().mNormalPlant != this` 判定不成立，因为 `mNormalPlant` 会被新植物自己覆盖）。
- 双发射手叠种同理：`Board::AddPlant()` 里检查同格是否有 `SEED_PEASHOOTER` → `aPlant->mModPeaStacked = true`。
- 新增运行时字段（均**不进存档同步**，旧存档可读）：`Plant::mModFearSunTimer`、`Plant::mModOverlapPlanted`、`Plant::mModPeaStacked`。
- 三线补射在 `Plant::Fire()` 的通用 `AddProjectile` 之后追加上下行各一颗，沿用同一 `mDamageRangeFlags`。

### 17.2 自测（环境变量）

```
PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_BATCH4=1
PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_REPEATER=1
```

- `build\logs\r3batch4\run2.err.txt`：`sun-shroom stacked on another plant: gave 25 sun and disappeared`、`sun-shroom grew up`、`grown sun-shroom gave 3 big sun(s) and disappeared`、`puff-shroom grew up: burst = 3`、`scaredy-shroom is scared: dropped 25 sun`（多次）、`scaredy-shroom dies: dropped 25 sun` —— 全部命中。
- `build\logs\r3rep\run1.err.txt`：`test repeater setup done` + `stacked repeater fired into row 0` / `row 2` 交替出现，截图 `c1.png` 可见三行豌豆同时飞行。

### 17.3 已知简化

- 小喷菇"变大喷菇"只做了数值增强（多发孢子），没有替换成 `FUMESHROOM` 的贴图与群攻逻辑。
- 阳光菇的"长大"没有换贴图。
- 双发射手叠种没有额外的"三线"美术表现。

## 18. 第三批植物改动（下）：寒冰溅射 / 投手打防具 / 炸弹·辣椒烧防具（2026-11-22 深夜）

> 数值都在 `third_party/PvZ-Portable/src/ModConfig.h`，置 0 恢复原版。

| 植物 | 改动 | 关键常量 | 自测日志 |
| --- | --- | --- | --- |
| 寒冰射手 | 命中后对周围 3×3（`--row..++row`）内其它僵尸额外造成 10 伤害并减速；被命中的僵尸短暂冰冻，溅射范围内的掉落防具也被冰封 200 帧 | `SNOWPEA_SPLASH_RADIUS=58`、`SNOWPEA_SPLASH_DAMAGE=10`、`SNOWPEA_SPLASH_FREEZE=1`、`SNOWPEA_FREEZE_FRAMES=200`、`SNOWPEA_LAUNCH_RATE=170` | `snow pea splash hit 3 nearby zombie(s) for 10 damage` / `freeze spread to N dropped armor(s)` |
| 西瓜投手 / 冰瓜 | 命中时把僵尸的路障/铁桶**打掉**（掉在地上的防具是已有的可拾取物体） | `MELON_KNOCKS_HELM=1` | `melon knocked the helmet off (row 1)` |
| 玉米投手 | 玉米粒/黄油命中时给僵尸施加减速（黄油 buff 的简化实现） | `CORN_BUTTER_SLOW=1` | `butter slowed the zombie (row 2)` |
| 樱桃炸弹 | 爆炸时把 5×5 范围内的地面防具向右侧"炸飞"（沿用电车防具的击退通道，逐帧 3px 移动、撞到僵尸会停下） | `CHERRYBOMB_BLAST_ARMOR=1`、`CHERRYBOMB_ARMOR_KNOCKBACK=400` | `cherry bomb blasted 3 armor(s)` |
| 火爆辣椒 | 烧掉整列（同行）的地面防具，造成 600 点伤害（能直接烧掉路障/铁桶） | `JALAPENO_BURN_ARMOR_DAMAGE=600` | `jalapeno burned 1 armor(s) for 600 damage` |

### 18.1 实现要点

- 寒冰溅射放在 `Projectile::DoImpact()` 的伤害结算之后，遍历 `mBoard->mZombies`，按"行差 ≤ 1 且水平距离 ≤ 58px"筛选，再 `TakeDamage(10)` + `ApplyChill(false)`；被直接命中的目标额外 `HitIceTrap(SNOWPEA_FREEZE_FRAMES)`，冰冻时间固定 200 帧（原版 300~600 帧）。
- 冰冻扩散到掉落防具：新增 `Board::ModFreezeDroppedArmor()`，寒冰命中后把落点横向 `SNOWPEA_SPLASH_RADIUS`、上下各 1 行内的路障/铁桶的 `mModPickupDelay` 延长到至少 200 帧；冰菇 `IceZombies()` 同样把全屏掉落防具延长到至少 300 帧。`GridItem::Draw` 在 `mModPickupDelay > 90` 时叠一层 `IMAGE_ICETRAP` 冰层，被冰封期间僵尸不能捡起。
- 西瓜打掉头盔放在 `Projectile::DoImpact()` **开头**（而不是僵尸命中分支里）：因为投掷类弹丸落地爆开时 `DoImpact` 的 `theZombie` 可能为空，必须按弹丸落点 `mPosX` 去找附近僵尸；命中后调用已有的 `Board::ModDropHelm()` + `Zombie::DropHelm()`，所以打掉的头盔会掉到地上可被其它僵尸捡起。
- 樱桃炸弹的"炸飞"复用了铁桶防具的 `GridItem::mModKnockbackX` 通道（`GridItem::Update()` 里每帧最多移动 3px、碰到右边界 760 停下并更新 `mGridX`）；击退到僵尸身边时，由已有的弹丸碰撞逻辑让僵尸受击/停下。
- 火爆辣椒直接调用 `Board::ModDamageDroppedArmor()`，因此会自动带上"铁桶被击退 36px"的效果。

### 18.2 自测

```
PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_BATCH6=1
```

`build\logs\r3batch6\run3.err.txt`：

```
[PVZ-MOD] test batch6 setup done
[PVZ-MOD] cherry bomb blasted 3 armor(s)
[PVZ-MOD] jalapeno burned 1 armor(s) for 600 damage
[PVZ-MOD] melon knocked the helmet off (row 1)
[PVZ-MOD] snow pea splash hit 3 nearby zombie(s) for 10 damage
[PVZ-MOD] butter slowed the zombie (row 2)
```

### 18.3 已知简化

- 寒冰溅射的"命中后冻结"用的是 `HitIceTrap()`（短暂冰冻），不是完整的冰冻动画时长控制。
- 玉米投手没有真的生成"黄油命中即定身"的黄油 projectile，只是把命中判定换成减速。
- 樱桃炸弹炸飞的防具只向右移动，不做抛物线；"防具撞僵尸停下并造成伤害"目前依赖僵尸主动撞上被击退的防具。

## 19. 第四批植物改动：大嘴花 / 土豆雷炸防具 / 卷心菜投手（2026-11-22 深夜）

### 19.1 数值与开关（`src/ModConfig.h`，全部 0 = 关闭）

| 常量 | 默认 | 含义 |
| --- | --- | --- |
| `CHOMPER_EAT_ARMOR_DIES` | 1 | 大嘴花吃掉戴防具的僵尸后自己死亡（防具掉在原地） |
| `CHOMPER_NO_DIGEST` | 1 | 大嘴花不再消化等待（吞完立刻可再次攻击；吃戴甲僵尸时直接死亡） |
| `POTATOMINE_ARMOR_BLAST` | 1 | 土豆雷爆炸时伤害 3x3 内地面防具 |
| `POTATOMINE_ARMOR_DAMAGE` | 500 | 对地面防具的伤害 |
| `CABBAGE_KNOCKS_HELM` | 1 | 卷心菜命中即击落路障/铁桶 |
| `CABBAGEPULT_THROW_LIMIT` | 5 | 卷心菜投手累计投掷次数上限，达到后死亡 |
| `CABBAGEPULT_BIG_COST` | 100 | 右键投大卷心菜消耗的阳光 |
| `CABBAGEPULT_BIG_DAMAGE` | 400 | 大卷心菜的伤害 |

### 19.2 实现位置

- 大嘴花：`Lawn/Plant.cpp` 的 `STATE_CHOMPER_BITING` 结算分支里，咬之前检测 `aZombie->mHelmType != HELMTYPE_NONE` → `mBoard->ModDropHelm(aZombie)`（防具掉在原地）并 `mModChomperAteArmor = true`；进入 `STATE_CHOMPER_BITING_GOT_ONE` 后按 `CHOMPER_NO_DIGEST` 缩短倒计时，且若吃过戴甲僵尸则 `Die()`。
- 土豆雷：`Lawn/Plant.cpp` 的 `DoSpecial()` 土豆雷分支，爆炸后遍历 `mBoard->mGridItems`，`|gridX - mPlantCol| <= 1 && |gridY - mRow| <= 1` 的地面防具 `ModDamageDroppedArmor(..., 500)`。
- 卷心菜投手：`Lawn/Plant.cpp` 的 `Fire()` 里投掷前 `++mModThrowCount`，达到上限就 `Die()`；`Plant::MouseDown()` 右键分支调 `Board::ModFireBigCabbage()`（扣 100 阳光、生成 `PROJECTILE_CABBAGE` 并把 `mModDamageOverride` 设成 400、植物立刻死亡）。
- 击落头盔：`Lawn/Projectile.cpp` 的 `DoImpact()`，`PROJECTILE_CABBAGE` + `CABBAGE_KNOCKS_HELM` 时按落点找同行 70px 内有头盔僵尸 → `ModDropHelm + DropHelm(9U)`。
- 弹丸伤害覆盖：`Projectile.h` 新增 `int32_t mModDamageOverride = 0;`，`DoImpact()` 里用 `aModDamage` 替代 `GetProjectileDef().mDamage`。

### 19.3 自测（`build\logs\r3batch7\`，`PVZ_MOD_TEST_BATCH7=1`）

```
[PVZ-MOD] test batch7 setup done
[PVZ-MOD] chomper sees zombie x=200 helm=1
[PVZ-MOD] chomper ate an armored zombie and dies (armor dropped)
[PVZ-MOD] potato mine blasted 1 armor(s)
[PVZ-MOD] cabbage knocked the helmet off (row 2)
[PVZ-MOD] cabbage-pult reached throw limit (5) and dies
```

大卷心菜用 `PVZ_MOD_TEST_BIGCABBAGE=1`（第 200 帧触发一次）验证：

```
[PVZ-MOD] test big cabbage trigger
[PVZ-MOD] big cabbage thrown: -100 sun, damage 400 (plant dies)
```

### 19.4 已知简化

- 大嘴花吃掉戴甲僵尸时，防具是"掉落在僵尸身后"的普通地面防具，没有做额外的飞散。
- 卷心菜投手的投掷上限是计数式的，达到后直接死亡，没有做"逐渐枯萎"的动画。
- 大卷心菜复用普通卷心菜的弹道与美术，只是伤害覆盖为 400。

## 20. 三线射手：三颗全向追踪豌豆（2026-11-23 凌晨）

### 20.1 数值与开关（`src/ModConfig.h`，全部 0 = 关闭）

| 常量 | 默认 | 含义 |
| --- | --- | --- |
| `THREEPEATER_HOMING` | 1 | 1 = 三颗豌豆改为全向追踪（原版是上/平/下三条斜线，命中即消失） |
| `THREEPEATER_PREFER_NO_ARMOR` | 1 | 1 = 优先挑没戴路障/铁桶的僵尸当目标 |
| `THREEPEATER_HOMING_SPEED` | 3.3 | 追踪豌豆速度（像素/帧），与原版直线豌豆同速 |

### 20.2 实现位置

- `Lawn/Plant.cpp` 的 `Fire()` 三线射手分支：不再设 `MOTION_THREEPEATER` 的 `mVelY`，改为
  `mMotionType = MOTION_HOMING`、`mModRehome = true`、`mModHomingSpeed = 3.3f`，
  并调用新增的 `Plant::FindHomingTarget(theRow, damageRangeFlags)` 选目标后写 `mTargetZombieID`。
- `Plant::FindHomingTarget()`（`Plant.cpp`，`FindTargetZombie` 之前）：遍历 `mBoard->mZombies`，
  跳过 `mDead`/无头/打不到/在植物左边的僵尸，用打分选目标：
  `score = (戴防具 ? 4 : 0) + |僵尸行 - 豌豆行| + 水平距离 * 0.002`，取分数最小者。
  这样三颗豌豆会自然散开（各自优先打自己那一路附近的无甲僵尸），而不是全部集火最近的一只。
- `Lawn/Projectile.h` 新增 `bool mModRehome`、`float mModHomingSpeed`；
  `Lawn/Projectile.cpp` 的 `UpdateNormalMotion()` 里 homing 分支：
  - 目标死亡/失效且 `mModRehome` 时，重新在 `mBoard->mZombies` 里挑最近的僵尸（戴防具的 +2000 距离惩罚），
    更新 `mTargetZombieID`，所以豌豆会一直追到打完为止；
  - 速度用 `mModHomingSpeed`（0 = 原版 2.0 像素/帧）。
- `Lawn/Projectile.cpp` 的 `CheckForCollision()` homing 分支里加了命中日志 `homing pea hit zombie (row %d, x %.0f)`（仅 `mModRehome` 的豌豆打印）。

### 20.3 自测（`build\logs\r3homing\`，`PVZ_MOD_TEST_THREEPEATER=1`）

测试场景：第 1 行三线射手(1,1)；第 1 行放一只**很近的铁桶僵尸**（x=300，用来验证"优先无甲"会被跳过）；
第 0/3/4 行放普通僵尸（x=560/520/640）。

```
[PVZ-MOD] threepeater homing = on (prefer no armor = on, speed 3.3 px/frame)
[PVZ-MOD] test threepeater setup done
[PVZ-MOD] homing pea targeted zombie (row 3, x 513, helm 0)
[PVZ-MOD] homing pea targeted zombie (row 0, x 554, helm 0)
[PVZ-MOD] homing pea hit zombie (row 3, x 499)
[PVZ-MOD] homing pea hit zombie (row 0, x 512)
```

统计（`run4.err.txt`，约 10 秒战斗）：目标选择 12 次，其中第 3 行 6 次、第 0 行 6 次；
**命中戴防具僵尸 0 次**（优先无甲生效）；命中 10 次。
截图 `docs/evidence/pvz-mod-threepeater-homing.png`：两颗豌豆分别朝右上/右下拐弯飞向不同行的僵尸，
旁边那只铁桶僵尸被忽略。

### 20.4 已知简化

- 追踪豌豆只认 `mTargetZombieID` 那一只，不做"飞行途中被更近的僵尸挡住就改目标"（只有目标死亡才重新索敌）。
- "优先无甲"是全局优先级：全场只要有没戴头盔的僵尸，三线射手就不会去打戴头盔的，哪怕近处就有戴头盔的僵尸（这是用户明确要求的行为）。
- 三颗豌豆的速度与普通豌豆一致，没有做加速/拖尾特效。

## 21. 阳光菇 / 小喷菇长大换形态（2026-11-23 凌晨）

原版只有阳光菇有"大形态"美术（`anim_bigsleep` / `anim_bigidle` / `anim_grow`），小喷菇没有；这一批让两只蘑菇长大后"看起来真的长大了"。

### 21.1 行为

| 植物 | 改动 | 常量（`src/ModConfig.h`） |
| --- | --- | --- |
| 阳光菇 | 生长 3600 帧后触发原版长大动画，换原版大贴图；再存活 3600 帧后掉 3 个 50 阳光并消失 | `SUNSHROOM_GROW_FRAMES=3600`、`SUNSHROOM_VANILLA_GROW=1`、`SUNSHROOM_GROWN_SUN_COUNT=3`、`SUNSHROOM_GROWN_LINGER=3600` |
| 小喷菇 | 生长 3600 帧后整体放大 1.35 倍（原版无大形态美术）；长大后每次射击 3 发 | `PUFFSHROOM_GROW_FRAMES=3600`、`PUFFSHROOM_GROWN_SCALE=1.35f`、`PUFFSHROOM_GROWN_BURST=3` |

### 21.2 实现位置

- 阳光菇：`src/Lawn/Plant.cpp` 的 `Plant::UpdateAbilities()` 长大分支里先 `SetSleeping(false)`，再把 `mStateCountdown` 置 0，交给原版 `Plant::UpdateSunShroom()` 播 `anim_grow` → `anim_bigidle`。
  关键点：夜间关的蘑菇默认 `mIsAsleep = true`，`Plant::Update()` 会提前 `return`，原版 `UpdateSunShroom()` 根本不执行，必须先把植物唤醒。
- 小喷菇：`src/Lawn/Plant.cpp` 的 `Plant::UpdateReanim()` 里算完 `aScaleX/aScaleY` 后，若 `mSeedType == SEED_PUFFSHROOM && mModGrown` 则乘 `PUFFSHROOM_GROWN_SCALE`。
  关键点：该函数结尾无条件执行 `aBodyReanim->OverrideScale(aScaleX, aScaleY)`，任何在别处设置的 `Reanimation::OverrideScale` 都会在下一帧被覆盖回 1.0，所以缩放必须写进这条计算链。

### 21.3 自测

`PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_BATCH4=1`，运行约 70 秒并逐帧截客户区（`build/f50/shoot3.py`），日志：

```
[PVZ-MOD] puff-shroom grew up: burst = 3, visual scale -> 1.35
[PVZ-MOD] sun-shroom visual state -> big (anim_bigidle)
[PVZ-MOD] grown sun-shroom gave 3 big sun(s) and disappeared
[PVZ-MOD] sun-shroom stacked on another plant: gave 25 sun and disappeared
```

按像素包围盒量测（`build/f50/measure2.py`）：

| 植物 | 长大前 | 长大后 |
| --- | --- | --- |
| 阳光菇（1 行 1 列） | 49×48 | 72×76（原版大贴图） |
| 小喷菇（2 行 1 列） | 51×28 | 68×38（1.35 倍缩放） |

对比证据：`docs/evidence/portable-mod-grow-sprites.png`（左：长大前；右：长大后）。

### 21.4 已知简化

- 小喷菇是**等比放大**，不是独立美术：贴图细节、阴影都按原尺寸绘制，放大后阴影略小于身体。
- 阳光菇长大后的"掉 3 个大阳光再消失"是本改版行为（原版大阳光菇会一直留在场上产阳光）。

## 22. 胆小菇完整恐惧形态（2026-11-23）

原版胆小菇已经有"僵尸靠近就缩起来"的状态机（`anim_scared` → `anim_scaredidle` → `anim_grow`），但本改版之前的三条胆小菇改动（远距攻速、恐惧掉阳光、死亡掉阳光）都是按"植物自己算距离"独立判断，跟状态机没联动：会出现"没缩起来却在掉阳光""缩起来了但计时器还在跑"之类的错位。这一节把它们接到同一个恐惧形态状态机上。

### 22.1 行为

| 场景 | 行为 | 常量（`src/ModConfig.h`） |
| --- | --- | --- |
| 僵尸进入恐惧范围（本体行 ±1 行、以 `(mX, mY + 20)` 为圆心 120 px 的圆，原版判定） | 播放 `anim_scared` → 缩成 `anim_scaredidle`，**停止射击**；缩起瞬间掉 1 个 25 阳光硬币 | `SCAREDY_FEAR_FORM=1`、`SCAREDY_FEAR_SUN_INTERVAL=300` |
| 缩着期间 | 每 300 帧再掉 1 个 25 阳光硬币（日志 `scaredy-shroom is scared: dropped 25 sun`） | `SCAREDY_FEAR_SUN_INTERVAL=300` |
| 僵尸离开恐惧范围 | 播放 `anim_grow` 站起来，恢复射击（日志 `scaredy-shroom stood up: back to firing`） | — |
| 站立 + 目标距离 > 170 px | 攻速加快（每帧多减 1 点发射计数；缩起时不再生效） | `SCAREDY_FAR_EXTRA_TICK=1` |
| 死亡 / 被铲 | 掉 25 阳光 | `SCAREDY_SUN_ON_DEATH=25` |

### 22.2 实现位置

- `src/Lawn/Plant.cpp` 的 `Plant::UpdateScaredyShroom()`：在原版状态机末尾加了一段改版逻辑，用 `mModFearDucking` 记录"上一帧是否缩着"，只在**状态真正切换**时打日志并掉第一枚硬币，缩着期间再按 `SCAREDY_FEAR_SUN_INTERVAL` 计时掉硬币。
- `src/Lawn/Plant.cpp` 的 `Plant::UpdateAbilities()`：删掉旧的"按 `FindTargetZombie` 距离 < 150 px 掉阳光"那段（避免和状态机重复产阳光）。
- `src/Lawn/Plant.cpp` 的 `Plant::UpdateShooter()`：远距加速加 `mState == PlantState::STATE_READY` 条件，缩起时不再攒发射计数。
- `src/Lawn/Plant.h`：新增 `bool mModFearDucking = false;`（不同步存档）。
- 关键点：恐惧判定完全复用原版（`aDiffY` ±1 行 + `GetCircleRectOverlap(mX, mY + 20, 120, rect)`），所以"缩起"和"掉阳光"用的永远是同一套范围，不会错位。

### 22.3 自测

`PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_BATCH5=1`，逐帧截客户区约 30 秒（`build/f51/shoot5.py`）。钩子布置：第 1 行胆小菇 + 第 2 行僵尸（400 px 外走来，靠近 → 缩起 → 走过去 → 站起）；第 3 行胆小菇 + 同排僵尸（从 900 px 走来）。

```
[PVZ-MOD] test batch5 setup done
[PVZ-MOD] scaredy-shroom ducked: zombie is near, stops shooting
[PVZ-MOD] dropped 1 sun coin(s) (+25 sun) at (120,380)
[PVZ-MOD] scaredy-shroom is scared: dropped 25 sun
...
[PVZ-MOD] scaredy-shroom stood up: back to firing
[PVZ-MOD] scaredy-shroom stood up: back to firing
```

对比证据：`docs/evidence/portable-mod-scaredy-fear-form.png`（左：站立射击；中：恐惧缩起；右：站起恢复）。

### 22.4 已知简化

- 掉的是**阳光硬币**（要玩家点，或被自动收集吃掉），不是直接加阳光账户。
- 缩起只是"停火 + 掉阳光"，没有做"缩起时更容易被啃"之类的额外惩罚。
- 站起来后 `mLaunchCounter` 从原版给的满值开始，所以站起瞬间不会立刻开火。

## 23. 窝瓜砸完变回种子卡（砸罐子式）

> **状态说明（2026-11-23 更新）**：本节描述的"砸完把卡恢复可用"已改为**默认关闭**（`SQUASH_RETURN_CARD = 0`），
> 现在的默认行为改成了第 25 节的"空闲超时原地掉一张免费窝瓜卡"。本节实现保留在代码里，改常量即可重新启用。

### 23.1 行为

| 行为 | 原版 | 改版 |
| --- | --- | --- |
| 砸完之后的窝瓜 | 直接消失，卡牌按种植冷却（3000 帧）慢慢转好 | **砸完瞬间，卡牌原地变回可用状态**（就像砸罐子里种子包刚掉进卡槽那样），不进入冷却、不返还阳光 |
| 部署期间（还没砸） | 卡牌处于种植冷却（灰） | 同原版：拍下去就进冷却（灰），砸完才回卡 |

补充：如果卡槽里有两张以上窝瓜（含模仿者窝瓜），回的是卡槽里找到的第一张相符的卡；部署中被铲掉不会回卡（铲除走的是"植物消失"，不是砸击）。

2026-11-26 调整：窝瓜种子卡的基础种植冷却从原版 3000ms 缩短为 `SQUASH_REFRESH_TIME = 2000`ms。

### 23.2 实现位置

- `src/ModConfig.h`：`SQUASH_RETURN_CARD = 1`、`SQUASH_CARD_INSTANT = 1`（砸罐子式立即恢复）、`SQUASH_CARD_COOLDOWN = 600`（仅当 `SQUASH_CARD_INSTANT = 0` 时使用）。
- `src/Lawn/Board.cpp` 的 `void Board::ModReturnSquashCard()`：遍历 `mSeedBank->mNumPackets`，找到 `mPacketType == SEED_SQUASH`（或模仿者窝瓜）那张卡；`SQUASH_CARD_INSTANT > 0` 时设 `mActive = true; mRefreshing = false; mRefreshCounter = 0; mRefreshTime = 0; mTimesUsed = 0;`，否则退回"进冷却"分支。
- `src/Lawn/Plant.cpp` 两个消失点前调用：①窝瓜落水（`PlaySample(SOUND_ZOMBIESPLASH)` 之后的 `Die()`）；②`STATE_SQUASH_DONE_FALLING` 且 `mStateCountdown == 0` 的 `Die()`。

### 23.3 自测

`build/f52/shoot_squash.py`（`PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_SQUASH=1`）。测试钩子把卡槽最后一张卡换成窝瓜并让它进入冷却，模拟"已经种下去、正在冷却"的状态：

```
[PVZ-MOD] test squash setup done
[PVZ-MOD] squash test: packet #2 of 2 -> squash (cooling, refresh time 3000)
[PVZ-MOD] squash packet found: active 0, refreshing 1, refresh time 3000
[PVZ-MOD] squash smashed: seed card returned instantly (vasebreaker style)
```

画面量测：卡槽第 2 张卡的亮度 s036–s134 稳定在 51（灰卡=冷却），s136 跳到 203（恢复彩色）；同一帧窝瓜与僵尸都从场上消失。

对比证据：`docs/evidence/portable-mod-squash-return-card.png`（左、中：刚种下时的灰卡；右：砸完瞬间恢复可用）。

### 23.4 已知简化

- 只"恢复卡牌可用"，没有做砸罐子里的卡包飞入动画与音效。
- 不返还阳光（卡回来但这次种植的阳光不回）。
- 模仿者窝瓜只按"卡槽里能找到的窝瓜卡"回，不会额外生成新卡。

## 24. 睡莲：僵尸碰到就同归于尽

### 24.1 行为

| 行为 | 原版 | 改版 |
| --- | --- | --- |
| 僵尸走到睡莲所在格 | 直接踩过去（睡莲只是水面种植平台，不掉血、不影响僵尸） | **睡莲与僵尸同归于尽**：睡莲消失、僵尸落水死亡（有落水水花与浮头动画） |

判定：僵尸与睡莲同一行，且水平中心距 ≤ `LILYPAD_SUICIDE_RANGE`（默认 42 px，约半格）即触发；已经死亡/正在死亡的僵尸不触发。

### 24.2 实现位置

- `src/ModConfig.h`：`LILYPAD_SUICIDE = 1`、`LILYPAD_SUICIDE_RANGE = 42`。
- `src/Lawn/Plant.cpp` 的 `void Plant::UpdateLilypad()`（原版只把 `STATE_LILYPAD_INVULNERABLE` 转成 `STATE_NOTREADY`）：在其后追加遍历 `mBoard->mZombies`，命中条件后 `aZombie->PoolSplash(false); aZombie->TakeDamage(1800, 0U); Die();`。

### 24.3 自测

`build/f52/shoot_lilypad.py`（`PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=22 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_LILYPAD=1`，泳池 3-2）。

测试钩子：睡莲放 (2,2) 水面、第 2 行放一只普通僵尸从 x=620 走过来；`PVZ_MOD_TEST_LILYPAD=1` 时还会自动结束选卡界面（泳池关必须选卡，自动化点不到）。

```
[PVZ-MOD] test lilypad setup: lily pad at (2,2), zombie in row 2
[PVZ-MOD] test lilypad: seed chooser skipped
[PVZ-MOD] lily pad suicide: zombie (row 2) stepped on the pad, both die
```

画面：睡莲像素量从 s284（3103 px）到 s285 归零，同帧僵尸进入落水动画。

对比证据：`docs/evidence/portable-mod-lilypad-suicide.png`（左：僵尸走向睡莲；中：接触瞬间；右：睡莲消失、僵尸落水浮头）。

### 24.4 已知简化

- 只看"同一行的水平距离"，没有用矩形碰撞，所以判定范围是一条窄带（视觉上就是"踩上去"）。
- 睡莲被打掉时不会给僵尸额外伤害（僵尸是被脚本直接击杀，伤害 1800 只是保证一定死）。
- 南瓜头/花盆这类承载植物不受影响（只有睡莲本身触发）。

### 24.5 击杀动画改为套用缠绕水草（2026-11-23 追加）

需求：荷叶（睡莲）碰到僵尸的**机制不变**（接触即同归于尽），但要把僵尸「被拖入水下」的**表现**换成缠绕水草那一套。

做法（`ModConfig::LILYPAD_KELP_ANIM = 1`，0 = 退回原来的普通水花）：

```
aZombie->DragUnder();                 // 僵尸被拖入水下（缠绕水草同款）
aZombie->PoolSplash(false);           // 落水水花
AddReanimation(mX - 23, mY + 7, RENDER_LAYER_PARTICLE, REANIM_SPLASH)->OverrideScale(1.3f, 1.3f)
AddPvzpParticle(mX + 31, mY + 64, RENDER_LAYER_PARTICLE, PARTICLE_PLANTING_POOL)
PlayFoley(FOLEY_ZOMBIE_ENTERING_WATER)
aZombie->DieWithLoot();
```

自测（`PVZ_MOD_TESTLEVEL=22 PVZ_MOD_TEST_LILYPAD=1`）：日志仍是
`[PVZ-MOD] lily pad suicide: zombie (row 2) stepped on the pad, both die`，
画面变为「僵尸消失 + 睡莲同帧消失 + 大水花动画播完」（旧版是僵尸浮头漂在水面）。

证据：`docs/evidence/portable-mod-lilypad-kelp-anim.png`（左：僵尸踩上睡莲；中：接触瞬间水花开始；右：缠绕水草同款大水花）。

## 25. 窝瓜：空闲超时原地掉落免费窝瓜卡（2026-11-23）

### 25.1 行为

| 行为 | 原版 | 改版 |
| --- | --- | --- |
| 窝瓜种下后一直没砸到僵尸 | 一直蹲着占格 | **空闲 `SQUASH_IDLE_FRAMES`（默认 1800 帧 ≈ 18 秒）后自己消失，并在原地掉一张窝瓜卡** |
| 地上的窝瓜卡 | 原版没有 | 可点，点中后光标变成"拿着窝瓜"，**不消耗阳光**即可种到任意可种植格 |
| 卡在地面上的存在时间 | — | `SQUASH_IDLE_CARD_LIFETIME`（默认 2400 帧 ≈ 24 秒），超时淡出消失 |
| 窝瓜砸中僵尸 | 砸完消失 | 仍然是砸完直接消失，**不掉卡**（只有"没砸到"才掉） |

### 25.2 实现位置

- `src/ModConfig.h`：`SQUASH_IDLE_CARD = 1`、`SQUASH_IDLE_FRAMES = 1800`、`SQUASH_IDLE_CARD_LIFETIME = 2400`；旧的 `SQUASH_RETURN_CARD` 改为 `0`。
- `src/Lawn/Plant.h`：`int32_t mModIdleTimer = 0;`。
- `src/Lawn/Plant.cpp` `void Plant::UpdateSquash()` 开头：`mState == STATE_NOTREADY` 且 `FindSquashTarget() == nullptr` 时累加 `mModIdleTimer`；有目标则清零；到阈值时 `mBoard->AddCoin(mX, mY, CoinType::COIN_USABLE_SEED_PACKET, CoinMotion::COIN_MOTION_FROM_PLANT)` 并把 `mUsableSeedType` 设成 `SEED_SQUASH`，然后 `Die()`。
- `src/Lawn/Coin.cpp` `Coin::GetDisappearTime()`：非砸罐子/老虎机关的可用种子卡改用 `SQUASH_IDLE_CARD_LIFETIME`。
- 复用原版"地上的种子卡"机制（砸罐子/老虎机同款）：`Coin::MouseDown` 把光标设成 `CURSOR_TYPE_PLANT_FROM_USABLE_COIN`，`Board::MouseDownWithPlant` 走免费种植分支。

### 25.3 自测

`build/f54/shoot_squashidle.py`（`PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_SQUASHIDLE=1`，前院 1-2）。

测试钩子：第 3 行第 2 列放一株窝瓜、周围不放僵尸，等它自己空闲到超时。

```
[PVZ-MOD] squash idle card = on (1800 idle frames, drops a free usable seed packet)
[PVZ-MOD] squash idle card lifetime = 2400 frames
[PVZ-MOD] test squashidle setup: squash at (3,2), no zombies nearby
[PVZ-MOD] squash idled 1800 frames: dropped a free squash card at (280, 280)
```

点击链路（临时调试打印确认后已删除）：

```
[PVZ-MOD-DBG] click 315,340 count=1 cursor=0 hit=3          # 点中地上的卡（OBJECT_TYPE_COIN）
[PVZ-MOD-DBG] click 519,470 count=1 cursor=2 hit=0          # 光标已是"拿着卡"
[PVZ-MOD-DBG] plant grid=(5,3) reason=0                     # PLANTING_OK
[PVZ-MOD-DBG] AddPlant grid=(5,3) seed=17                   # SEED_SQUASH 种下，阳光不变
```

对比证据：`docs/evidence/portable-mod-squash-idle-card.png`（左：地上免费的窝瓜卡；中：点起来后光标拿着窝瓜；右：0 阳光种到草地上）。

### 25.4 已知简化

- 掉卡位置用的是窝瓜自己的 `mX/mY`，卡会像原版那样"弹一下"再落地，不是精确的格子中心。
- 没有做"卡包飞进卡槽"的动画（这个改动压根不回卡槽）。
- 空闲计时只在 `STATE_NOTREADY`（还没砸出去）时累加，砸出去之后如果没砸到僵尸就按原版消失。

## 26. 缠绕水草：周期性拖僵尸下水 + 缠绕水面防具并挡住僵尸（2026-11-23）

### 26.1 行为

| 行为 | 原版 | 改版 |
| --- | --- | --- |
| 水草的抓取 | 一次性：抓一只僵尸拖下水，自己也消失 | **周期性**：每 `TANGLEKELP_INTERVAL`（默认 3000 帧 ≈ 30 秒）检查同行水面上 `TANGLEKELP_RANGE`（默认 120 px，约前后各一格）内的僵尸，有一只就拖一只下水，**水草自己留着** |
| 水面上的掉落防具（路障/铁桶） | 谁都能捡 | 被水草缠上（`mModTangleCounter = TANGLEKELP_ARMOR_TANGLE_TIME`，默认 3600 帧 ≈ 36 秒），缠绕期间**不能被僵尸捡起** |
| 冰车僵尸与掉落防具 | 谁都能捡 | 冰车僵尸固定在冰车上，**不能拾取/穿戴**掉落防具 |
| 僵尸走到被缠绕的防具前 | 直接走过/捡起来 | 被挡住（`aSpeed = 0`），无法直接穿过；每 30 帧啃咬防具 10 点（`FOLEY_CHOMP`），直到缠绕过期或防具被啃碎 |
| 海豚骑士 | 直接游过 | 骑上海豚后被防具挡住时，触发一次海豚跳跃（`anim_dolphinjump`）越过防具，不再啃咬 |

### 26.2 实现位置

- `src/ModConfig.h`：`TANGLEKELP_PERIODIC = 1`、`TANGLEKELP_INTERVAL = 3000`、`TANGLEKELP_RANGE = 120.0f`、`TANGLEKELP_TANGLE_ARMOR = 1`、`TANGLEKELP_ARMOR_TANGLE_TIME = 3600`、`TANGLEKELP_BLOCK_ARMOR = 1`。
- `src/Lawn/Plant.h`：`int32_t mModTangleTimer = 0;`；`src/Lawn/GridItem.h`：`int32_t mModTangleCounter = 0;`（`GridItem::Update()` 里每帧递减）。
- `src/Lawn/Plant.cpp` `void Plant::UpdateTanglekelp()`：整段替换原版一次性抓取——计时到点后遍历 `mBoard->mZombies`（同行、距离 ≤ RANGE、未死），`PoolSplash(false); DragUnder(); DieWithLoot();`；同时把同行水面上的 `GRIDITEM_DROPPED_CONE/BUCKET` 置 `mModTangleCounter`；最后重置计时并 `return`（水草不再自毁）。
- `src/Lawn/Board.h/.cpp`：`bool Board::ModTangleArmorBlocks(int theRow, float theX)`——同行水面、`mModTangleCounter > 0`、且 `theX - 防具X` 落在 `(-10, 60)` px 内时返回 true（允许僵尸中心略微越过防具，避免慢速单帧穿过去）。
- `src/Lawn/Zombie.cpp`：①`UpdateZombieWalking()` 里 `ModTangleArmorBlocks()` 为真时，海豚骑士若处于 `PHASE_DOLPHIN_RIDING` 则播放 `anim_dolphinjump`、置 `PHASE_DOLPHIN_IN_JUMP` 并跳过阻挡判定；其余僵尸 `aSpeed = 0.0f`，每 30 帧啃咬前方 50px 内被缠绕防具 10 点（`FOLEY_CHOMP`）；②`ModTryPickupDroppedArmor()` 里跳过 `mModTangleCounter > 0` 的防具。

### 26.3 自测

`build/f53/shoot_kelp.py`（`PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=22 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_TANGLEKELP=1`，泳池 3-2；钩子会自动跳过选卡界面）。

测试钩子：第 2 行水面放一株水草 + 一只僵尸（演示拖下水）；第 3 行水面放一块已缠绕的锥桶 + 一只僵尸（演示阻挡；测试里把缠绕时长 ×8，否则僵尸还没走到就过期了）。

```
[PVZ-MOD] tangle kelp: periodic on (interval 3000 frames, range 120 px), tangle armor on (3600 frames), blocked by tangled armor on
[PVZ-MOD] test tanglekelp setup: kelp (3,2) for dragging, tangled cone (2,3) for blocking
[PVZ-MOD] zombie blocked by tangled water armor (row 3, x 270)       # 连续打印
[PVZ-MOD] dropped armor took 10 damage (left 180)                    # 每 30 帧一口
...
[PVZ-MOD] dropped armor took 10 damage (left 0)
[PVZ-MOD] tangle kelp dragged zombie under (row 2, x 198)
```

对比证据：`docs/evidence/portable-mod-tanglekelp.png`（左：僵尸进入水草范围；中：被拖下水、僵尸消失；右：被缠绕的锥桶挡住）。

### 26.4 已知简化

- "缠绕"是一个帧计数状态，防具本身没有额外美术/特效（不会画出藤蔓），只表现为僵尸不能捡、不能通过。
- 阻挡判定是"僵尸在防具左侧 34 px 内"，不做矩形碰撞；僵尸从右侧越过防具的情况不会拦。
- 水草拖僵尸没有数量上限，但每次间隔只处理一只（同一帧里多只僵尸时按数组顺序取第一只）。
- 缠绕结束时防具自动恢复正常（可以再被捡起）。

### 26.5 踩坑

- 一开始"被缠绕防具挡僵尸"完全没生效：日志里僵尸把缠绕的锥桶**捡起来戴上了**。原因是掉落防具的拾取发生在 `Zombie::ModTryPickupDroppedArmor()`，和 `UpdateZombieWalking()` 的减速互不影响，必须先让"缠绕中的防具不可拾取"。

## 27. 墓碑吞噬者：吞掉墓碑后留下回血地砖（2026-11-23）

### 27.1 行为

| 行为 | 原版 | 改版 |
| --- | --- | --- |
| 墓碑吞噬者吃完墓碑 | 墓碑消失，吞噬者自己也消失，该格变回普通草地 | 墓碑消失、吞噬者消失，**原地留下一块"回血地砖"** |
| 回血地砖 | 原版没有 | 绿色半透明地贴 + "+" 号；每 `HEAL_TILE_INTERVAL`（默认 100 帧 ≈ 1 秒）给**该格上的植物**回 `HEAL_TILE_AMOUNT`（默认 50）点血，回满即停 |
| 地砖存在时间 | — | `HEAL_TILE_LIFETIME`（默认 6000 帧 ≈ 60 秒），最后 200 帧淡出 |

### 27.2 实现位置

- `src/ConstEnums.h`：`GridItemType` 新增 `GRIDITEM_HEAL_TILE = 15`（13/14 已被掉落防具占用）。
- `src/ModConfig.h`：`GRAVEBUSTER_HEAL_TILE = 1`、`HEAL_TILE_LIFETIME = 6000`、`HEAL_TILE_INTERVAL = 100`、`HEAL_TILE_AMOUNT = 50`。
- `src/Lawn/Board.h/.cpp`：新增 `GridItem* Board::AddHealTile(int theGridX, int theGridY)`（照 `AddAGraveStone` 的写法，渲染层用 `RENDER_LAYER_GROUND` + 2，`mGridItemCounter` 存剩余寿命）。
- `src/Lawn/GridItem.h/.cpp`：新增 `GridItem::UpdateHealTile()`（寿命递减 + 按间隔调 `mBoard->GetTopPlantAt(mGridX, mGridY, PlantPriority::TOPPLANT_ANY)` 回血并 clamp 到 `mPlantMaxHealth`）与 `GridItem::DrawHealTile()`（用 `Graphics::FillRect` 画半透明地贴与十字，原版没有这块美术）。
- `src/Lawn/Plant.cpp` `Plant::UpdateGraveBuster()`：吞掉墓碑（`aGraveStone->GridItemDie(); mBoard->mGravesCleared++;`）之后调用 `mBoard->AddHealTile(mPlantCol, mRow)`。

### 27.3 自测

`build/f55/shoot_gravebuster.py`（`PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_GRAVEBUSTER=1`）。

测试钩子：`AddAGraveStone(3, 2)` + `AddPlant(3, 2, SEED_GRAVEBUSTER)`；墓碑被吞掉后 `mMainCounter > 700` 时在 (3,2) 补种一株向日葵并把 `mPlantHealth` 设成 100，用来观察回血。

```
[PVZ-MOD] grave buster heal tile = on (lifetime 6000 frames, +50 hp every 100 frames)
[PVZ-MOD] test gravebuster setup: gravestone + grave buster at (3,2) ok
[PVZ-MOD] grave buster ate a gravestone: heal tile created at (3, 2)
[PVZ-MOD] grave buster test: sunflower on the heal tile at 100/300 hp
[PVZ-MOD] heal tile healed plant at (3, 2): 100 -> 150 / 300
[PVZ-MOD] heal tile healed plant at (3, 2): 150 -> 200 / 300
[PVZ-MOD] heal tile healed plant at (3, 2): 200 -> 250 / 300
[PVZ-MOD] heal tile healed plant at (3, 2): 250 -> 300 / 300
```

回满之后不再打印（`mPlantHealth >= mPlantMaxHealth` 直接返回）。

对比证据：`docs/evidence/portable-mod-gravebuster-heal-tile.png`（左：墓碑被吞掉、地砖出现；中：向日葵种上去 100/300；右：回满 300/300）。

### 27.4 已知简化

- 地砖是用 `FillRect` 画的绿色方块 + 十字，不是新的美术资源（原版没有对应贴图）。
- 地砖只给"当前格上的植物"回血，不覆盖相邻格，也不回血僵尸/防具。
- 地砖不阻挡种植，也不影响僵尸行走。
- 没有做"地砖把墓碑重新长回来"之类的负面效果。

## 28. 魅惑菇：被魅惑的僵尸攻击力大幅提高（2026-11-23）

### 28.1 行为

| 行为 | 原版 | 改版 |
| --- | --- | --- |
| 魅惑菇被僵尸吃掉 | 僵尸变"魅惑"（紫眼睛），回头去吃其它僵尸 | 不变 |
| 被魅惑僵尸啃其它僵尸 | 每口 4 点（`DAMAGE_PER_EAT`），一口一个普通僵尸要 60+ 口 | **每口 `DAMAGE_PER_EAT × CHARMED_ZOMBIE_DAMAGE_MULT`**（默认 ×5 = 20 点），普通僵尸一口 14 下左右的体力 → 几口就吃掉 |

也就是被魅惑的僵尸现在真的能"清场"，而不是慢慢磨。

### 28.2 实现位置

- `src/ModConfig.h`：`CHARMED_ZOMBIE_DAMAGE_MULT = 5`。
- `src/Lawn/Zombie.cpp` `void Zombie::EatZombie(Zombie* theZombie)`：伤害从固定 `DAMAGE_PER_EAT` 改成 `aDamage`，`mMindControlled` 时乘以倍率；目标被这一口咬死时打日志 `charmed zombie ate a zombie (bite damage %d, vanilla %d)`。

### 28.3 自测

`build/f56/shoot_hypno.py`（`PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_HYPNO=1`）。

测试钩子：魅惑菇放 (1,1)、第 1 行放一只普通僵尸在 x=430（走过来吃菇变魅惑）、再放一只普通僵尸在 x=760 当靶子。白天关卡魅惑菇默认睡着（`Plant::IsNocturnal(SEED_HYPNOSHROOM)` 为真），所以钩子里调用 `SetSleeping(false)` 唤醒（原版白天要用咖啡豆，见第 29 节）。

```
[PVZ-MOD] charmed zombie damage mult = 5 (vanilla 1)
[PVZ-MOD] test hypno setup: hypno-shroom (1,1), zombie 430, fodder 760
[PVZ-MOD] charmed zombie ate a zombie (bite damage 20, vanilla 4)
```

对比证据：`docs/evidence/portable-mod-charmed-zombie.png`（左/中：魅惑僵尸几口咬死普通僵尸；右：咬着尸体继续往右走）。

### 28.4 已知简化

- 只提高"啃僵尸"的伤害，被魅惑的僵尸对植物/防具没有额外加成（魅惑僵尸本来就不啃植物）。
- 倍率是全局常量，不区分僵尸类型（巨人/小鬼吃僵尸也是同样倍率）。
- 没有做"被魅惑僵尸吃僵尸回血"之类的附带效果。

## 29. 咖啡豆：唤醒蘑菇 + 加快蘑菇生长（2026-11-23）

### 29.1 行为

| 行为 | 原版 | 改版 |
| --- | --- | --- |
| 咖啡豆种在睡着的蘑菇上 | 约 1 秒后咖啡豆碎掉，蘑菇被唤醒 | 不变 |
| 对阳光菇 / 小喷菇 | 只是唤醒，成长计时照旧 | **额外把成长计时直接推进 `COFFEEBEAN_GROW_JUMP`（默认 900 帧）**，也就是"一颗咖啡豆让蘑菇立刻长大" |

### 29.2 实现位置

- `src/ModConfig.h`：`COFFEEBEAN_SPEEDUP_GROW = 1`、`COFFEEBEAN_GROW_JUMP = 900`。
- `src/Lawn/Plant.cpp` `Plant::DoSpecial()` 的 `case SeedType::SEED_INSTANT_COFFEE`：唤醒逻辑之后，若同格的植物是 `SEED_SUNSHROOM` / `SEED_PUFFSHROOM` 且 `!mModGrown`，执行 `aPlant->mModGrowTimer += COFFEEBEAN_GROW_JUMP;`（这两个植物的成长阈值都是 900 帧，加满即立刻触发"长大"流程）。
- 日志：`coffee bean woke the mushroom at (%d, %d)`、`coffee bean sped up mushroom growth at (%d, %d): %d -> %d`。

### 29.3 自测

`build/f57/shoot_coffee.py`（`PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_COFFEE=1`）。

测试钩子：白天关卡第 1 行 (2,1) 种一颗阳光菇（白天默认睡着）+ 一颗咖啡豆种在它头上。

```
[PVZ-MOD] coffee bean speeds up mushroom growth = on (+900 frames)
[PVZ-MOD] test coffee setup: sun-shroom ok, coffee bean ok (asleep in day)
[PVZ-MOD] coffee bean woke the mushroom at (2, 1)
[PVZ-MOD] coffee bean sped up mushroom growth at (2, 1): 100 -> 1000
[PVZ-MOD] sun-shroom grew up
[PVZ-MOD] sun-shroom visual state -> big (anim_bigidle)
[PVZ-MOD] grown sun-shroom gave 3 big sun(s) and disappeared
```

对比证据：`docs/evidence/portable-mod-coffee-bean.png`（左：咖啡豆放在睡着的阳光菇上；右：咖啡豆碎掉后阳光菇直接变成大形态）。

### 29.4 已知简化

- 只加速"我们的改版成长"（阳光菇 / 小喷菇），对原版其它蘑菇（大喷菇、胆小菇等）没有成长概念可加速。
- 直接加满成长计时，不是"成长速度 ×N"，所以效果是"立刻长大"而不是"长得快一点"。
- 咖啡豆仍然是原版的一次性植物：碎掉、不返还阳光。

## 30. 金盏花 / 磁力菇：防具金币结算细节（2026-11-23）

### 30.1 行为

| 植物 | 原版 | 改版 |
| --- | --- | --- |
| 金盏花 | 只产普通金币 | 种下时清空**全屏地面防具**（路障 / 铁桶），按 `血量/500 + 路障×1 + 铁桶×2` 结算金币（上限 30 枚） |
| 磁力菇 | 吸走铁质防具（铁桶 / 橄榄球头盔 / 铁门 / 梯子 / 夹子 / 镐 / 弹簧高跷），吸完直接消失 | 沿用原版吸力动画与判定，**消化完成的瞬间按种类给金币**：铁桶 / 橄榄球头盔 / 夹子 / 镐 / 弹簧高跷 = `MAGNET_COIN_SMALL`（默认 1），铁门 / 梯子 = `MAGNET_COIN_LARGE`（默认 2） |

### 30.2 实现位置

- `src/ModConfig.h`
  - 金盏花：`MARIGOLD_STRIP_ARMOR = 1`（上一批的开关，本节只改结算公式）。
  - 磁力菇：`MAGNET_DIGEST_COIN = 1`、`MAGNET_COIN_SMALL = 1`、`MAGNET_COIN_LARGE = 2`（原来的 `MAGNET_ABSORB_INTERVAL` / `MAGNET_ABSORB_COIN` 已删除）。
- `src/Lawn/Plant.cpp`
  - `Plant::UpdateAbilities()` 的金盏花块：按 `GRIDITEM_DROPPED_CONE` / `GRIDITEM_DROPPED_BUCKET` 分别计数后再 `GridItemDie()`，金币数 `aTotalHealth / 500 + aConeCount + aBucketCount * 2`，上限 30，日志 `marigold stripped N armor(s) (…hp: cone c, bucket b) -> g gold coin(s)`。
  - `Plant::UpdateMagnetShroom()` 的 `STATE_MAGNETSHROOM_CHARGING` 完成分支：读 `mMagnetItems[0].mItemType`，按 `MagnetItemType` 分档给 `AddCoin(..., COIN_GOLD, COIN_MOTION_FROM_PLANT)`，日志 `magnet-shroom digested <item> -> N gold coin(s)`。
  - **删掉**上一批在 `UpdateAbilities()` 里"每 300 帧直接 `DropHelm` 吸头盔"的旁路（它绕过了原版吸力动画，看起来像凭空消失）。

### 30.3 自测

环境变量：`PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_ARMORDETAIL=1`

```
[PVZ-MOD] batch3: potato mine instant arm 1, manual cost 50 sun, blast radius 115, fume armor dmg 40, marigold strip 1, magnet digest coin 1 (small 1, large 2)
[PVZ-MOD] test armordetail setup: magnet (1,1)+pail 420, marigold (1,2)+cone/bucket
[PVZ-MOD] marigold stripped 2 armor(s) (800 hp: cone 1, bucket 1) -> 4 gold coin(s)
[PVZ-MOD] magnet-shroom digested bucket -> 1 gold coin(s)
```

证据图：`docs/evidence/portable-mod-armor-detail.png`（左：金盏花清掉路障+铁桶掉 4 枚金币；右：磁力菇消化铁桶后掉 1 枚金币，僵尸变成无桶）。

### 30.4 已知简化

- 金盏花只清"地面掉落的防具"，不清僵尸头上戴着的（要清头上的得改僵尸装备状态 + reanim，代价大）。
- 磁力菇只对**普通磁力菇**给币；金磁力菇（`UpdateGoldMagnetShroom`）仍是原版只吸金币。
- 金币是 `AddCoin` 直接弹出，没有"从防具模型变成金币"的过渡动画。
- 测试钩子里磁力菇在白天默认睡着，必须先 `SetSleeping(false)` 才会吸（和魅惑菇同一个坑）。

## 31. 金盏花：每隔一段时间产出三种特殊卡牌（2026-11-23）

### 31.1 行为表

| 卡牌 | 卡面 | 种下后的效果 |
| --- | --- | --- |
| 支援卡牌 | 玉米加农炮的定位圈（`IMAGE_COBCANNON_TARGET`） | 该格所在行从**最左侧**打出一轮投掷物齐射：卷心菜 / 西瓜 / 玉米粒随机，共 `SUPPORT_CARD_VOLLEY_COUNT`（默认 12）发 |
| 玉米加农炮炮弹卡牌 | 玉米炮弹本体（`IMAGE_REANIM_COBCANNON_COB`） | 在该格上方降下一发玉米加农炮炮弹，落地后范围伤害（原版 `PROJECTILE_COBBIG` 弹道） |
| 灰烬卡牌组合包 | 樱桃炸弹卡面 | 一次性散出 3 张灰烬植物卡（樱桃炸弹 / 火爆辣椒 / 毁灭菇 / 寒冰菇 / 咖啡豆），同种不超过 2 张；**金盏花产出组合包后立刻消失** |

三种卡都是"地上可捡起的免费种子卡"（复用原版砸罐子的 `COIN_USABLE_SEED_PACKET` 机制）：捡起后光标持有、点草坪即生效、**不消耗阳光**、卡牌 2400 帧后自动消失。金盏花每次只产一张，按 `MARIGOLD_CARD_SUPPORT_CHANCE`（默认 40%）/ `MARIGOLD_CARD_COB_CHANCE`（默认 40%）/ 其余（20%）决定种类。

### 31.2 实现位置

- `src/ModConfig.h`：`MARIGOLD_CARD = 1`、`MARIGOLD_CARD_SUPPORT_CHANCE = 40`、`MARIGOLD_CARD_COB_CHANCE = 40`、`MARIGOLD_CARD_LIFETIME = 2400`、`SUPPORT_CARD_VOLLEY_COUNT = 12`、`ASH_BUNDLE_CARD_COUNT = 3`、`ASH_BUNDLE_MAX_SAME = 2`。
- `src/Lawn/Coin.h/.cpp`：新增 `mModCardKind`（0 普通 / 1 支援 / 2 炮弹 / 3 组合包）；`Coin::Draw()` 的 `COIN_USABLE_SEED_PACKET` 分支按 kind 画卡框 + 自定义图标（kind1/2）或 `DrawSeedPacket`（kind 0/3）；`Coin::MouseDown()` 把 kind 交给 `CursorObject`；`Coin::GetDisappearTime()` 对特殊卡返回 `MARIGOLD_CARD_LIFETIME`。
- `src/Lawn/CursorObject.h/.cpp`：`mModCardKind` 随光标携带。
- `src/Lawn/Board.h/.cpp`：
  - `ModMarigoldProduceCard(Plant*)`：骰种类 → `AddCoin(...，COIN_USABLE_SEED_PACKET，COIN_MOTION_FROM_PLANT)` → 设 kind / 占位种子；kind 3 额外让金盏花 `Die()`。
  - `ModSupportVolley(int theRow)`：从屏幕左侧 `x = -60 - (i % 5) * 14` 依次发 `SUPPORT_CARD_VOLLEY_COUNT` 发随机投掷物（`MOTION_LOBBED`，弹道照抄投手）。
  - `ModCobStrike(int theGridX, int theGridY)`：生成 `PROJECTILE_COBBIG`，`mVelZ = -8`、`mCobTargetX` 指到目标格。
  - `ModSpawnAshBundle(int theGridX, int theGridY)`：从 5 种灰烬里抽 3 张（同种 ≤2），横排散开成 3 张卡。
  - `Board::MouseDownWithPlant()`：在 `CanPlantAt` 判定**之前**拦下"特殊卡"（光标 kind != 0），清光标、销毁卡牌、按 kind 分派到上面三个函数——特殊卡不受占位种子的种植条件限制。
- `src/Lawn/Plant.cpp`：`Plant::UpdateProductionPlant()` 的金盏花分支改成 `if (ModConfig::MARIGOLD_CARD > 0) { mBoard->ModMarigoldProduceCard(this); return; }`。

### 31.3 自测

环境变量：`PVZ_MOD_WINDOWED=1 PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TESTSUN=3000 PVZ_MOD_TEST_CARDS=1|2|3`（值 = 只放一张指定种类的卡，便于点击）。

```
[PVZ-MOD] marigold card drops = on (support 40%, cob 40%, rest = ash bundle; lifetime 2400 frames)
[PVZ-MOD] test cards setup: marigold (1,1), card kind 1 at (280, 240)
[PVZ-MOD] test card picked kind 1 at (260, 257)
[PVZ-MOD] test card planting: kind 1 at grid (7, 0)
[PVZ-MOD] support card: 12 lobs fired from the left into row 0
---
[PVZ-MOD] test card planting: kind 2 at grid (7, 1)
[PVZ-MOD] corn cob card: cob falling onto (7, 1)
---
[PVZ-MOD] test card planting: kind 3 at grid (7, 3)
[PVZ-MOD] ash bundle opened at (7, 3): 3 card(s)
[PVZ-MOD] ash bundle gave seed type 14
[PVZ-MOD] ash bundle gave seed type 35
[PVZ-MOD] ash bundle gave seed type 14
```

证据图：`docs/evidence/portable-mod-marigold-cards.png`（四面板：支援卡卡面 / 炮弹卡卡面 / 12 发投掷物齐射 / 组合包开出 3 张卡并炸掉一颗樱桃）。

### 31.4 已知简化 / 注意

- 支援卡齐射的投掷物用的是原版投手弹道，**不检查该行有没有僵尸**，纯粹按行覆盖。
- 炮弹卡只给一发、无瞄准过程；落点就是种下去的格子。
- 灰烬组合包散出的 3 张卡按 `AddCoin` 横排掉在格子附近，落地位置有少量抖动。
- 金盏花产卡完全替代了原来的"产金币"行为（`MARIGOLD_STRIP_ARMOR` 的种下清防具结算仍然保留）。
- 测试脚本必须**等开场过场动画结束**再点（用日志里 `auto collected sun coin` 判断），否则点击会被过场吞掉。

## 32. 隐藏突袭格子：开局随机选 2-5 格，到点从土里冒僵尸（2026-11-23）

### 32.1 行为

| 项 | 行为 |
| --- | --- |
| 选格 | 关卡开始时在最右边 4 列（`col 5..8`）随机挑 2-5 个可出僵尸的格子，**完全不画任何标记**（玩家看不见） |
| 延时 | 每格独立倒计时 2400~6000 帧（约 24~60 秒，2026-11-23 按反馈拉长） |
| 僵尸类型 | 小鬼 / 普通 / 路障 / 铁桶 / 报纸（随机） |
| 冒出动画 | 复用原版 `Zombie::RiseFromGrave(col, row)`：墓碑式从土里升起（`PHASE_RISING_FROM_GRAVE`，`mAltitude -200 -> 0`，`FOLEY_GRAVESTONE_RUMBLE` + `PARTICLE_ZOMBIE_RISE`） |
| 该格有植物 | 咬掉植物：`FOLEY_CHOMP` + `PARTICLE_ZOMBIE_RISE` + `PARTICLE_PLANTING`（泥土）+ 植物受击，然后照常冒僵尸；若是向日葵 / 坚果墙，按「每 40 血一阶段」把剩余阶段的阳光一次性掉出来（与 `Zombie::EatPlant` 同口径，单次上限 8 枚） |
| 未出土 | 从触发到完全出土（PHASE_RISING_FROM_GRAVE）期间**位置锁死在冒出格、速度清零**，不许滑动 |
| 生成之后 | 僵尸走正常 AI（向左推进），不再是特殊状态 |

### 32.2 实现位置

- `third_party/PvZ-Portable/src/ModConfig.h`：
  `HIDDEN_AMBUSH = 1`、`AMBUSH_MIN_COUNT = 2`、`AMBUSH_MAX_COUNT = 5`、`AMBUSH_COLUMNS = 4`、
  `AMBUSH_DELAY_MIN_FRAMES = 2400`、`AMBUSH_DELAY_MAX_FRAMES = 6000`、`AMBUSH_EAT_PLANT = 1`、
  `AMBUSH_FREEZE_UNTIL_RISEN = 1`。
- `Lawn/Board.h`：`struct ModAmbushSpot { int mRow, mCol, mTimer; };` + `mModAmbushSpots[8]` / `mModAmbushCount` / `mModAmbushReady`，
  方法 `ModSetupHiddenAmbush()` / `ModUpdateHiddenAmbush()` / `ModAmbushFire(int)`。
- `Lawn/Board.cpp`：
  - 构造函数里清空 `mModAmbushCount` / `mModAmbushReady`；
  - `Board::Update()` 开头调用 `ModUpdateHiddenAmbush()`；
  - `ModSetupHiddenAmbush()` 选格（去重、`RowCanHaveZombieType` 过滤）+ 分配倒计时；
  - `ModUpdateHiddenAmbush()` 递减倒计时，到点调 `ModAmbushFire()`；
  - `ModAmbushFire()` 先处理植物（咬掉 + 音效 + 粒子），再 `AddZombieInRow(...)` + `RiseFromGrave(col, row)`。
- 测试钩子 `PVZ_MOD_TEST_AMBUSH=1`：固定两格；`PVZ_MOD_TEST_AMBUSH=vis` 时改用可见列（col 2/4）便于截图。

### 32.3 自测（`build\f61\shoot_ambush.py`，level 2）

```
[PVZ-MOD] hidden ambush spots = on (2-5 cells in the rightmost 4 columns, delay 600-1500 frames)
[PVZ-MOD] hidden ambush spot 0: row 1 col 2, timer 120 frames
[PVZ-MOD] hidden ambush ate the plant at (2, 1)
[PVZ-MOD] hidden ambush spawned zombie type 0 at (row 1, col 2)
[PVZ-MOD] hidden ambush spawned zombie type 2 at (row 3, col 4)
```

证据图：`docs/evidence/portable-mod-hidden-ambush.png`（隐藏格 → 植物被啃+泥土爆发 → 僵尸从土里升起 → 生成后走进草坪）。

### 32.4 已知简化

- 选中的格子没有任何暗记，玩家完全无法预判（符合需求"不可被看见"）。
- 只处理"该格最上层植物"（`GetTopPlantAt(..., TOPPLANT_ANY)`），不逐个咬多层（花盆+植物只咬一层）。
- 冒出动画沿用原版墓碑升起，所以视觉上会看到一小堆土（没有真正的墓碑贴图）。
- 测试钩子的 `vis` 模式只用于截图取证，正式随机选格始终在右侧 4 列内。

### 32.5 埋伏秒杀植物时的阳光结算（2026-11-23 追加）

原版"植物被啃掉阳光"是在 `Zombie::EatPlant` 里按每次啃咬掉血结算的；埋伏是瞬间 `Die()`，
所以埋伏啃掉向日葵/坚果墙时要自己补结算：

```cpp
// 与 Zombie::EatPlant 同口径：每 40 血一个阶段，一次结算完
int aStages = (aPlant->mPlantHealth + 39) / 40;
int aCoinCount = aStages * (aSunPerStage / 25);   // 上限 8 枚
for (int i = 0; i < aCoinCount; i++)
    AddCoin(aPlant->mX + 5 * i, aPlant->mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
```

自测：`hidden ambush ate the plant at (2, 1): dropped 8 sun coin(s) (+200 sun when collected)`，
随后 8 枚阳光被自动收集（`auto collected sun coin #1..#8`）。


### 32.6 整局持续埋伏（2026-11-23 追加）

- 原来每个埋伏格只出一次僵尸（2~5 个），一局只打两轮就没了；现在 `ModConfig::AMBUSH_REPEAT = 1`：每轮打完后**换一个随机隐藏格重新埋伏**，间隔 `AMBUSH_REPEAT_MIN_FRAMES ~ AMBUSH_REPEAT_MAX_FRAMES`（默认 3000~6000 帧 = 30~60 秒），整局持续。
- 自测日志（测试模式把间隔临时压到 400~700 帧）：`spawned zombie type 24 at (row 1, col 2)` → `re-armed at (row 1, col 5), next zombie in 612 frames` → 后续多轮 `spawned` + `re-armed`，连续 5 轮以上。
- 测试辅助：设了 `PVZ_MOD_TEST_AMBUSH` 时重排间隔用 400~700 帧；另加 `PVZ_MOD_TEST_NOSAVE=1` 让测试用独立存档名，不碰玩家存档、也不会弹“继续游戏?”对话框。
## 33. 大嘴花：无防具瞬咬 / 有防具进入消化 / 吃太多撑死并留下防具堆（2026-11-23）

### 33.1 行为表

| 场景 | 行为 |
| --- | --- |
| 咬无防具僵尸（含报纸僵尸） | 直接吃掉，**没有消化时间**，立刻回到待机可以再咬 |
| 咬有防具僵尸 | 吃掉后进入消化状态，每帧扣除"防具池"里的血量（默认 1 血/帧，路障 3000 血约 30 秒） |
| 累计吃下的防具血量 ≥ 6000 | 撑死：大嘴花死亡，原地留下"防具堆" |
| 防具堆 | 实体是一株**永不出土的土豆雷**（`STATE_NOTREADY`）：不能种东西、挡僵尸（含矿工僵尸）、可被僵尸啃（2000 血）、可被铲子铲掉 |
| 防具堆外观 | 按吃下顺序自下而上堆叠路障/铁桶贴图，外圈画一圈绿色藤蔓示意"缠绕水草缠绕" |

### 33.2 实现位置

- `third_party/PvZ-Portable/src/ModConfig.h`：`CHOMPER_ARMOR_HP_LIMIT = 6000`、`CHOMPER_ARMOR_DIGEST_RATE = 1`（每帧消化血量）、`CHOMPER_ARMOR_PILE = 1`、`CHOMPER_PILE_HP = 2000`；旧的 `CHOMPER_EAT_ARMOR_DIES` 置 0（旧规则停用）。
- `Lawn/Plant.h`：新增 `mModArmorPool` / `mModArmorTotal` / `mModArmorEatenCount` / `mModArmorEatenTypes[8]` / `mModArmorPile` / `mModPileKelpReanimID`，以及 `void DrawArmorPile(Graphics*)`。
- `Lawn/Plant.cpp`：
  - `Plant::UpdateChomper()`：咬中时记录 `mHelmType` / `mHelmHealth`，击杀后累加防具池；咀嚼阶段先判断 `mModArmorTotal >= CHOMPER_ARMOR_HP_LIMIT`（撑死 + 生成防具堆），否则池为 0 立即回 `STATE_READY`，否则进入 `STATE_CHOMPER_DIGESTING` 每帧扣池。
  - `Plant::UpdatePotato()`：防具堆直接 `return`，永不武装、永不爆炸。
  - `Plant::Draw()` 顶部：`mModArmorPile` 时调用 `DrawArmorPile()`（植物局部坐标，因为 Graphics 已经平移到植物原点）。
  - `Plant::Die()`：防具堆被啃掉/铲掉时一并清理。
- `Lawn/Board.cpp`：测试钩子 `PVZ_MOD_TEST_CHOMPER=1`（大嘴花 + 普通/路障/铁桶 + 后续报纸/普通僵尸）与 `PVZ_MOD_TEST_CHOMPERPILE=1`（直接生成一个防具堆 + 一只僵尸，用于验证"堆被啃"）。
- 修复（2026-11-24）：防具堆的缠绕水草贴图原来把 `GetSharedImage()` 返回的临时 `SharedImageRef` 转成裸 `Image*` 存进 static；临时引用析构后贴图被释放，下一帧 `DrawArmorPile()` 用悬空指针绘制，撑死生成防具堆后立刻崩溃（泳池/陆地都会触发）。改为 static `SharedImageRef` 持有引用。

### 33.3 自测日志

`PVZ_MOD_TESTLEVEL=2 PVZ_MOD_TEST_CHOMPER=1 PVZ_MOD_TEST_CHOMPER_FAST=1`（FAST 把消化速度临时调到 300 血/帧，方便一次跑完）：

```
[PVZ-MOD] chomper armor rule: instant bite on unarmored, digest armored (rate 1/frame), die at 6000 armor hp, leave pile hp 2000
[PVZ-MOD] chomper bit an unarmored zombie: no digest time
[PVZ-MOD] chomper bit an armored zombie: armor hp 3000, pool 3000, total 3000/6000
[PVZ-MOD] chomper finished digesting the armor
[PVZ-MOD] chomper bit an armored zombie: armor hp 5000, pool 5000, total 8000/6000
[PVZ-MOD] chomper ate too much armor (8000 hp): dies and leaves an armor pile at (1, 1)
[PVZ-MOD] armor pile created: 2 armor(s), hp 2000, tangle-kelp wrap on top
```

`PVZ_MOD_TEST_CHOMPERPILE=1`（验证堆可被啃）：

```
[PVZ-MOD] test chomperpile: armor pile at (2,2) hp 2000, zombie at 260
[PVZ-MOD] armor pile hp 1980/2000
[PVZ-MOD] armor pile hp 1976/2000
[PVZ-MOD] armor pile hp 1972/2000
```

证据图：`docs/evidence/portable-mod-chomper-armor.png`（三面板：大嘴花面对戴甲僵尸 / 撑死后留下的防具堆 / 僵尸在啃防具堆）。

### 33.4 已知简化

- "缠绕水草缠绕"目前用一圈绿色藤蔓色块示意：缠绕水草是**纯 reanimation 植物**（没有静态贴图资源），叠加的 `REANIM_TANGLEKELP` 在草地上不渲染（在泳池里才可见），所以改用色块代替。
- 追加尝试（2026-11-23 03:20）：改用 mApp->AddReanimation(..., REANIM_TANGLEKELP) 在防具堆位置叠加真实缠绕水草，并每帧 SetPosition 对齐植物本体、PlayReanim("anim_idle")；实测仍不可见（连换成已知可见的 REANIM_SPLASH 也不显示），说明运行期新增的 board reanimation 在草地上不参与绘制，最终回退到绿色藤蔓色块。
- 最终方案（2026-11-23 03:45，用户选 A）：从泳池截图里**缠绕水草捆住僵尸的那一帧**（uild\logs\r3kelp\s039.png）抠出藤蔓部分（只保留绿色藤蔓像素，去掉红嘴本体与水面/僵尸杂色），生成 64×44 透明 PNG，放在 exe 旁的 data/tanglekelp.png；代码里 DrawArmorPile() 用 mApp->GetSharedImage("data/tanglekelp.png") 惰性加载并 g->DrawImageF 叠在防具堆外层（ModConfig::CHOMPER_PILE_KELP_IMAGE = 1 开关，加载失败自动只画绿色藤蔓）。**注意：这是本改版第一个额外资源文件，发布时要和 exe 一起带上 data/tanglekelp.png。**
- 防具堆的贴图按吃下顺序堆叠，最多记录 8 件；超过 8 件只累计血量不再堆贴图。
- 防具堆被啃掉/铲掉时直接消失，没有额外特效。
- 消化速度默认 1 血/帧（把原版"一口消化完"放慢 20 倍，符合需求）。


### 33.5 防具堆贴图与掉落防具同尺寸（2026-11-23 追加）

- 之前堆里的路障/铁桶是缩放到 0.56 画的，看起来比僵尸掉在地上的那一套小一圈；现在改成 `g->DrawImageF(aImage, ...)` **原生尺寸**（和 `GridItem` 画 `GRIDITEM_DROPPED_CONE/BUCKET` 完全同一张图、同一尺寸），每层向上错开 24px 形成堆叠。
- 缠绕水草藤蔓改画在**防具上层偏下**（`PvzpDrawImageScaledF(..., -14, 20, 1.5, 1.5)`）：藤蔓从防具下缘绕上来，既能看到藤蔓，又不会把防具盖没。
- 自测对照：测试钩子里在 (5,2) 生成一个僵尸掉落的铁桶做参照，截图里堆里的铁桶与地面铁桶宽高一致。

## 34. 紫卡合并体系（2026-11-23）

### 34.1 行为表

| 紫卡 | 独立种植 | 种在基底上 | 额外产出 |
| --- | --- | --- | --- |
| 机枪射手 | 可以 | 合并后按基底发射对应子弹 | 每次开火掉 1 枚 25 阳光币（一轮 4 发 = 4 枚） |
| 钢地刺 | 可以 | —（与合并无关） | 扎到铁制防具回 20 血；满血时提升上限，封顶 2000 |
| 香蒲 | 可以 | 继承基底子弹 + 保留全向追踪（种在豌豆上 = 追踪豌豆） | — |
| 忧郁菇 | 可以 | 合并后把 3×3 范围伤害改成 4 发基底子弹；投手基底走抛物线 | — |
| 玉米加农炮 | 可以 | 选卡一次生成两张独立卡：单格迫击炮、双格加农炮；都可与豌豆/投手基底合并（基底消失）。迫击炮用「缩小玉米炮车架 + 基底头部」拼接外观，落点炸成 N 颗基底弹药；加农炮保留玉米炮外观，爆炸与原版玉米炮一致（半径 115、行±1、即死），爆炸后 360° 散射 24 颗基底弹药 | 玉米投手基底的迫击炮载荷变黄油。详见 §34.11（§34.6 的右键切换已被双卡方案取代） |
| 冰瓜 | 可以 | 按基底改子弹（本身冰瓜形态不变） | — |
可作基底的植物：豌豆射手/寒冰射手/双发射手/三线射手/分裂豌豆/左向射手、小喷菇/大喷菇/胆小菇/海蘑菇、卷心菜投手/玉米投手/西瓜投手。向日葵、阳光菇等生产植物不算基底。

卡槽占用：玉米加农炮占 2 格（选择界面与关卡内卡槽都留出连续两格），其余紫卡占 1 格。

### 34.2 实现位置

- `Board::CanPlantAt`：紫卡 + `PURPLE_CARD_FREE_PLANT` 时跳过「需要升级」限制与位置特判。
- `Board::MouseDownWithPlant`：基底消失前记 `mModPendingMergeBase`；`Board::AddPlant` 里把该值写进新植物的 `mModMergedBase` / `mModMerged`。
- `Plant::IsUpgradableTo`：把上述基底集合与紫卡集合直接放行。
- `Plant::Fire`：按 `mModMergedBase` 把弹型换成基底对应的弹（豌豆/寒冰/小喷菇/大喷菇/卷心菜/玉米粒/西瓜），投手基底还会走抛物线弹道；机枪射手合并后每次开火掉阳光币。玉米炮分形态：双格加农炮仍发射 COBBIG、不继承；单格迫击炮把 COBBIG 当「载荷」，落地时由 `Projectile::SpawnModCobPayload()` 以落点为中心、向四周随机角度炸成 N 颗基底子弹（N = ⌈300 / 基底单发伤害⌉），子弹按杨桃式放射运动，可跨行命中。
- `Plant::UpdateShooting`：忧郁菇合并后跳过 `PARTICLE_GLOOMCLOUD`（不再有范围伤害的视觉暗示），4 发继承弹仍由原来的 126/98/70/42 帧触发；投手基底每发先 `FindTargetZombie` 再 `Fire`。
- `Plant::UpdateSpikeweed`：攻击触发改成引擎范围遍历 `for (Zombie* aZombie : mBoard->mZombies)`（原版靠 `FindTargetZombie(WEAPON_PRIMARY)`，地刺没有武器定义导致永远找不到目标、僵尸直接踩过去）；钢地刺每 50 帧扫描一次本体位置的铁制防具并回血。
- `SeedPacketSlotSpan`（`SeedPacket.cpp`）：玉米炮返回 2，其余 1；`SeedChooserScreen::ClickedSeedInChooser/ClickedSeedInBank/PickRandomSeeds/CloseSeedChooser` 按 span 占位/让位/清空，`Board::GetNumSeedsInBank` 与 `GetSeedPacketPositionX` 仍按槽位编号排卡，所以关卡内会保留一个空槽。
- `Plant::mModCobMortar`：玉米炮形态（false=双格加农炮，true=单格迫击炮）。`Board::GetPlantsOnLawn` 只在双格形态占 `mPlantCol` 与 `mPlantCol+1`；`Board::MouseDownWithPlant` 只在双格形态清理右格植物。
- `Plant::MouseDown`：右键（`theClickCount < 0`）切换玉米炮形态；单格→双格前检查右格在界内且无普通植物/南瓜/飞行植物，双格→单格直接生效。
- `Plant::UpdateCobCannon`：单格迫击炮在 READY 时优先选正在啃自己的僵尸，否则选全屏最靠左的活僵尸（`mPosX` 最小、有头），用 `CobCannonFire` 发射 `PROJECTILE_COBBIG`。提前量按目标状态区分：行走中的僵尸向左预判 63px（`mPosX - 63`），啃食中的僵尸把载荷中心对到躯干（`mPosX + 64`）；目标 x 夹在草坪 `[40,760)` 内。双格形态保留原版手动瞄准。
- 生存与预装填：玉米炮本体 1000 血（原版 300）；单格形态初始预装填 150 帧（双格仍 500），从双格切单格时若仍在首次预装填阶段，会把剩余预装填压到 150 帧。这样低行/靠前的单格炮至少能把第一发打出去。

### 34.3 自测日志

```
[PVZ-MOD] merged plant: 42 inherits base 0
[PVZ-MOD] merged plant: 42 inherits base 32
[PVZ-MOD] merged gloom-shroom volley: projectile 0 (base 0)
[PVZ-MOD] merged gloom-shroom volley: projectile 2 (base 32)
[PVZ-MOD] test gloom: merged gloom+pea at (2,2), zombie row2 x430, slot span cob=2 pea=1
[PVZ-MOD] test cob: double-cell cannon at (4,2), cells (4,2)=1 (5,2)=1
[PVZ-MOD] test cob: single-cell mortar at (2,1), cells (2,1)=1 (3,1)=0
[PVZ-MOD] cob cannon shrunk to single-cell mortar at (4,2)
[PVZ-MOD] cob cannon expanded to double-cell cannon at (4,2)
[PVZ-MOD] cob cannon mortar auto-fired at zombie row 4 x 585 -> target (522,520), salvo 3 target(s)
[PVZ-MOD] test cob eat: mortar at (3,4) arming countdown=150
[PVZ-MOD] test cob eat: zombie row4 x430
[PVZ-MOD] cob cannon mortar auto-fired at zombie row 4 x 386 -> target (323,520)
[PVZ-MOD] test cob mortar: merged=1 base=0 mortar=1 cells (3,1)=1 (4,1)=0
[PVZ-MOD] test cob mortar: zombie row3 x480
[PVZ-MOD] cob cannon mortar auto-fired at zombie row 3 x 480 -> target (514,420)
[PVZ-MOD] cob mortar payload armed: base 0 count 15 (shell 300 / base 20)
[PVZ-MOD] cob mortar payload burst: base 0 projectile 0 count 15 (shell 300 / base 20)
[PVZ-MOD] test cob art: base 0 at (1,1) mortar 1
[PVZ-MOD] cob mortar composite art: base 0 reanim 4
[PVZ-MOD] cob cannon shell visual base 34 butter 1
[PVZ-MOD] butter slowed the zombie (row 1)
[PVZ-MOD] test cob salvo: mortar at (2,2), 5 zombies rows 0-4
[PVZ-MOD] cob cannon mortar auto-fired at zombie row 0 x 450 -> target (387,120), salvo 4 target(s)
[PVZ-MOD] cob mortar salvo shell 2/4 -> target (407,row 1)
[PVZ-MOD] cob mortar salvo shell 3/4 -> target (427,row 2)
[PVZ-MOD] cob mortar salvo shell 4/4 -> target (447,row 3)
[PVZ-MOD] cob mortar payload burst: base 0 projectile 0 count 15 (shell 300 / base 20)
```

### 34.4 已知限制

- 单格迫击炮已有「缩小车架 + 基底头部」的拼接外观；双格加农炮仍是完整玉米炮本体，只替换发射的炮弹贴图。
- 豌豆/寒冰/双发/左向/机枪基底用 `anim_head_idle`/`anim_head_shooting` 拼头；分裂豌豆、三线射手的头部 reanim 层名不同（`anim_head_idle1/2/3`），当前仍按整株 `anim_idle` 处理，外观可能缺头。
- 合并信息与玉米炮形态都不写进存档：读档后退化为独立紫卡、双格加农炮。
- 单格迫击炮自动索敌优先正在啃自己的僵尸，否则选全屏最靠左的活僵尸；若目标在射程外或已被打死，炮弹仍会按当前目标点落下。载荷以炮弹落点为圆心，向四周随机角度发射，能像杨桃一样打到其他行；但如果目标在飞行中换行或死亡，仍可能少命中。
- 玉米炮 1000 血只保证「被一个普通僵尸贴身时能打出第一发」，开火后的 3000 帧装填期仍然怕被围啃。
- 测试钩子：`PVZ_MOD_TEST_PURPLE=1`、`PVZ_MOD_TEST_GLOOM=1`、`PVZ_MOD_TEST_COB=1`、`PVZ_MOD_TEST_COB_EAT=1`、`PVZ_MOD_TEST_COB_MORTAR=1`、`PVZ_MOD_TEST_COB_ART=1`、`PVZ_MOD_TEST_COB_BUTTER=1`、`PVZ_MOD_TEST_COB_SALVO=1`、`PVZ_MOD_TEST_SPIKEROCK=1`。

### 34.5 忧郁菇合并：范围伤害换 4 发继承弹

- 未合并时完全保留原版：`DoRowAreaDamage(20, 2U)` + 4 次 `PARTICLE_GLOOMCLOUD`。
- 合并后 `Fire` 不再走范围伤害，而是继续走紫卡共用的弹型继承块：豌豆/寒冰/小喷菇/大喷菇/卷心菜/玉米粒/西瓜，投手基底用抛物线；4 发由原版的 4 个开火帧自然产生，不需要额外计时器。
- 合并后不再生成紫色 AoE 云，避免玩家误以为仍有范围伤害。
- 自测：`PVZ_MOD_TEST_GLOOM=1` 在 (2,2) 放一株豌豆基底的忧郁菇 + 一个 row2 僵尸；日志见 34.3，截图 `docs/evidence/portable-mod-purple-gloom-merge.png`。

### 34.6 玉米加农炮：2 卡槽 + 右键切换双格/单格

> 该右键切换方案已被 §34.11 的「迫击炮/加农炮两张独立卡」取代；本节保留为历史实现。

- 卡槽：`SeedPacketSlotSpan(SEED_COBCANNON)=2`。选卡界面拖入时占连续两格，取回时后续卡整体左移 2 格；玉米炮保留的第二格不画「可放卡」剪影。关卡内 `SeedBank` 用槽位编号排卡，因此玉米炮后面会留一个空槽，不会把下一张卡画到它身上。
- 形态：同一株玉米炮用 `mModCobMortar` 记录形态，不新增植物类型。
  - 双格加农炮（默认）：占 `(col,row)` 与 `(col+1,row)`，左键选点后手动发射，和原版一致。
  - 单格迫击炮：只占本格；READY 后优先打正在啃自己的僵尸，否则打全屏最靠左的活僵尸，用 COBBIG 的跨行落点机制砸过去，相当于全屏射程的自动迫击炮。行走目标向左预判 63px，啃食目标瞄身体；落点始终夹在草坪内。装填时间沿用原版（FIRING 后 3000 帧），单格形态的差异是省一格 + 自动索敌 + 更快的首次预装填（150 帧）+ 90 帧装填动画兜底（避免部分基底/低帧率下 `mLoopCount` 不增加而卡在 LOADING），不是更快的持续输出。
  - 齐射：单格迫击炮一次开火最多锁定 4 个全屏僵尸——先收正在啃自己的，再按 `mPosX` 从左到右补满；每个目标一发 COBBIG，各自带基底载荷。5 个及以上僵尸也只打 4 个。目标 x/row 存在 `mModCobSalvoX/mModCobSalvoRow`，`mModCobSalvoCount` 在 `Fire` 末尾清零。
  - 生存：玉米炮本体 1000 血（原版 300），保证低行/靠前的单格炮被一个普通僵尸贴身时能把第一发打出去；开火后的装填期仍然怕围啃。
- 右键：`Plant::MouseDown` 的 `theClickCount < 0` 分支切换。单格→双格要求右格在界内且没有普通植物/南瓜/飞行植物；双格→单格总是允许。切换立即生效，不影响装填进度。
- 落地规则：种植时若为双格形态，仍按原版清掉右格植物；单格形态只占本格。
- 合并规则：玉米炮可种在投手/豌豆上，基底消失，但两种形态行为不同：
  - 双格加农炮：仍发射原版 COBBIG，不继承基底子弹，避免手动选点/落点语义被继承弹道破坏。
  - 单格迫击炮：炮弹作为「载荷」，落点炸成 N 颗基底子弹。N = ⌈玉米炮弹伤害 / 基底单发伤害⌉，按当前数值：豌豆/寒冰/小喷菇/玉米粒等 20 伤害基底 = 15 颗，卷心菜 = 8 颗，西瓜 = 4 颗；向上取整后总伤害不低于一枚 300 伤害的玉米炮弹。
  - 载荷实现：`Plant::Fire` 给 COBBIG 设置 `mModCobPayload/mModPayloadBase/mModPayloadCount`；`Projectile::UpdateLobMotion` 的 COBBIG 落地分支检测到载荷后调用 `SpawnModCobPayload()`，以炮弹落点为圆心，向四周随机角度生成 N 颗基底子弹（角度 0~2π，速度 3.4~5.6 px/帧），用 `MOTION_STAR` 做杨桃式放射运动，`mDamageRangeFlags=127` 允许跨行命中。子弹的 y 取躯干高度（比脚底高 20px），换算行时补回 20px，否则 `PixelToGridY` 会把躯干高度误判成上一行。落地时不再按同排僵尸重新对中，落点就是爆心。
- 贴右边缘的僵尸：自动索敌的落点会夹在草坪内，不会因为 `mPosX + 提前量` 超出 800 宽画布而把炮弹引出界外。
- 自测：`PVZ_MOD_TEST_COB=1` 在 (4,2) 放双格炮、(2,1) 放单格迫击炮，并直接调用两次 `MouseDown(0,0,-1)` 验证 shrink/expand；`PVZ_MOD_TEST_COB_MORTAR=1` 在 (3,1) 用豌豆基底合并单格炮、row3 x480 放僵尸，验证 15 颗豌豆载荷。日志见 34.3，截图 `docs/evidence/portable-mod-purple-cob-forms.png`、`docs/evidence/portable-mod-purple-cob-payload.png`。载荷子弹改用 `MOTION_STAR` 放射后，命中范围统一放开到 `mDamageRangeFlags=127`，因此可以跨行；实测 `cob_salvo` 的 5 行僵尸都被命中（row0=20、row1=20、row2=16、row3=25、row4=10 次伤害日志）。

### 34.7 合并玉米炮的拼接美术与黄油形态

- 单格迫击炮：`Plant::InitModCobVisuals()` 用基底植物的 `mReanimationType` 建一个头部 reanim（`mModCobHeadReanimID`），把玉米炮本体的 `CobCannon_husk/CobCannon_cob/CobCannon_fuse/CobCannon_blink/anim_face` 隐藏，只留车架与轮子；头部 reanim 设 `mIsAttachment = true`，由 `Plant::Draw` 手动绘制，避免 Board 把它在左上角 `(0,0)` 再画一遍；因为 attachment 不会被 `EffectSystem::Update()` 更新，`UpdateModCobVisuals()` 里每帧手动调用 `aHeadReanim->Update()` 推进头部动画。`Plant::Draw` 按「后层车架 → 基底头部 → 前层车架」画三次：车架 `OverrideScale(0.66, 0.48)`（横向拉长）、左移 8px、下移 53px；头部 `OverrideScale(1.30)`，投手基底 `(-5,-22)`、豌豆基底 `(-20,10)`。玉米炮本体的车架实际分 `CobCannon_log1/log2` 两根木头和 `backwheels/outerwheels` 两组轮子：后层只画 `log2 + backwheels`（log2 的 y 更小，是上面那根木头），前层只画 `log1 + outerwheels`，因此后车架在头部后面、前车架挡住头部下缘，形成「植物坐在车斗里」的层次；整体仍只占一格。这里用 `Reanimation::OverrideScale` 而不是 `Graphics::mScaleX`，因为 `Reanimation::DrawTrack` 只读取 `g->mTransX/mTransY`，不读取 Graphics 的缩放。
- 动画：车身继续走 `UpdateCobCannon` 的原版状态动画（READY 轨道、FIRING 的 `anim_shooting`），头部 `UpdateModCobVisuals()` 在 FIRING 播 `anim_shooting`、其余播 `anim_idle`/`anim_head_idle`；豌豆类因此同时得到玉米炮的开火后坐与基底头部的攻击动作。豌豆基底的原版身体和头部是两个 reanim，拼接时必须取 `anim_head_idle`/`anim_head_shooting`（`anim_idle` 只有茎叶），投手基底用投手自己的 `anim_shooting`。
- 射速：双卡方案下，迫击炮攻击间隔设为加农炮的 1/3。加农炮单次间隔为 206 开火 + 3000 装填 + 90 装填动画 = 3296 帧；迫击炮 `COBCANNON_MORTAR_RELOAD = 803`，合计 206+803+90 = 1099 帧，约 **11 秒一发**（加农炮约 33 秒）。
- 双格加农炮：不拼接，保留完整玉米炮外观；发射的炮弹也固定为玉米炮弹（不换基底贴图），只有爆炸后散射出来的弹才是基底弹。玉米投手基底仍会让玉米炮弹命中时附黄油。
- 玉米投手基底：
  - 单格迫击炮：`SpawnModCobPayload()` 把载荷弹型从 `PROJECTILE_KERNEL` 改为 `PROJECTILE_BUTTER`，N = ⌈300/40⌉ = 8，落地撒 8 颗黄油。
  - 双格加农炮：炮弹设 `mModCobVisualBase=SEED_KERNELPULT`、`mModCobButter=true`；`DoSplashDamage` 对每个被溅射僵尸 `ApplyButter()`，命中后僵尸头上出现黄油并减速。
- 自测：`PVZ_MOD_TEST_COB_ART=1` 在 row1 放 4 个单格迫击炮（豌豆/卷心菜/西瓜/玉米）、row3 放 3 个双格加农炮；`PVZ_MOD_TEST_COB_BUTTER=1` 在 (2,2) 放黄油迫击炮、(5,1) 放黄油加农炮，row1 放铁桶/巨人验证黄油附着。截图 `docs/evidence/portable-mod-cob-art.png`、`docs/evidence/portable-mod-cob-butter.png`、`docs/evidence/portable-mod-cob-salvo.png`。

### 34.8 回归修复：撑杆跳防具、双发精准、1-10 埋伏、阳光限定

- 撑杆跳/小鬼防具：两者的 reanim 都没有 `anim_cone/anim_bucket` 轨道，拾取掉落的头盔不会自动显示。`Zombie::Draw` 在 `DrawReanim` 之后，用 `GetTrackPosition("anim_head1")` 取头部位置，再以 `aHelmDrawX -= mPosX + 19`、`aHelmDrawY -= mPosY + 66` 修正，用 `IMAGE_REANIM_ZOMBIE_CONE1`/`IMAGE_REANIM_ZOMBIE_BUCKET1` 画在头顶；小鬼因为头小，改用 `PvzpDrawImageScaledF(..., 0.62)`，偏移 `mPosX + 12`、`mPosY + 30`。证据图 `docs/evidence/portable-mod-polevaulter-helm.png`。
- 撑杆跳落地碾压：`UpdateZombiePolevaulter()` 的 `aJumpEnds` 分支里，戴防具（`mHelmType != HELMTYPE_NONE`）时取落点格 `PixelToGridXKeepOnBoard(mX, mPosY)` 的 `GetTopPlantAt(..., TOPPLANT_ANY)` 并 `Die()`，同时播 `PARTICLE_PLANTING`。
- 双发精准：`Plant::Fire` 对任意 `SEED_REPEATER`（不再只限「双发种在豌豆上」）设置 `aProjectile->mModPrecise = true`，子弹在 `Projectile::DoImpact` 中绕过防具直接打本体；第二发仍由 `UpdateShooter` 的 `mLaunchCounter == 25` 启动、`UpdateShooting` 的 `mShootingCounter == 1` 实际生成。
- 1-10 埋伏：`Board::Update()` 中 `ModUpdateHiddenAmbush()` 调用曾被编码事故并进注释，已恢复；`mModAmbushReady` 在 `mModAmbushCount > 0` 后置真，首次在行初始化前找不到格子时会重试。
- 阳光限定：`Plant::Fire` 只对 `SEED_PEASHOOTER` 掉阳光；机枪射手的掉币块增加 `mModMergedBase == SEED_PEASHOOTER`，其余豌豆类（寒冰/双发/三线/分裂/左向/机枪未合并）不再掉阳光。

### 34.9 双发射手与豌豆类基底合并

- 问题：双发射手（`SEED_REPEATER`）不能种在已有豌豆射手的格子上，点击后不落地。
- 原因：原版 `Board::CanPlantAt` 只在 `aNormalPlant->IsUpgradableTo(seed)` 时放行；`Plant::IsUpgradableTo` 没有「双发种在豌豆类上」的规则，所以直接返回 `PLANTING_NOT_HERE`。
- 修复：在 `Plant::IsUpgradableTo` 里加规则：`theUpgradedType == SEED_REPEATER`、`REPEATER_PRECISE > 0`、基底是 `SEED_PEASHOOTER/SNOWPEA/THREEPEATER/SPLITPEA/LEFTPEATER` 时返回 true。走原版升级分支：`MouseDownWithPlant` 记录 `mModPendingMergeBase` 后让基底 `Die()`，`Board::AddPlant` 给新双发写 `mModMergedBase/mModMerged`，因此是「基底消失、双发继承其弹型」的合并，而不是两株共存。
- 继承效果：`Plant::Fire` 的合并块按 `mModMergedBase` 映射弹型，例如寒冰基底 → 寒冰豌豆；三线基底改为「一次攻击连续射出 3 枚跟踪精确弹」——3 发都设 `mMotionType=MOTION_HOMING`、`mModRehome=true`、`mModPrecise=true`，可转向任意行、打本体；`UpdateShooter` 对三线基底使用 `REPEATER_THREE_INTERVAL=150` 帧（与豌豆射手一致）。分裂/左向基底仍按双发本体方向，不额外扩行。
- 精确弹：合并后的双发每次射击同时打出**两颗**精确弹（`merged repeater double precise shot`）；单独种植的双发每次射击只有一颗精确弹。精确弹只绕过路障/铁桶等 `mHelmType`，遇到报纸/铁门/梯子等 `mShieldType` 仍先打护盾。
- 三线侧行弹修正：侧行子弹不能用主行 `aOriginY`，否则会画在主行、命中判定也落在主行而「穿过」侧行僵尸；现在侧行 y 用 `aOriginY + (aTargetRow - mRow) * 100`，并把 `Fire` 的 `aOriginX/aOriginY` 显式初始化为 `mX+40 / mY-20`（原先未初始化，部分分支读到 0）。三线射手本体三发也按 `theRow - mRow` 偏移 `aOriginY`，否则上/中两发会从中间行生成。
- 自测脚本：`build/f70/merge_repeater_test.py`（`PVZ_MOD_TEST_REPEATER=1`），只走「基底植物 → 记录 pending → 基底 Die → 新双发」的合并路径；旧的直接叠种钩子已改名为 `PVZ_MOD_TEST_REPEATER_STACK`，不再使用。日志会打印 `cell_seed=7`（该格最终只剩双发射手，基底已消失），证明不是叠种。
- 自测：`PVZ_MOD_TEST_REPEATER` 打印 `CanPlantAt(1,1,repeater)=0 upgradable=1`、`merged plant: 7 inherits base 0`、`repeater merged on peashooter ... merged=1 cell_seed=7`；寒冰基底再打印 `merged plant: 7 inherits base 5`、`snowpea merge upgradable=1 merged=1`、`merged plant fires inherited projectile 1 (base 5)`、`merged repeater double precise shot (base 5)`；三线基底打印 `threepeater merge upgradable=1 merged=1 cell_seed=7`、`merged repeater threepeater burst: 3 homing precise`。跟踪弹现在也会被地面掉落防具拦截（原来只有 `MOTION_STRAIGHT` 检查，三线/合并三线的 `MOTION_HOMING` 会穿过防具直接打僵尸），日志 `dropped armor took 20 damage`。小鬼防具用 `PVZ_MOD_TEST_HELM_IMP=1` 验证，截图 `docs/evidence/portable-mod-imp-helm.png`。
- 机枪射手也能继承三线基底：`Plant::Fire` 对 `mSeedType==GATLINGPEA && mModMergedBase==THREEPEATER` 的每一发都设 `MOTION_HOMING/mModRehome/mModPrecise` 并找全屏最近目标；`FindTargetAndFire` 在本行无目标时允许用上/下行目标触发开火。若基底本身是合并植物（三线基底的双发），`Board::MouseDownWithPlant` 继承它的**有效基底**（`aNormalPlant->mModMergedBase`）而不是 `mSeedType`，所以「三线+双发 → 再种机枪」仍得到三线基底的机枪。自测 `test gatling chain: base=18 merged=1 gatling_base=18`、`gatling threepeater homing shot`。

### 34.11 玉米炮双卡重做（迫击炮 / 加农炮各一张卡）

- 选卡：一次选择 `SEED_COBCANNON` 占 2 个连续卡槽，`SeedChooserScreen::CloseSeedChooser()` 把第一格设为 `mModCobMortarCard=true`（迫击炮），第二格复制成 `false`（加农炮）；选卡界面第二格画成一张带玉米炮弹角标的加农炮卡，不再显示空槽剪影。卡面角标：迫击炮用 `IMAGE_COBCANNON_TARGET`，加农炮用 `IMAGE_REANIM_COBCANNON_COB`。
- 种植：`SeedPacket::MouseDown()` 把 `mCursorObject->mModCardKind` 写成 10（迫击炮）或 11（加农炮）；`Board::CanPlantAt/MouseDownWithPlant` 用它决定占 1 格还是 2 格。`Board::PlantingRequirementsMet()` 对 `PURPLE_CARD_FREE_PLANT` 的紫卡直接返回 true，修复了「玉米炮卡要求场上先有玉米投手、选卡后拿不起来」的问题。
- 合并：两种形态都走基底消失的合并路径；`Plant::Fire` 按 `mModMergedBase` 计算：
  - 迫击炮：COBBIG 作为载荷，落地 `SpawnModCobPayload()` 生成 N = ⌈300 / 基底单发伤害⌉ 颗基底弹，以落点为圆心 360° 放射，可跨行。
  - 加农炮：炮弹外观固定为玉米炮弹；落地爆炸**复用原版玉米炮**（`KillAllZombiesInRadius` 半径 115、行±1、`theBurn=true` 即死，含爆心效果/成就计数），随后额外 360° 散射 `COBCANNON_CANNON_PAYLOAD_COUNT(24)` 颗基底弹。基底只决定散射弹型与黄油（玉米投手基底）。
- 炮弹外观：加农炮固定为玉米炮弹，不再使用 `mModCobVisualBase` 换基底贴图；基底只影响炮弹伤害、黄油效果与爆炸后的散射弹。
- 散射弹继承基底特性：`SEED_REPEATER` 基底的散射弹带 `mModPrecise`；`SEED_THREEPEATER` 基底的散射弹改为 `MOTION_HOMING` + `mModRehome` + `mModPrecise`，会从爆心散开后追踪最近的僵尸。两种形态（迫击炮/加农炮）都生效。
- 右键切换已由 `PURPLE_CARD_COB_FORM_SWITCH=0` 关闭；`mModCobMortar` 仍由卡种在种植时写入。自动索敌不再依赖 `PURPLE_CARD_COB_FORM_SWITCH`，只由 `COBCANNON_MORTAR_AUTO_FIRE` 与 `mModCobMortar` 控制，否则关掉右键后迫击炮不会开火。
- 攻击间隔：迫击炮 `COBCANNON_MORTAR_RELOAD=803`（206+803+90=1099 帧，约 11 秒），正好是加农炮 3296 帧的约 1/3。
- 自测：`cob_cards` 用三线基底分别合并迫击炮与加农炮，日志 `cob payload inherited homing precise (base 18)`、`cob cannon payload armed: base 18 scatter 24 (vanilla explosion)`、`cob cannon explosion fx (blastmark + popcorn + shake)`、`cob payload burst ... count 24 cannon 1`，两形态的散射弹都进入追踪精确状态。
- 自测：`PVZ_MOD_TEST_COB_CARDS=1` 在关卡内用 bank[0]/bank[1] 两张卡分别种 (2,1)、(5,2)，日志 `mortar cursor kind 10`、`mortar plant=... mortar=1`、`cannon cursor kind 11`、`cannon plant=... mortar=0 cells 1/1`；`build/f69/shoot_payload_fast.py cob_cards` 可直接复现。

## 35 游戏内调试面板

- 开关：`ModConfig::DEBUG_PANEL = 1`；默认关闭，按 **F1** 显示/隐藏。面板绘制在 `DrawGameObjects()` 之后，半透明黑底，位置 `Rect(6, 246, 400, 160)`（测试机 150% DPI 下可见，不遮住种子栏）。
- 面板内容：阳光/关卡/植物数/僵尸数、鼠标屏幕坐标与格子坐标、鼠标所在格植物名与血量、下一只刷怪类型、秒冷却/无敌开关状态、热键提示。
- 热键：
  - F1 开关面板；
  - F2 `mSunMoney += 1000`；
  - F3 在鼠标所在行 `AddZombieInRow` 刷一只当前类型僵尸；
  - F4 循环切换刷怪类型（普通/旗帜/路障/撑杆/铁桶/报纸/铁门/橄榄球）；
  - F5 清空场上所有僵尸（`DieNoLoot`）；
  - F6 秒冷却：每帧把种子栏所有卡 `mRefreshCounter=0/mRefreshing=false/mActive=true`；
  - F7 植物无敌：每帧把每株植物血量回满；
  - F8 直接过关：`mLevelComplete=true`、`mBoardFadeOutCounter=1`。
- 实现位置：`Board.h` 的 `mModDebugPanel/mModDebugInstantReload/mModDebugInvincible/mModDebugSpawnType` 与 `DrawModDebugPanel/UpdateModDebugPanel`；`Board::KeyDown` 开头的 `DEBUG_PANEL` 分支；`Board::Update` 开头调用 `UpdateModDebugPanel()`；`Board::Draw` 末尾调用 `DrawModDebugPanel()`。
- 自测：`build\f69\shoot_payload_fast.py debug` 进入 `PVZ_MOD_TEST_COB_ART` 关卡，依次按 F2/F3/F6/F7/F1/F1；截图存 `build\logs\r3purple2_debug\g01_f2.png`…`g06_f1on.png`，证据图 `docs/evidence/portable-mod-debug-panel.png`。实测阳光 3000→4000、僵尸 10→11、秒冷却 ON、无敌 ON、F1 隐藏/显示正常。

## 36 锤僵尸：波次加速、Z/X 挥锤与戴夫提示
- 波次间隔 `ModConfig::WHACK_A_ZOMBIE_WAVE_INTERVAL = 1000` 帧（原版 2000），`Challenge::WhackAZombieSpawning` 用它重置 `mZombieCountDown`，僵尸波次约快一倍。
- 每次冒出的僵尸数量乘 `ModConfig::WHACK_A_ZOMBIE_ZOMBIE_MULTIPLIER = 6`，上限 `WHACK_A_ZOMBIE_MAX_PER_BURST = 60`（普通 1~3 只 → 6~18 只，最后一波 20 只 → 60 只）；该倍率独立于设置面板的全局僵尸数量倍率。同一座墓碑可连续冒出多只，不再受墓碑数量限制。
- 键盘 `Z`/`X`（大小写均可）在锤僵尸关卡代替鼠标左键：`Board::KeyDown` 取当前鼠标相对棋盘坐标，调用 `Challenge::MouseDownWhackAZombie`，与鼠标点击完全同一路径；鼠标位置仍需对准僵尸。
- 戴夫提示：关卡开始时 `Challenge::WhackAZombieUpdate` 调 `CrazyDaveEnter()` → `CrazyDaveTalkMessage("点僵尸挥锤，Z / X 也行！{SHOW_HAMMER}{MOUTH_BIG_SMILE}{NO_SOUND}")`，戴夫举起锤子并微笑；提示期间 `Board::Update` 直接返回，暂停阳光/僵尸/波次，直到玩家点击或按空格/回车关闭，或 900 帧后自动关闭。
- 自测：`PVZ_MOD_TEST_WHACK=1` 在启动时直接进入锤僵尸关卡，`build/f69/whack_test.py` 截图到 `build/logs/whack/`；证据图 `docs/evidence/portable-mod-whack-a-zombie.png`（高密度波次）、`docs/evidence/portable-mod-whack-dave-hint.png`（戴夫提示）。

## 34.10 星星果穿透与首次精确
- ModConfig::STARFRUIT_DAMAGE = 25（原版 20）、STARFRUIT_PIERCE_HITS = 4：星星果每颗子弹最多命中 4 个僵尸（含第一发）。
- StarFruitFire() 给每颗 PROJECTILE_STAR 设置 mModPierceHitsLeft = 4、mModFirstHitPrecise = true、mModDamageOverride = 25。
- Projectile::DoImpact()：第一次命中时把 aPreciseHit 置真（与 mModPrecise 同样的绕甲规则，橄榄球除外）；后续命中恢复普通结算。伤害读取 mModDamageOverride，没有覆盖时用原版弹道伤害。
- Projectile::CheckForCollision() 的星星分支记录 mModLastZombieHit，同一只僵尸只结算一次；DoImpact() 末尾按 mModPierceHitsLeft 递减决定继续飞还是 Die()。
- 地面掉落防具：星星弹的 MOTION_STAR 也纳入防具拦截；防具在子弹与目标之间时先扣防具 25 血，星星弹继续飞且不消耗穿透次数。拦截方向按 mVelX 判断（星星果有向左/向上/向右上的子弹）。
- 自测钩子 PVZ_MOD_TEST_STAR：星星果 (6,2)，row2 左侧 3 只普通僵尸 + 一件掉落路障；日志 dropped armor took 25 damage，随后僵尸命中 pierce left 4→3→2，证明打防具不消耗穿透。证据图 docs/evidence/portable-mod-starfruit-pierce.png。

### 掉落防具受击反馈
- GridItem 新增 mModMaxHealth（掉落时记录）与 mModHitFlash（受击闪红 6 帧）。
- Board::ModDamageDroppedArmor() 受击时播放 FOLEY_SPLAT、在防具位置生成 PARTICLE_PEA_SPLAT，并设置闪红。
- GridItem::Draw 按 mGridItemCounter / mModMaxHealth 切换 IMAGE_REANIM_ZOMBIE_CONE1/2/3 与 BUCKET1/2/3（>66% 完好、33%~66% 中度、<=33% 重度）。
- 证据图 docs/evidence/portable-mod-dropped-armor-damage.png。

### 仙人掌加强
- ModConfig::CACTUS_LAUNCH_RATE = 100（原版 150 帧）。
- ModConfig::CACTUS_REFLECT_DAMAGE = 20：Zombie::EatPlant() 中仙人掌每被啃一口，对啃食者先扣头盔再扣本体 20 伤害，日志 cactus reflect。反伤按「啃咬」结算，不是每帧。

- 攻击间隔：ModConfig::STARFRUIT_LAUNCH_RATE = 125（原版 150 帧，小幅加快）。

### 卷心菜投手加强
- 种植冷却：ModConfig::CABBAGEPULT_REFRESH_TIME = 300 毫秒（原版 750）。
- 生命值：ModConfig::CABBAGEPULT_PLANT_HEALTH = 600（原版 300），PlantInitialize 的 SEED_CABBAGEPULT 分支应用。

- 卷心菜卸甲：CABBAGE_KNOCKS_HELM 仍生效，但排除 HELMTYPE_FOOTBALL（橄榄球头盔不会被一击卸下）。
- 星星果穿透：STARFRUIT_PIERCE_HITS 由 4 下调为 3。

- 埋伏暂停：ModUpdateHiddenAmbush() 从 Board::Update() 开头移到 mPaused 返回之后，暂停时不计时、不刷怪，已出土的埋伏僵尸也随全局暂停冻结。
- 埋伏倍率：ModConfig::AMBUSH_ZOMBIE_MULTIPLIER=1 时，每个埋伏点一次生成 max(1,mZombieCountMultiplier) 只僵尸（跟随设置面板的僵尸数量倍率）。

- 埋伏种类：LawnApp::mAmbushZombieType（0 随机，1 小鬼，2 普通，3 路障，4 铁桶，5 报纸，6 橄榄球，7 撑杆跳），注册表 AmbushZombieType；NewOptionsDialog 新增第三根滑条（260 位置），下拉即选。
- ModAmbushFire 按该值固定生成同一种僵尸；0 时仍从 5 种老类型随机。

### 启动器（PvZModLauncher）
- 新增 `tools/launcher/PvZModLauncher.cs`，编译为 `build/windows/dist/PvZModLauncher.exe`。
- 启动器设置僵尸数量倍率（1~10）、血量倍率（1~10）、埋伏僵尸种类（随机/小鬼/普通/路障/铁桶/报纸/橄榄球/撑杆跳），保存到游戏目录 `pvz-mod.ini`。
- 游戏 `LawnApp::ReadFromRegistry()` 末尾读取 `pvz-mod.ini`，优先级高于注册表；
- `NewOptionsDialog` 暂时不再把三条僵尸滑条加入界面，按钮布局恢复为 278/312/346/396。

- 埋伏数量：LawnApp::mAmbushCountMultiplier（1~10，默认 1），启动器滑条 / pvz-mod.ini 的 AmbushCount 控制；ModAmbushFire 不再使用 mZombieCountMultiplier。

- 埋伏种类改为多选：pvz-mod.ini 使用 AmbushTypeMask（bit0 小鬼、bit1 普通、bit2 路障、bit3 铁桶、bit4 报纸、bit5 橄榄球、bit6 撑杆跳），启动器用 7 个复选框；全不选时 ModAmbushFire 直接跳过并打印 no zombie type selected。

- 存档：`SyncPlantTailPortable` 末尾同步 `mModMergedBase/mModMerged/mModCobMortar`；读取后若为合并迫击炮则调用 `InitModCobVisuals()`，退出再进不会退回两格车架或丢头。

### 34.12 忧郁菇：8 方向短射程喷菇弹

- 单独种植：不再打 3×3 范围伤害，改为每次攻击向 0°/45°/…/315° 八个方向各发一颗小喷菇弹；射程 1 格（80px），超过后立即消失，非群伤、`mModPrecise` 精确伤害。攻击频率与原来一致：一轮仍是 4 次（`UpdateShooting` 的 126/98/70/42 帧）。
- 合并大喷菇基底：同时执行原版 `DoRowAreaDamage(20, 2U)` 和八方向喷菇弹，两种攻击都保留。
- 合并其他基底（豌豆/投手等）：仍走原有「继承基底子弹」逻辑。
- 实现：`Plant::FireGloomPuffs()` 生成 8 颗 `PROJECTILE_PUFF`，`MOTION_STAR` 斜向飞行；`Projectile::UpdateNormalMotion()` 用起点距离 80px 判定消失并动态更新命中行，保证斜向弹能打相邻行。
- 测试钩子 `PVZ_MOD_TEST_GLOOM_PUFF=1`，截图 `docs/evidence/portable-mod-gloom-puff.png`。

### 36. 图鉴与种子卡说明

- 图鉴正文来自 `properties/LawnStrings.txt` 的 `[PLANT]_DESCRIPTION`，图鉴标题和费用/冷却自动读取 `PlantDefinition`；种子卡悬停提示来自 `[PLANT]_TOOLTIP`。
- 本批改写 28 种有行为改动的植物（豌豆、双发、寒冰、大嘴花、小喷菇、阳光菇、大喷菇、墓碑吞噬者、魅惑菇、胆小菇、冰川菇、睡莲、窝瓜、三线、缠绕水草、火爆辣椒、仙人掌、星星果、磁力菇、卷心菜投手、金盏花、机枪、忧郁菇、香蒲、钢地刺、玉米炮、咖啡豆、坚果），统一使用简短、可读的说明，避免原版 `{KEYWORD}/{FLAVOR}` 统计格式。
- 加载顺序：`PvzpStringListReadFile()` 现在优先读取 exe 同目录的 `properties/LawnStrings.txt`（UTF-16/UTF-8 由 `Buffer::ToUTF8String` 处理），读不到才回退到 `main.pak`。因此修改文本只需替换运行时 properties 文件，不必重打 pak。
- 测试钩子：`PVZ_MOD_TEST_ALMANAC=<SeedType>` 在关卡初始化时直接打开对应植物的图鉴页。

### 34.13 模仿者：种在植物上掉复制卡

- 模仿者可以种在已有普通植物上，**基底植物保留**；模仿者播放原版 `anim_explode` 变身动画，动画结束后自身消失。
- 消失时在 `(mX+40, mY+40)` 掉落一张 `COIN_USABLE_SEED_PACKET` 复制卡：卡面使用被模仿植物的种子卡，费用固定显示 **125**（不随原植物价格变化）。
- 复制卡掉在地上可拾取，存在 3600 帧；拾取后种到空格时扣 125 阳光，种出的是被模仿植物本体（不是模仿者）。
- 实现：`Coin::mModCardKind=4 / mModCardCost`、`DrawSeedPacket` 的 `theCostOverride`、`Plant::ImitaterMorph()` 改为 `AddCoin`；种植入口在 `Board::MouseDownWithPlant` 处理「模仿者种在植物上」与「可用卡付 125」。
- 测试钩子 `PVZ_MOD_TEST_IMITATER=1`：在 (2,1) 放豌豆基底 + 模仿者，日志 `imitater morph dropped copy card for seed 0`；截图 `docs/evidence/portable-mod-imitater-card.png`。
- 复制合并植物：模仿者会把目标的 `mModMerged/mModMergedBase/mModCobMortar` 一并记录到复制卡；拾取种下时重新套用这些字段，因此种出来的仍是同一个合并植物（玉米炮还会重建拼接外观）。

### 34.14 僵尸特性：舞王免疫、扶梯/巨人碾压

- 舞王僵尸在原地跳舞（`DANCING_IN`、`SNAPPING_FINGERS*`、`WALK_TO_RAISE`、`RAISE_LEFT_1/2`）期间免疫 `TakeDamage` 与 `TakeHelmDamage`；`DANCING_LEFT` 走路阶段不免疫。实现：`Zombie::IsDancingInPlace()`。
- 扶梯僵尸持梯（`PHASE_LADDER_CARRYING`）时直接碾过同排普通植物：`Zombie::ModCrushPassingPlants()` 对重叠 ≥10px 的植物 `Squish()`；跳过 WALLNUT/TALLNUT/PUMPKINSHELL 与地刺类，遇到坚果仍走原版放梯子逻辑。
- 巨人/红眼巨人行走时同样碾过普通植物；`CanTargetPlant()` 对巨人只放行坚果与地刺，因此遇到坚果/地刺才会停下攻击，其余直接碾过。
- 测试钩子 `PVZ_MOD_TEST_ZOMBIE_SPECIAL=1`：row1 扶梯、row2 巨人、row3 舞王；证据图 `docs/evidence/portable-mod-zombie-special.png`。

## 37. 关卡扩展：5-10 整列传送带与第六章

- `GameConstants.h` 的 `ADVENTURE_AREAS` 改为 6，冒险关卡总数变 60。
- 5-10（第 50 关）不再触发僵王博士：`IsFinalBossLevel()` 与相关判断移到第 60 关。
- 5-10 改为传送带关卡，卡池为花盆/西瓜投手/南瓜罩/金盏花/咖啡豆/火爆辣椒；沿用排山倒海的整列种植逻辑（`GAMEMODE_CHALLENGE_COLUMN` 与 level 50 共用）。
- 第六章 6-1..6-9 使用黑夜屋顶背景（`BACKGROUND_6_BOSS`），僵尸表复用第五章并做 `level-10` 映射。
- 6-1..6-9 过关不奖励新植物：`GetAwardSeedForLevel()` 对 level>50 返回 `SEED_NONE`，奖励页改为钱袋（+500 阳光币）。
- 6-10 仍保留原僵王博士逻辑在 level 60；屋顶黑夜 5 轮生存按用户要求稍后实现。
- 5-10 节奏：首波倒计时 600 帧（6 秒，原 1800），波间间隔 750 帧；僵尸点数按排山倒海规则 ×6，30 波。
- 5-10 出怪沿用排山倒海：第 5/15/25 波各加 10 只扶梯，第 8/18/28 波各加 10 只小丑，第 19 波 3 只巨人、第 29 波 5 只巨人；另外每 3 波追加 1 只巨人，提高巨人权重。
- 5-10 暂时取消整列种植，按普通单格种植，先让玩家手动试玩；`MouseDownWithPlant` 与 `CursorObject` 的 level50 整列分支已移除。
- 5-10 旧存档暂不读取（`TryLoadGame` 对 level50 返回 false），避免传送带/卡槽结构变化导致闪退。
- 5-10 传送带卡池：花盆、冰瓜投手、南瓜罩、金盏花、火爆辣椒、高坚果；金盏花权重由 15 提高到 40。
- 5-10 传送带出卡速度：`CONVEYOR_5_10_CARD_FRAMES` 由 300 改为 75（新卡出现间隔再快一倍）。
- 5-10 卡牌在传送带上的滑动速度：`CONVEYOR_5_10_BELT_SPEED=1`（原 4 帧/像素，现每帧移动 1 像素）。
- 5-10 BGM 使用 `MUSIC_TUNE_CONVEYER`，与 1-10、2-10、3-10 相同；`LawnApp::IsNight()` 不再包含 50 关，第六章 51–60 关为黑夜。
### 冰瓜投手加强

- 直击命中：额外 `HitIceTrap(120)`，冻结 1.2 秒。
- 溅射命中：只 `ApplyChill(false)` 减速，不冰冻；溅射伤害仍按原版 1/3。
- 常量：`WINTERMELON_FREEZE_FRAMES=120`、`WINTERMELON_SPLASH_SLOW=1`。
### 屋顶灰烬与高坚果

- 灰烬植物（樱桃炸弹/火爆辣椒/毁灭菇）在屋顶不需要花盆，`CanPlantAt` 的 `PLANTING_NEEDS_POT` 对这三种豁免。
- 高坚果不会被扶梯/巨人的“直接碾压”秒杀；`ModCrushPassingPlants` 跳过坚果类。
- 巨人对高坚果改为每次砸击扣 1800 血（不再 `SquishAllInSquare` 秒杀），所以高坚果能扛多次但仍会被巨人打死。
### 6-1 僵尸种类

- `Board::IsZombieAllowedOnLevel()` 对第 51 关额外放行 `ZOMBIE_PAIL`（铁桶）、`ZOMBIE_DOOR`（铁门）、`ZOMBIE_GATLING_HEAD`（机枪豌豆僵尸）。
- 该豁免在 `mStartingLevel`/`mPickWeight` 检查之前，因此机枪豌豆僵尸的 `mStartingLevel=99` 不会挡住它。

## 38. 6-5：黑夜屋顶种子雨

- 6-5（level 55）为黑夜屋顶，使用 4-10 的暴雨特效；只复用雨滴/雨声绘制，不把 level 55 当作 `IsStormyNightLevel()`，以免被当成传送带关卡跳过选卡。
- 6-5 使用种子槽选卡：选卡界面给玩家 4 个自选槽；进入关卡后固定为 3 张土豆地雷 + 3 张大嘴花（共 10 槽），固定卡 0 费。
- 天空每 500~900 帧掉落一张可用种子卡：花盆、杨桃、毁灭菇、路灯花、高坚果；空投卡 `mModFreeSeedCard=true`，拾取后种植不消耗阳光（`Challenge::UpdateRainingSeeds65()`）。
- 僵尸池仅扶梯僵尸、矿工僵尸、撑杆跳僵尸、小丑僵尸；`Board::AddZombieInRow()` 对 6-5 把其他类型随机替换成这四种（`Board::CanZombieSpawnOnLevel` level 55 分支）。

### 34.17 6-5/6-10 选卡前戴夫对话

- 6-5 与 6-10 在选卡界面绘制戴夫立绘（`REANIM_CRAZY_DAVE`，0.55 缩放）与对话黑框；点击任意位置关闭对话后才可操作选卡。
- 6-5 台词：怎么感觉要打一场…战 / 天上好像掉星星下来了。
- 6-10 台词：有个…大的僵尸快要爬上屋顶了 / 天上又掉下来了个新植物？ / …说它种在空地上会变成炸弹。 / 种在植物上会得到相同的植物，可以种在任何地方。
- 汉化字体缺字用省略号代替；6-10 初始阳光 500。

### 34.18 冰车僵尸被地刺扎破轮胎后不死

- 根因：`ZamboniDeath` 每次收到 `DAMAGE_SPIKE` 都会重设 `mFlatTires`、`mPhaseCounter=280` 并重播爆胎动画，地刺/钢地刺的持续伤害把死亡动画反复重置，冰车永远停在濒死状态。
- 修复：`ZamboniDeath` 在 `DAMAGE_SPIKE` 分支若 `mFlatTires` 已为真直接返回，只允许第一次扎破触发死亡流程。

## 37. 猫尾草种植限制与基础卡冷却

- 猫尾草不再要求泳池/莲叶：`Board::CanPlantAt` 删除非泳池拒绝分支；`aUnderPlant` 为花盆且无普通植物时直接返回 `PLANTING_OK`。草坪空格、花盆、泳池均可用。
- 基础卡冷却（`ModConfig.h`）：`PEASHOOTER_REFRESH_TIME=500`、`SUNFLOWER_REFRESH_TIME=500`、`WALLNUT_REFRESH_TIME=1500`、`CHERRYBOMB_REFRESH_TIME=2500`（原 750/750/3000/5000 ms）。
- 测试钩子 `PVZ_MOD_TEST_CATTAIL=1` 打印 `pea=500 sunflower=500 wallnut=1500 cherry=2500`，并验证草坪/花盆 `CanPlantAt=PLANTING_OK` 且实际 `AddPlant` 成功。

## 38. 1-1~1-4 出怪与 1-5 传送带

- `Board::PickZombieWaves` 对冒险 1-1~1-4 先按设置倍率计算，再折算为固定 2.0 倍（与设置面板倍率无关）。
- `Board::ModSetupHiddenAmbush` 对 1-1~1-4 直接 `return`，埋伏池清空。
- 1-5：`ModConfig::CONVEYOR_1_5_CARD_FRAMES=250`、`CONVEYOR_1_5_BELT_SPEED=2`；`Challenge::UpdateConveyorBelt` 与 `SeedBank::UpdateConveyorBelt` 按 level 5 应用。
