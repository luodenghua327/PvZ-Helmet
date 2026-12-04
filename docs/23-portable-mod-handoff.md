# PvZ 改版（PvZ-Portable 分支）开发交接文档

> 给"下一个会话/AI/人"看的：这份文档说明这个改版是什么、代码在哪、怎么编译测试、已经做了什么、还剩什么、以及踩过哪些坑。
> 更新于 2026-11-23。配套文档：`docs/22-portable-mod-build.md`（每项改动的详细章节）、`docs/design/31-decisions.md`（决策记录 D-01…D-54）。

## 1. 这是什么

在 **PvZ-Portable**（`third_party/PvZ-Portable`，C++/SDL 的《植物大战僵尸》移植版）上做**只改代码**的改版：

- 不改 `main.pak`、不改原版美术（唯一例外：`data/tanglekelp.png` 是代码侧新加的派生资源，见 §8）
- 只通过 `src/ModConfig.h` 的开关 + 各处 `[PVZ-MOD]` 代码块实现新玩法
- 旧的 Godot 重写版 `game2/` 已**冻结保留**，不再作为主线
- 发布目标：Windows 先行，Android 后续；不打包（用户明确要求不跑 `tools/pack-game.ps1`）

## 2. 目录地图

| 路径 | 作用 |
|---|---|
| `third_party/PvZ-Portable/src/ModConfig.h` | **所有改版开关/常量（141 个）**，0 = 关闭该改动 |
| `third_party/PvZ-Portable/src/ModConfig.cpp` | 启动时把开关状态打印成 `[PVZ-MOD] ...` 日志 |
| `third_party/PvZ-Portable/src/Lawn/*.cpp` | 主体改动点：`Plant.cpp`（植物行为）、`Zombie.cpp`（僵尸/防具）、`Board.cpp`（棋盘/钩子/卡牌）、`Projectile.cpp`（弹道）、`Coin.cpp`（金币/卡）、`GridItem.cpp`（防具掉落/回血地砖） |
| `third_party/PvZ-Portable/src/const/ConstEnums.h` | 新枚举（如 `GRIDITEM_HEAL_TILE = 15`） |
| `tools/pvz-mod-build.ps1` | 编译脚本（CMake + MSVC） |
| `build/windows/cmake/pvz-portable.exe` | 编译产物（**不能直接在这跑**，缺 properties/） |
| `build/windows/testrun/` | 测试运行目录（有 main.pak + properties + data） |
| `build/windows/dist/` | 交付目录（用户实际玩的，最新 exe 复制到这里） |
| `build/fNN/patch_*.py` | 每个功能的补丁脚本（Python 字符串替换，可回看某功能具体改了哪几行） |
| `build/fNN/shoot_*.py` | GUI 自动化自测脚本（截图 + 日志断言） |
| `build/logs/r3*/` | 自测产生的截图与 err.txt 日志 |
| `docs/22-portable-mod-build.md` | **功能文档主索引**（§1–§34，每节=一个功能） |
| `docs/evidence/` | 证据图（每个功能一张 png） |

## 3. 编译

```powershell
cd D:\PvZModified
# 必须：先刷新所有源码时间戳，否则 CMake 增量判断会漏编
Get-ChildItem third_party\PvZ-Portable\src -Recurse -Include *.cpp,*.h | ForEach-Object { $_.LastWriteTime = Get-Date }
powershell -NoProfile -ExecutionPolicy Bypass -File tools\pvz-mod-build.ps1 *> build\logs\build_xxx.log
Select-String -Path build\logs\build_xxx.log -Pattern 'error C|error LNK|构建成功'
```

成功输出形如 `构建成功：D:\PvZModified\build\windows\cmake\pvz-portable.exe（8.4 MB）`。

**改源码只能用 write 工具或 Python（UTF-8 无 BOM / newline=''）**，禁止 PowerShell `-replace` / `Set-Content` / `WriteAllText` 直接改 C++ 源码（会把中文注释变乱码、把 `constexpr` 粘进注释，本会话踩过一次，需按 GB18030 反推才救回）。

## 4. 运行与自测

- 运行目录必须是 `build\windows\testrun\`（或 dist），否则报 `Resource file not found: properties/resources.xml`
- 启动前先杀残留进程：`Get-Process pvz-portable -ErrorAction SilentlyContinue | Stop-Process -Force`（否则 `FindWindowW` 会命中旧窗口，截图全错）
- 测试钩子通过环境变量开启，形如 `PVZ_MOD_TEST_XXX=1`（完整清单 §7），只在测试代码里生效
- 常用基础环境变量：
  - `PVZ_MOD_WINDOWED=1` 窗口模式
  - `PVZ_MOD_TESTLEVEL=2` 关卡覆盖（2=1-2 白天草地，22=3-2 泳池）
  - `PVZ_MOD_TESTSUN=3000` 初始阳光覆盖
  - `PVZ_MOD_TEST_NOSAVE=1` 用独立测试存档（`userdata/test_game*.v4`），**不碰玩家存档**；不加这个会弹"继续游戏?"对话框
- GUI 自动化要点（`build/f*/shoot_*.py`）：
  - 窗口 816×639，客户区实际 801×602
  - 点击坐标必须每次用 `GetClientRect` + `ClientToScreen` 重算原点（窗口边框约 47,70；用 `GetWindowRect` 会全错位）
  - 点"冒险模式"后要等**开场过场动画**（`wait_for('test ... setup')` 后再 `sleep(12~16)`）否则点了没反应
  - 截图用 `GetDC(hwnd)` + `BitBlt` 截客户区（比 PrintWindow 偏移小）

## 5. 已实现功能总览（按 docs/22 章节）

| 章节 | 内容 | 关键常量前缀 |
|---|---|---|
| §1–§12 | 基础批次：初始阳光、豌豆射手/D 阳光、向日葵阳光弹、寒冰/双发阳光、坚果/高坚果反伤、火炬树桩、花盆回血、海蘑菇回血、杨桃掉阳光、大蒜减速、仙人掌打防具、地刺打防具 | `ADVENTURE_*` `PEASHOOTER_*` `SUNFLOWER_*` `WALLNUT_*` `TALLNUT_*` `TORCHWOOD_*` `FLOWERPOT_*` `SEASHROOM_*` `STARFRUIT_*` `GARLIC_*` `CACTUS_*` `SPIKEWEED_*` |
| §13–§15 | 路障/铁桶头盔血量与掉落机制、掉落防具可被植物打掉、路障吸引植物 | `CONE_*` `BUCKET_*` |
| §16 | 第二批植物：土豆雷（立即武装/右键引爆/炸防具）、金盏花清屏给金币、磁力菇吸铁消化出币、大喷菇打防具 | `POTATOMINE_*` `MARIGOLD_*` `MAGNET_*` `FUMESHROOM_*` |
| §17 | 第三批：阳光菇叠种/长大、小喷菇长大爆发、胆小菇（远距攻速/恐惧掉阳光/死亡掉阳光）、双发射手（独立加速 / 精确双发 / 精确三线双发） | `SUNSHROOM_*` `PUFFSHROOM_*` `SCAREDY_*` `REPEATER_*` |
| §18 | 寒冰溅射、投手打防具、炸弹/辣椒炸防具、玉米黄油减速 | `SNOWPEA_SPLASH_*` `MELON_KNOCKS_HELM` `CORN_BUTTER_SLOW` `CHERRYBOMB_*` `JALAPENO_*` |
| §19 | 大嘴花吃戴甲僵尸 / 土豆雷炸防具 / 卷心菜投手（5 次限制 + 右键大卷心菜） | `CHOMPER_*` `CABBAGEPULT_*` |
| §20 | 三线射手：三颗全向追踪豌豆 + 优先无甲 | `THREEPEATER_*` |
| §21 | 阳光菇/小喷菇长大换形态（小喷菇用缩放，无大形态美术） | `SUNSHROOM_VANILLA_GROW` `PUFFSHROOM_GROWN_SCALE` |
| §22 | 胆小菇完整恐惧形态（用原版状态机做判定源） | `SCAREDY_FEAR_FORM` |
| §23 | 窝瓜砸完回卡（旧方案，已默认关闭 `SQUASH_RETURN_CARD=0`） | `SQUASH_CARD_*` |
| §24 | 睡莲：接触僵尸立刻同归于尽（后用缠绕水草动画） | `LILYPAD_SUICIDE` `LILYPAD_KELP_ANIM` |
| §25 | 窝瓜空闲 1800 帧掉免费卡（砸罐子式 coin） | `SQUASH_IDLE_*` |
| §26 | 缠绕水草：周期拖僵尸下水 + 缠绕水面防具并挡僵尸 | `TANGLEKELP_*` |
| §27 | 墓碑吞噬者：留下回血地砖（+50 血/100 帧，寿命 6000 帧） | `GRAVEBUSTER_*` `HEAL_TILE_*` |
| §28 | 魅惑菇：被魅惑僵尸啃咬伤害 ×5 | `CHARMED_ZOMBIE_DAMAGE_MULT` |
| §29 | 咖啡豆：唤醒 + 让阳光菇/小喷菇立刻长大 | `COFFEEBEAN_*` |
| §30 | 金盏花/磁力菇金币结算细化 | `MARIGOLD_STRIP_ARMOR` `MAGNET_*` |
| §31 | 金盏花产卡：支援卡（一行齐射投掷物）/ 玉米炮弹卡 / 灰烬组合包（3 张，同种 ≤2） | `MARIGOLD_CARD*` `SUPPORT_CARD_*` `ASH_BUNDLE_*` |
| §32 | 隐藏突袭：最右 4 列随机 2–5 格，延时 24–60 秒从土里冒僵尸（墓碑动画），整局持续；格子上的植物被秒杀（带音效/粒子/阳光结算） | `AMBUSH_*` `HIDDEN_AMBUSH` |
| §33 | 大嘴花防具机制：无甲瞬咬；有甲进消化、累计防具 HP ≥ 6000 撑死，原地留下防具堆（未出土土豆雷实体 + 缠绕水草藤蔓），可被啃/可铲 | `CHOMPER_ARMOR_*` `CHOMPER_PILE_*` |
| §34 | **紫卡合并体系**：紫卡可独立种植；种在豌豆/蘑菇/投手基底上合并继承子弹与产出（机枪射手 + 阳光币、香蒲追踪、钢地刺吸铁回血、冰瓜原样）；忧郁菇/玉米加农炮相关常量与测试钩子也已存在（`COBCANNON_*`、`GLOOM` 钩子），但最近一次部署以紫卡框架为主，需回归确认 | `PURPLE_CARD_*` `GATLING_MERGE_*` `SPIKEROCK_*` `COBCANNON_*` |

## 6. ModConfig 常量怎么找

141 个常量全在 `third_party/PvZ-Portable/src/ModConfig.h`，命名规范是「植物名_行为_数值」，例如：

- `PEASHOOTER_SUN_PER_ATTACK = 25`：豌豆每次攻击掉 25 阳光
- `CHOMPER_ARMOR_HP_LIMIT = 6000`：大嘴花累计吃掉多少防具血撑死
- `AMBUSH_DELAY_MIN_FRAMES = 2400`：埋伏最短延时（游戏 100 帧/秒）

法则是：**0 或 =1 的开关常量控制功能开关，其余是数值**。改数值不需要动代码，重新编译即可（注意 §3 的时间戳刷新）。

## 7. 测试钩子清单（环境变量）

基础：`PVZ_MOD_WINDOWED` `PVZ_MOD_TESTLEVEL` `PVZ_MOD_TESTSUN` `PVZ_MOD_TEST_NOSAVE` `PVZ_MOD_AUTO_PLANT_SUNFLOWER` `PVZ_MOD_AUTO_SUNSHOT`

功能自测（每个都会布置一个场景并打印 `[PVZ-MOD] test xxx setup`）：

```
PVZ_MOD_TEST_AMBUSH    ARMORDETAIL   BATCH3   BATCH4   BATCH5   BATCH6   BATCH7
PVZ_MOD_TEST_BIGCABBAGE  CARDS   CHOMPER   CHOMPERPILE   COFFEE   CONE   ICE
PVZ_MOD_TEST_GLOOM   GRAVEBUSTER   HYPNO   LILYPAD   POLE   PURPLE   REPEATER
PVZ_MOD_TEST_SPIKEROCK   SQUASH   SQUASHIDLE   SUNPLANTS   TANGLEKELP   THREEPEATER   WAVE2
PVZ_MOD_TEST_COB   COB_ART   COB_BUTTER   COB_EAT   COB_MORTAR   COB_SALVO
```

某些钩子支持取值（如 `PVZ_MOD_TEST_AMBUSH=vis` 用可见列生成便于截图），详情看 `Board.cpp` 里对应 `SDL_getenv` 块。

## 8. 代码侧派生资源

- `build/windows/dist/data/tanglekelp.png`（64×44）：从"缠绕水草捆住僵尸"的画面里抠出来的藤蔓贴图，用于大嘴花防具堆的外观。
- 加载方式：`mApp->GetSharedImage("data/tanglekelp.png")`（失败回退 `images/tanglekelp.png`），代码在 `Plant::DrawArmorPile()`。
- 部署时**必须**把这个 png 一起复制到 `dist/data/` 和 `testrun/data/`，否则防具堆没有藤蔓。

## 9. 当前状态与待办

已完成并部署（截至 2026-11-23 15:48 的 `build\windows\dist\pvz-portable.exe`）：

- 上面 §5 表格中的全部功能（每项都有 `[PVZ-MOD]` 日志 + 截图证据）
- 紫卡：框架 + 机枪射手 + 香蒲 + 钢地刺 + 冰瓜确认

待办/待确认：

1. **合并后的外观**：目前是"基底消失、只显示紫卡本体"。三个候选方向未定：①保持现状 ②两个植物叠着显示 ③基底外观 + 紫卡角标。做玉米加农炮双格形态前需要用户确认。
2. **忧郁菇合并、玉米加农炮**：`ModConfig.h` 里已有 `COBCANNON_CARD_SLOTS`、`PURPLE_CARD_COB_FORM_SWITCH`、`COBCANNON_MORTAR_*` 等常量，`Board.cpp` 里有 `PVZ_MOD_TEST_COB` / `COB_MORTAR` / `COB_SALVO` / `test gloom` 钩子与 `merged gloom-shroom volley`、`cob cannon expanded/shrunk` 等日志 → **代码层面像是已实现**，但后续会话应先跑一遍这些钩子做回归，再决定是否补文档/修 bug。
3. 文档：§34 之外，忧郁菇/玉米加农炮的具体行为表与证据图需要补齐（若回归通过）。
4. 打包：用户明确说过**不用打包**，不要跑 `tools/pack-game.ps1`。

## 10. 本会话踩过的坑（务必避免）

1. **用 PowerShell 正则改 C++ 源码** → 中文注释乱码 + `constexpr` 被粘进注释 → `error C2065/C2039`。只能用 write / Python 写源码。
2. `ModConfig.h` 的常量必须写在 `namespace ModConfig { ... }` **里面**，写到右花括号之后会得到 `不是 "ModConfig" 的成员`。
3. `Board::MouseDownWithPlant` 里"特殊卡牌拦截块"必须放在 `CanPlantAt` **之前**，否则会被"不能种在这里"提前 return 掉。
4. 遍历僵尸要用引擎的 `for (Zombie* aZombie : mBoard->mZombies)`；用 `mZombies.DataArrayTryToGet(i)` 按索引遍历**取不到已分配的僵尸**（地刺不攻击就是这么来的）。
5. `Plant::Draw` 拿到的 `Graphics` 已经平移到植物原点（`mTransX/mTransY` = 植物坐标），`DrawArmorPile` 里必须用局部坐标。
6. 白天关卡里蘑菇类植物默认睡着（`IsNocturnal`）：测试钩子要 `SetSleeping(false)`，否则魅惑菇/磁力菇/海蘑菇的行为都不会触发。
7. 测试脚本要等开场过场动画结束（约 12–16 秒），且每次点击前重算客户区原点。
8. 编译前必须刷新源码时间戳，否则增量编译会跳过改动的文件。

## 11. 文档索引

- `docs/22-portable-mod-build.md`：**功能主文档**（改版每项的数值/实现位置/自测日志/已知简化）
- `docs/design/31-decisions.md`：决策记录（D-35 之后基本都是 Portable 改版的决策）
- `docs/evidence/`：证据图
- `docs/23-portable-mod-handoff.md`：本文件（交接说明）
