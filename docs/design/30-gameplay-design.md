# 30 · 玩法改动设计规格（植物 / 僵尸 / 防具实体 / 紫卡）

| 项目 | 内容 |
|---|---|
| 文档编号 | 30-gameplay-design |
| 版本 | v1.0（首版，待评审） |
| 状态 | 草案（Draft） |
| 适用代码基线 | `third_party/PvZ-Portable`（本仓库内的原版移植工程） |
| 主要读者 | 客户端/玩法程序、美术（防具与地砖资源）、QA |
| 上游输入 | 用户口述玩法改动清单（植物 45 条、僵尸/系统 15 条） |
| 下游产物 | 开发任务拆分、防具系统技术方案、数值表（待数值策划填） |
| 撰写约束 | **不发明平衡数值**；用户未给出的数值一律写"待定"并进第 6 章问题清单 |

---

## 0. 阅读指南

### 0.1 明确度标记

本文所有改动条目都带明确度标记，含义如下：

| 标记 | 含义 | 处置方式 |
|---|---|---|
| ✅ | **明确**：用户口述已把行为说清楚，可直接开发 | 进开发排期 |
| ⚠️ | **需确认**：行为方向清楚，但边界/优先级/触发条件有多种合理解释 | 开发前必须敲定（见第 6 章） |
| ❗ | **待定**：行为清楚但缺数值/资源/时长等参数 | 先留桩（写死 TODO 常量），数值后填 |
| ➖ | **无改动**：用户明确说"无改动"，本文保留条目用于回归对照 | 只做回归测试 |

> **重要**：❗ 类条目在代码里必须落成**具名常量/配置项**，不得内联魔法数字，否则后续填数值需要二次改代码。

### 0.2 术语表

| 术语 | 定义 | 代码对应 |
|---|---|---|
| 本体（Body） | 僵尸本身的血量与受击体 | `Zombie::mBodyHealth` / `TakeBodyDamage` |
| 防具（Armor） | 穿戴在僵尸身上的可独立存在实体（新增） | 新增 `Armor` 类（本文 §2.1） |
| 附挂物（Attachment） | 原版把铁桶/头盔当作僵尸 reanim 的轨道（track）显示 | `Zombie::mHelmType` + `ReanimShowPrefix` |
| 基底植物（Base） | 紫卡种植时被"覆盖升级"的原有植物 | `Plant` 实例 / `PlantDefinition` |
| 紫卡（Purple Card） | 免基底可种、可继承基底属性的升级卡体系（新增） | 新增 `SeedPacket::mIsPurple` 等 |
| 地砖（Tile） | 铲除/吞噬后留在格子上的功能性地面物件（新增） | 扩展 `GridItem`（本文 §2.2） |
| 规则集（Ruleset） | 经典 / 改版的全局行为开关，用于兼容存档与回放 | 新增 `Board::mRuleset`（本文 §7） |
| 击退（Knockback） | 对防具施加的位移冲量，不改变僵尸本体血量 | 新增 `KnockbackArmor` |
| 段（Damage Index） | 头盔三段外观受损阶段（原版 0/1/2） | `GetHelmDamageIndex` |

### 0.3 文档约定

1. **不改数值**：本文出现的所有数字，除**实测代码常量**外一律为"待定"。
2. **不改平衡性**：本文只描述"机制如何运作"，不评估强弱，不做数值取舍。
3. **接口优先**：第 2 章给数据模型与函数签名，第 5 章给代码落点，二者可分别评审。
4. **冲突显式化**：用户口述中的重复项、互相矛盾的项全部在 §1.4 登记并给合并方案。

---

## 1. 改动总览

### 1.1 改动分类统计

| 分类 | 条目数 | 说明 | 详见 |
|---|---|---|---|
| 新增系统 | 4 | 防具实体、阳光/回血地砖、紫卡体系、铲子升级 | §2.1 ~ §2.4 |
| 改写系统 | 5 | 伤害管线、状态效果对防具的作用、种植合法性、投手弹道判定、僵尸移动/路线 | §5 |
| 植物单卡改动 | 46（P01–P46，含 4 条"无改动"：南瓜、莴苣、冰瓜、吸金磁不紫卡化；P02/P04 各拆 2 条分支） | 覆盖用户口述全部植物条目 | §3 |
| 僵尸单卡改动 | 14 | 含 3 条"防具迁移影响面"（铁门/读报/梯子等） | §4 |
| 纯数值条目 | 5 | 高坚果血量、火炬树桩血量、钢地刺血量、矿工攻击力、魅惑僵尸攻击力倍率 | §3/§4 标注 ❗ |
| 冲突/重复条目 | 3 | 双发射手重复、花盆重复、三线射手命名歧义 | §1.4 |

### 1.2 新增系统一览

| ID | 系统 | 一句话描述 | 阻塞程度 |
|---|---|---|---|
| SYS-A | **防具实体系统** | 铁桶/路障/头盔/铁门/报纸等从"僵尸身上的附挂物"改为独立实体：有血量、可掉落、可漂浮、可被拾取、可被摧毁、可被附加状态 | ⛔ 阻塞最多：影响僵尸、植物、投射物、存档、渲染五条线 |
| SYS-B | **地砖系统** | 阳光地砖（铲子升级后留下）与回血地砖（墓碑吞噬者留下），按格存在、周期性生效 | ⚠️ 中等：可完全做在 GridItem 层 |
| SYS-C | **紫卡体系** | 卡不需要基底即可种；种在基底上则继承基底属性；双格卡（玉米加农炮）占两个卡槽 | ⛔ 阻塞：`SeedType` 枚举、SeedBank、SeedChooser、种植合法性、存档五处联动 |
| SYS-D | **铲子升级** | 铲子升级后，铲除的格子生成阳光地砖；升级条件未知 | ⚠️ 中等：逻辑小，但依赖 SYS-B 与升级条件 |

### 1.3 改写系统一览

| ID | 被改写的既有机制 | 现状（代码事实） | 改动方向 |
|---|---|---|---|
| MOD-1 | 僵尸伤害管线 | `Zombie::TakeDamage` 依次分流 `TakeFlyingDamage → TakeShieldDamage → TakeHelmDamage → TakeBodyDamage`，防具血量在僵尸字段上（`mHelmHealth` / `mShieldHealth`） | 改为"路由到 Armor 实体"，本体伤害由 Armor 返回值决定 |
| MOD-2 | 状态效果 | `ApplyChill` / `ApplyButter` / `ApplyBurn` 只作用于僵尸本体 | 需要能作用于 Armor 实例，并由 Armor→僵尸反向施加 |
| MOD-3 | 种植合法性 | `Board::CanPlantAt`（含屋顶 `StageHasRoof() && !aHasFlowerPot → PLANTING_NEEDS_POT`）与 `Challenge::CanPlantAt` 两层 | 屋顶放开、紫卡基底规则、双格卡合法性 |
| MOD-4 | 投手/弹道对防具的判定 | `Projectile::DoImpact` → `Zombie::TakeDamage`，`IsSplashDamage`/`DoSplashDamage` 按矩形扩散 | 需要"只打防具/只打本体/同时打/优先无防具"四种目标选择策略 |
| MOD-5 | 僵尸移动与路线 | `Zombie::UpdateZombieWalking`，僵尸直行 | 路障击落后"接触改变路线"、气球"不被地面植物阻拦"、被缠绕防具阻拦 |

### 1.4 冲突与重复条目登记（含合并方案）

| 编号 | 冲突内容 | 用户原话要点 | 处理方案 |
|---|---|---|---|
| C-01 | **双发射手出现两次** | ①"种在豌豆射手上 → 三线双发射手"；②"单独种植攻速加倍" | 不矛盾，是**同一张卡的两条分支规则**。合并为 `P04` 的"基底分支 / 独立分支"两行；"三线双发射手"是形态名，不新增卡 |
| C-02 | **花盆出现两次** | 均为"给其上植物回血" | 合并为 `P44` 单条。重复不影响语义，只是口述重复 |
| C-03 | **三线射手 vs 三线双发射手** | "三线（一次发射三个追踪豌豆，优先攻击没戴防具的僵尸）"与"三线双发射手" | 前者 = `SEED_THREEPEATER`（三线射手）本体改动；后者 = `P04` 的基底形态。**需确认是否为同一实体**（Q-06） |
| C-04 | **气球僵尸"可被地面植物攻击" vs "不会被地面植物阻拦"** | 两条同时给出 | 不矛盾：**伤害可达 ≠ 阻挡前进**。定为"地面植物可选中并伤害气球，但气球不被地面植物碰撞体积阻挡" |
| C-05 | **防具"有血量" vs 铁桶"固定次数攻击掉落"** | 铁桶段落同时给出两条规则 | ✅ **已解决（2026-11-19 用户确认：并行规则）**：`mHealth` 与 `mHitCount` 两条判定**同时生效、先到者触发掉落**（不是串联、不是只做其一）。剩余变量：固定次数具体数值、是否适用于橄榄球头盔/铁门，见 Q-08 |
| C-06 | **精确双发射手没有对应 `SeedType`** | 用户当作已存在植物口述 | 代码中无该卡（`SeedType` 无对应枚举）。需确认是**新卡**还是对 `SEED_SPLITPEA` 的改写（Q-05） |
| C-07 | **"莴苣"无标准对应植物** | "莴苣（无改动）" | 中文名无法一一对应：候选 `SEED_UMBRELLA`（叶子保护伞）/ `SEED_BLOVER`（三叶草）。需用户确认（Q-07） |
| C-08 | **普通僵尸变体"不会移动"但"只能从墓碑随机生成"** | 两条并给 | 无冲突。但需明确：不变体僵尸是否**永远不动**（即永久占位），还是可以被某类攻击推动（Q-14） |

> **命名规范**：本文后续一律用 `P##`/`Z##`/`SYS-##`/`Q-##` 引用条目，开发任务与提交信息请沿用编号。

---

## 2. 新增系统详设

### 2.1 SYS-A 防具实体系统

#### 2.1.1 设计目标与关键决策

**目标**：把"防具"从僵尸的一个血量字段 + 一个 reanim 轨道，升级为**一等公民实体**，使其具备：

1. 独立血量与独立生命周期（可脱离僵尸存在）；
2. 可掉落、可漂浮、可放置在地面、可被拾取；
3. 可被植物直接攻击/击退/摧毁（不必经过僵尸）；
4. 可承载状态效果（寒冰、燃烧、黄油、缠绕）；
5. 可被特殊机制消费（磁力菇吸走、金盏花清空、路灯花卸下）；
6. 与存档/回放可序列化。

**关键决策（3 个技术选型，需评审确认）**

| 决策点 | 方案 | 备选 | 结论/理由 |
|---|---|---|---|
| D-1 存储位置 | 新增 `DataArray<Armor> Board::mArmors`，与 `mZombies` 平级 | ①存在 Zombie 数组内的定长槽位；②由僵尸扩展到"僵尸+防具"统一实体 | 选**独立 DataArray**：便于掉落物脱离僵尸生命周期独立存活，且与 `mGridItems`/`mCoins` 的既有模式一致（`Board::UpdateGameObjects` / `DrawGameObjects` 用的是同一套遍历+RenderItem 机制） |
| D-2 渲染方式 | 独立 `ReanimationID` + 新增 `RenderObjectType::RENDER_ITEM_ARMOR` | 复用僵尸 reanim 的轨道（原版做法） | 选**独立 reanim**：脱离后仍可独立绘制；穿戴态可用"跟随绘制"（不重建 reanim） |
| D-3 兼容策略 | 保留 `mHelmType`/`mShieldType` 作为**镜像字段**（只读、由 Armor 同步），经典模式继续走原路径 | 全量替换，删除旧字段 | 选**镜像**：让"经典模式"与旧存档在最小改动下仍可运行（§7） |

#### 2.1.2 `Armor` 数据结构字段表

> **说明**：下表字段名为建议命名，与现有代码风格保持一致（`m` 前缀、`int32_t`/`float`）。数值型常量一律标 ❗（待定）。

```cpp
// 建议新增：src/Lawn/Armor.h
enum ArmorType : int32_t {
    ARMORTYPE_NONE = 0,
    ARMORTYPE_TRAFFIC_CONE,      // 路障
    ARMORTYPE_PAIL,              // 铁桶
    ARMORTYPE_FOOTBALL_HELMET,   // 橄榄球头盔
    ARMORTYPE_DIGGER_HARDHAT,    // 挖掘工安全帽
    ARMORTYPE_SCREEN_DOOR,       // 铁门（原 ShieldType::SHIELDTYPE_DOOR）
    ARMORTYPE_NEWSPAPER,         // 报纸（原 SHIELDTYPE_NEWSPAPER）
    ARMORTYPE_LADDER,            // 梯子（原 SHIELDTYPE_LADDER）
    ARMORTYPE_BOBSLED,           // 雪橇（原 HELMTYPE_BOBSLED）
    ARMORTYPE_NUT_HEAD_WALLNUT,  // 坚果头（HELMTYPE_WALLNUT）
    ARMORTYPE_NUT_HEAD_TALLNUT,  // 高坚果头（HELMTYPE_TALLNUT）
    ARMORTYPE_REDEYE,            // 红眼装饰
    ARMORTYPE_HEADBAND,          // 头巾
    NUM_ARMOR_TYPES
};

enum ArmorSlot : int32_t { ARMOR_SLOT_HEAD, ARMOR_SLOT_BODY, ARMOR_SLOT_SHIELD, NUM_ARMOR_SLOTS };

enum ArmorState : int32_t {
    ARMOR_STATE_STOWED,      // 已生成、未佩戴（生成瞬间的中间态）
    ARMOR_STATE_ATTACHED,    // 穿戴中
    ARMOR_STATE_FALLING,     // 脱落飞行中（抛物线）
    ARMOR_STATE_GROUNDED,    // 落地静止（可被摧毁/拾取）——含漂浮子态
    ARMOR_STATE_PICKED_UP,   // 被僵尸拾起、正在挂回挂点（视觉过渡）
    ARMOR_STATE_ABSORBED,    // 被磁力菇/金盏花/路灯花消费
    ARMOR_STATE_DESTROYED,   // 已摧毁（碎屑特效）
    ARMOR_STATE_DEAD         // 逻辑回收
};
```

| 字段 | 类型 | 说明 | 同源的原版字段（迁移来源） | 存档 |
|---|---|---|---|---|
| `mArmorType` | `ArmorType` | 防具种类，决定美术/质量/磁力性 | `HelmType` / `ShieldType` 合并 | ✅ |
| `mSrcHelmType` | `HelmType` | 兼容镜像：保留原枚举值，便于复用现有 reanim 前缀与图像资源 | `Zombie::mHelmType` | ✅ |
| `mSrcShieldType` | `ShieldType` | 同上，铁门/报纸/梯子来源 | `Zombie::mShieldType` | ✅ |
| `mSlot` | `ArmorSlot` | 佩戴槽位（头/身/盾） | — （新概念） | ✅ |
| `mHealth` | `int32_t` | 当前血量 | `mHelmHealth` / `mShieldHealth` | ✅ |
| `mMaxHealth` | `int32_t` | 最大血量（数值 ❗待定） | `mHelmMaxHealth` / `mShieldMaxHealth` | ✅ |
| `mHitCount` | `int32_t` | **穿戴态受击计数**（铁桶"固定次数"规则用） | 新 | ✅ |
| `mHitCountLimit` | `int32_t` | 触发掉落的受击次数上限（数值待定，Q-08 剩余项；并行规则已确认） | 新 | ✅ |
| `mMass` | `int32_t` | 质量，决定击退距离衰减与"撞到僵尸造成伤害"的力度（❗待定） | 新 | 定义表 |
| `mIsMagnetic` | `bool` | 是否可被磁力菇吸附（铁桶/铁门/梯子/矿工镐…） | 新（原版写死在 `MagnetShroomAttactItem` 分支里） | 定义表 |
| `mFloatsOnWater` | `bool` | 落水是否漂浮（"水上僵尸的防具漂浮在水面上"） | 新 | 定义表 |
| `mCanBePickedUp` | `bool` | 是否允许被拾取（矿工防具置 false） | 新 | ✅ |
| `mIsPicked` | `bool` | 已被拾取标记，防重复拾取 | 新 | ✅ |
| `mPosX/mPosY` | `float` | 世界坐标（像素） | — | ✅ |
| `mPosZ` | `float` | 高度偏移（掉落/漂浮用） | — | ✅ |
| `mVelX/mVelY/mVelZ` | `float` | 速度（掉落抛物线、击退飞行） | — | ✅ |
| `mRow` | `int32_t` | 所在行（决定绘制排序与水面判定） | — | ✅ |
| `mRenderOrder` | `int32_t` | 渲染序（见 §2.1.9） | — | ✅ |
| `mGridX/mGridY` | `int32_t` | 落地后所在格（用于植物攻击命中判定） | — | ✅ |
| `mState` | `ArmorState` | 状态机当前态 | 新 | ✅ |
| `mWearerZombieID` | `ZombieID` | 当前穿戴者（`ATTACHED`/`PICKED_UP` 有效） | 新 | ✅ |
| `mLastWearerZombieID` | `ZombieID` | 上一个穿戴者（用于"换人后恢复行为"判定，如潜水） | 新 | ✅ |
| `mChilledCounter` | `int32_t` | 寒冰剩余帧数；>0 时穿戴者减速 | 新 | ✅ |
| `mBurnCounter` | `int32_t` | 燃烧剩余帧数；周期性扣 `mHealth` | 新 | ✅ |
| `mButteredCounter` | `int32_t` | 黄油剩余帧数；穿戴者减速 | 新 | ✅ |
| `mTangleCounter` | `int32_t` | 缠绕剩余帧数（缠绕水草对水上防具） | 新 | ✅ |
| `mDamageIndex` | `int32_t` | 外观受损段 0/1/2（沿用原版三段） | `GetHelmDamageIndex` / `GetShieldDamageIndex` | ✅ |
| `mArmorReanimID` | `ReanimationID` | 掉落物/地面防具的独立 reanim | 新 | ✅ |
| `mAttachedReanimPrefixHidden` | `bool` | 是否已把僵尸身上的旧轨道隐藏（避免双份显示） | 新（对应 `ReanimShowPrefix(..., RENDER_GROUP_HIDDEN)`） | ✅ |
| `mPickupCooldown` | `int32_t` | 落地后拾取冷却（❗待定） | 新 | ✅ |
| `mAge` | `int32_t` | 存在帧数（地面寿命/统计用，❗是否自动消失待定 Q-11） | 新 | ✅ |
| `mDead` | `bool` | 逻辑删除标记（与 DataArray 语义一致） | — | ✅ |
| `mHighlighted` | `bool` | 调试/可拾取高亮 | 新 | 否 |

**配套定义表**（不随实体序列化，只读）：

```cpp
class ArmorDefinition {
public:
    ArmorType   mArmorType;
    HelmType    mHelmType;       // 兼容映射
    ShieldType  mShieldType;
    ArmorSlot   mSlot;
    int         mMaxHealth;      // ❗待定
    int         mMass;           // ❗待定
    int         mHitCountLimit;  // ❗待定（仅铁桶类使用）
    bool        mIsMagnetic;
    bool        mFloatsOnWater;
    bool        mCanBePickedUp;
    bool        mCanBeDestroyedByAsh;   // 灰烬可摧毁
    bool        mCanBeDestroyedByPlant; // 落地后植物可摧毁
    const char* mReanimTrackPrefix;     // 原版轨道名，如 "anim_bucket"/"anim_cone"
};
extern const ArmorDefinition gArmorDefs[NUM_ARMOR_TYPES];
```

> **数值来源原则**：`mMaxHealth` 建议**从现有僵尸定义回填**（原版 `mHelmMaxHealth` 在 `ZombieInitialize` 中按 `ZombieType` 赋值），而不是重新发明数值；具体取值由数值策划在 `gArmorDefs` 中填，本文不预设。

#### 2.1.3 生命周期状态机

**状态图**

```
            生成
             │
             ▼
        ┌─────────┐  AttachArmor   ┌──────────┐
        │ STOWED  ├───────────────►│ ATTACHED │◄────────┐
        └─────────┘                └────┬─────┘         │
                                       │               │
              ┌────────────────────────┼───────────────┤
              │ 血量=0 | 次数=0 | 击落 | 卸下(路灯花)    │
              ▼                        ▼               │
        ┌─────────┐  落地     ┌──────────┐             │
        │FALLING  ├──────────►│GROUNDED  │             │
        └─────────┘           └────┬─────┘             │
                                   │                   │
                 ┌─────────────────┼─────────────┐     │
                 │ 被捡起          │ 被摧毁      │     │
                 ▼                 ▼             ▼     │
          ┌────────────┐   ┌──────────────┐  ┌──────────────┐
          │ PICKED_UP  ├──►│ DESTROYED    │  │   ABSORBED   │
          └─────┬──────┘   └──────┬───────┘  └──────┬───────┘
                │                 │                 │
                └──► ATTACHED     └──► DEAD ◄───────┘
```

**状态迁移表**（事件 × 当前态 → 动作）

| 事件 | 触发来源（真实函数） | 允许的源状态 | 目标状态 | 必须执行的副作用 |
|---|---|---|---|---|
| 生成并立即佩戴 | `Zombie::ZombieInitialize`（按 `ZombieType` 原本赋 `mHelmType`/`mShieldType` 处） | — | `ATTACHED` | 建实体→`AttachArmor`；同步镜像字段 |
| 血量归零 | `Zombie::TakeHelmDamage` / `TakeShieldDamage`（现有）→ 改为 `DamageArmor` | `ATTACHED` | `FALLING` | 隐藏僵尸身上旧轨道（`ReanimShowPrefix`）；播脱落音效；给初速 |
| 受击次数耗尽 | `DamageArmor` 内的 `mHitCount` 分支 | `ATTACHED` | `FALLING` | 同上 |
| 被植物击落 | 卷心菜/西瓜 `KnockbackArmor`（新增） | `ATTACHED` | `FALLING` | 给击退冲量，`mVelX` 方向 = 攻击方向 |
| 被强制卸下 | 路灯花 `Plant::UpdateAbilities` 新分支 | `ATTACHED` | `FALLING` | 全屏遍历 `mArmors`；同时给僵尸附加冻结（见 §2.1.6） |
| 被磁力菇吸附 | `Plant::MagnetShroomAttactItem` 改造 | `ATTACHED` / `GROUNDED` | `ABSORBED` | 生成 `MagnetItem`（复用 `MagnetItemType` 映射）；消化后转金币 |
| 被灰烬摧毁 | `Board::KillAllZombiesInRadius`（当前直接 `TakeDamage(1800, 18U)`）新增防具遍历 | `ATTACHED` / `GROUNDED` | `DESTROYED` | 播碎屑粒子；若为穿戴态需同时处理僵尸外观回退 |
| 被植物摧毁（落地） | 地刺 `Plant::SpikeweedAttack`、樱桃/土豆雷爆炸、卷心菜投射 | `GROUNDED` | `DESTROYED` | 仅地面防具可被此类摧毁（"掉在地上时不受伤"的另一面：需要区分"被植物摧毁"与"被攻击掉血"）|
| 落地 | `Armor::Update` 的 `mPosY >= 地面Y` 判定 | `FALLING` | `GROUNDED` | 计算 `mGridX/mGridY`；若在泳池行 → `mFloatsOnWater` 则贴水面，否则下沉/消失（Q-12） |
| 被拾取 | `Armor::Update` 每帧检测同格僵尸（`CanPickUpArmor`） | `GROUNDED` | `PICKED_UP` → `ATTACHED` | 判 `mCanBePickedUp`、`mPickupCooldown`、拾取者白名单（矿工丢弃的不可捡） |
| 被金盏花清空 | `Plant::UpdateProductionPlant` 中 `SEED_MARIGOLD` 分支扩展 | `ATTACHED`/`GROUNDED` | `ABSORBED`/`DESTROYED` | 统计血量/种类/数量 → 掉落金币 |
| 被冰菇冻结 | `Plant::IceZombies` 扩展 | `ATTACHED`/`GROUNDED` | 不变 | 施加 `mChilledCounter`（冻结时长 ❗待定） |
| 循环回收 | `Board::ProcessDeleteQueue` 同款机制 | `DEAD` | — | 释放 reanim、从 `mArmors` 回收槽位 |

> **重要约束**：`FALLING`/`GROUNDED` 的防具**必须**从僵尸的伤害判定中摘除（`mWearerZombieID = ZOMBIEID_NULL`），否则会出现"防具掉了但僵尸还在替它承伤"的逻辑错误。这需要在 `DamageArmor` 与 `TakeDamage` 改为"按实体列表遍历"而非"按字段存在性判断"之后自动满足。

#### 2.1.4 归属与持有关系

```
Board
 ├── mZombies : DataArray<Zombie>
 │      └── Zombie::mArmorIDs[NUM_ARMOR_SLOTS]  // 新增：每个槽位一个 ArmorID
 └── mArmors  : DataArray<Armor>
        └── Armor::mWearerZombieID             // 反向引用
```

**不变量（invariants，需在 Debug 构建断言）**

| 编号 | 不变量 | 断言位置 |
|---|---|---|
| I-1 | `Armor::mState == ATTACHED` ⟺ `mWearerZombieID != ZOMBIEID_NULL` | `Armor::Update` 首行 |
| I-2 | 同一 `(ZombieID, ArmorSlot)` 至多一个 `ATTACHED` 防具 | `Zombie::AttachArmor` |
| I-3 | `GROUNDED`/`ABSORBED` 的 `mWearerZombieID == ZOMBIEID_NULL` | `DetachArmor` |
| I-4 | 僵尸死亡（`PlayDeathAnim`）时必须把所有 `ATTACHED` 防具转为 `FALLING`（或按僵尸类型丢弃） | `Zombie::PlayDeathAnim` / `DieWithLoot` |
| I-5 | `mCanBePickedUp == false` 的防具永远不得进入 `PICKED_UP` | `CanPickUpArmor` |
| I-6 | 经典模式（`RULESET_CLASSIC`）下 `mArmors` 只允许存在 `ATTACHED` 态实例（防"半新半旧"） | `Board::UpdateGameObjects` 前置检查 |

**为什么必须双向引用**：植物要按格扫描"地上的防具"（地刺、爆炸），僵尸要按槽位统计"还剩哪些防具"（外观、减速、伤害路由）。单向引用都会导致 O(n) 全表扫描或悬空指针。

#### 2.1.5 与植物攻击判定的接口契约

这是本系统最关键的**开发接口**。所有植物/投射物对防具的交互都必须走这 5 个函数，禁止再直接改 `mHelmHealth`。

```cpp
// ---- 1) 伤害：对指定防具造成伤害 -------------------------------------------
// 返回：本次伤害未被防具吸收、需要继续打到"僵尸本体"的伤害量（0 表示全被吸收）
// 语义对齐原版 TakeHelmDamage/TakeShieldDamage 的返回值约定
int  Plant_Or_Projectile_DamageArmor(Armor* theArmor, int theDamage, unsigned int theDamageFlags);

// ---- 2) 击退：施加位移冲量，不产生伤害 --------------------------------------
// theImpulseX: 水平冲量（正=向右，即回退方向）；theImpulseY: 垂直初速（-y 为上）
// 内部按 mMass 做衰减（公式待数值策划：建议 v = impulse / mass）
void KnockbackArmor(Armor* theArmor, float theImpulseX, float theImpulseY);

// ---- 3) 佩戴：把 Armor 实体挂到僵尸指定槽位 --------------------------------
// theForce = true 时忽略 mSlot 冲突（用于"替换"场景）
bool AttachArmor(Zombie* theZombie, Armor* theArmor, bool theForce = false);

// ---- 4) 卸下：把 Armor 从僵尸身上摘下并进入 FALLING -------------------------
// 返回被摘下的 Armor（可能为 nullptr）
Armor* DetachArmor(Zombie* theZombie, ArmorSlot theSlot, ArmorDetachReason theReason);
enum ArmorDetachReason { ARMOR_DETACH_DAMAGED, ARMOR_DETACH_HITCOUNT, ARMOR_DETACH_KNOCKED, ARMOR_DETACH_REMOVED, ARMOR_DETACH_ZOMBIE_DIED };
```

**函数职责边界（避免重复扣血/漏扣血）**

| 层 | 允许做的事 | 禁止做的事 |
|---|---|---|
| 植物逻辑（`Plant::Fire` / 投手 / 地刺 / 爆炸） | 选择目标、调用 `DamageArmor`/`KnockbackArmor`、决定是否"穿透"到本体 | 直接读写 `Armor::mHealth` |
| `Zombie::TakeDamage` | 按槽位/质量顺序遍历 `mArmors`，调用 `DamageArmor`，把返回值交给 `TakeBodyDamage` | 自行计算防具血量、自行隐藏 reanim |
| `Armor::Update` | 自身状态机、掉落物理、漂浮、燃烧扣血、拾取检测 | 直接改僵尸血量（必须回调 `Zombie::TakeBodyDamage`） |

**"本体 vs 防具"四种目标策略**（对应不同植物，见 §2.1.6）

| 策略 | 枚举建议 | 命中逻辑 | 使用植物举例 |
|---|---|---|---|
| 只打防具 | `ARMOR_HIT_ONLY_ARMOR` | 有防具→打防具，伤害溢出**丢弃** | 卷心菜投手击落路障（第一下）、黄油 |
| 只打本体 | `ARMOR_HIT_ONLY_BODY` | 有防具→**忽略防具**直接打本体 | 精确双发射手（"不对防具造成伤害"） |
| 穿透（先防具后本体） | `ARMOR_HIT_PIERCE` | 原版行为：伤害依次扣防具，溢出到本体 | 豌豆类、西瓜"对本体造成伤害" |
| 同时打 | `ARMOR_HIT_SPLIT` | 防具与本体**各扣一次全额** | 火炬树桩反伤（"同时对防具和本体"）、仙人掌（"同时伤害僵尸和防具"） |
| 优先无防具 | `ARMOR_TARGET_PREFER_UNARMORED` | 选目标时排序，见 §2.1.6 | 三线射手 |

> `DamageFlags` 已存在 `DAMAGE_BYPASSES_SHIELD` / `DAMAGE_HITS_SHIELD_AND_BODY` 两个位（`ConstEnums.h`），改造时应**复用**它们而不是新造位域，以保持与 `Projectile::GetDamageFlags` 的一致性。

#### 2.1.6 具体交互规则表（把口述条目逐条落到机制）

| 编号 | 口述要点 | 机制化描述 | 涉及的接口 | 明确度 |
|---|---|---|---|---|
| A-01 | 防具是独立实体，有自身血量 | `Armor` 实体 + `mHealth/mMaxHealth` | — | ✅ |
| A-02 | 被攻击会被击退 | `KnockbackArmor`，冲量∝攻击强度、位移∝1/`mMass`（公式❗待定 Q-09） | `KnockbackArmor` | ⚠️ |
| A-03 | 水上僵尸的防具漂浮在水面上 | `GROUNDED` 时若 `mRow` 为泳池行且 `mFloatsOnWater` → 贴水面绘制（`mPosZ` 抬高），保持"可被拾取/可被摧毁" | `Armor::Update` | ⚠️ |
| A-04 | 铁桶：穿戴时遭固定次数攻击使防具掉落 | `mHitCount >= mHitCountLimit` → `FALLING`；**与血量规则并行**（✅ 2026-11-19 已确认），先到者触发 | `DamageArmor` | ✅（次数数值待定，Q-08） |
| A-05 | 掉落的铁桶可被普通僵尸捡起 | `CanPickUpArmor` 白名单：`ZOMBIE_NORMAL`（含变体？Q-13） | `Armor::Update` | ⚠️ |
| A-06 | 掉在地上时不受伤 | `GROUNDED` 态**不吃**普通伤害（`DamageArmor` 对 `GROUNDED` 返回 0 并忽略），只能被"摧毁型"事件删除 | `DamageArmor` | ⚠️（Q-10：与"路障掉落可被植物摧毁"的边界） |
| A-07 | 路障：可被击落 | `KnockbackArmor` 触发阈值（❗待定）→ `FALLING` | `KnockbackArmor` | ✅ |
| A-08 | 击落后僵尸接触会改变自身路线 | 新增僵尸行为：`GROUNDED` 路障被僵尸矩形重叠 → 该僵尸 `mRouteDeviation` 偏移/绕行；需在 `UpdateZombieWalking` 加分支 | `Zombie::UpdateZombieWalking` | ⚠️（Q-15） |
| A-09 | 掉落在地可被植物摧毁 | `GROUNDED` 加入 `Plant::SpikeweedAttack` / 爆炸 / 樱桃的命中集 | `DamageArmor(…, ARMOR_DESTROY_ONLY)` | ✅ |
| A-10 | 灰烬可摧毁防具 | 灰烬路径（`BurnRow` / `KillAllZombiesInRadius`）新增：遍历 `mArmors`，`ATTACHED`+`GROUNDED` 均转 `DESTROYED` | 新增 `Board::KillAllArmorsInRadius` | ✅ |
| A-11 | 寒冰可作用于防具，一段时间后失效 | `mChilledCounter` 递减；归零则失效 | `FreezeArmor` / `Armor::Update` | ✅ |
| A-12 | 僵尸戴上寒冰防具后减速 | `Armor::IsChilling()` → 由 `Zombie::IsMovingAtChilledSpeed` 合并判断（该方法已是速度中枢） | `Zombie::IsMovingAtChilledSpeed` / `ApplyAnimRate` | ✅ |
| A-13 | 加速会加快寒冰失效 | 减速/加速统一走 `Zombie::ApplyAnimRate` 与独立计时器，计时器按**逻辑帧**递减；若存在"加速"来源则 `mChilledCounter` 递减速率×加速倍率（❗倍率待定 Q-16） | `Armor::Update` | ⚠️ |
| A-14 | 黄油 buff 作用于防具，穿过黄油防具的僵尸被减速 | `mButteredCounter`；僵尸查"任一槽位防具 `mButteredCounter>0`"→ 走 `Zombie::IsImmobilizied`/`IsMovingAtChilledSpeed` 体系 | 复用 `ApplyButter` 语义 | ✅ |
| A-15 | 燃烧效果作用于防具（火爆辣椒） | `mBurnCounter`；每帧扣 `mHealth`；对"穿燃烧防具的僵尸"施加本体灼烧 | `ApplyBurn` / `Armor::Update` | ✅ |
| A-16 | 对冰冻防具→爆炸并摧毁、四射碎片 | 规则："燃烧伤害命中 `mChilledCounter>0` 的防具" → 直接 `DESTROYED` + 生成 4 向碎片粒子 + 对周围僵尸溅射（溅射范围/伤害❗待定 Q-17） | `DamageArmor` 火灾/冰灾交叉分支 | ⚠️ |
| A-17 | 磁力菇吸铁质防具，消化后得金币 | `mIsMagnetic` 过滤；`ABSORBED` → `MagnetItemType` 映射 → 消化结束掉金币（数量 ❗待定） | `Plant::MagnetShroomAttactItem` / `GetFreeMagnetItem` | ✅ |
| A-18 | 西瓜/卷心菜击落防具（含溅射） | 一次 `KnockbackArmor` 强制 `FALLING`（不依赖血量），溅射范围内同 `mSlot` 防具一并击落 | `KnockbackArmor` | ⚠️（Q-18：与 A-07 阈值关系） |
| A-19 | 樱桃炸弹炸飞 5×5 内防具，防具撞僵尸停下并造成伤害 | `Armor` 获得水平初速后在 `FALLING` 中做"与僵尸矩形碰撞"检测；命中则停下并对该僵尸造成伤害（伤害❗待定） | `Armor::Update` 碰撞分支 | ⚠️ |
| A-20 | 地刺：对地上防具造成伤害，可透过防具攻击僵尸 | 地刺同时走两个目标集（`GROUNDED` 入格防具 + `ATTACHED`），互相不占用伤害（"透过"） | `Plant::UpdateSpikeweed` / `SpikeweedAttack` | ✅ |
| A-21 | 钢地刺可攻击铁制防具并提高自身血量 | `SEED_SPIKEROCK` 额外：`mIsMagnetic`/铁质判定命中 + 自身 `mPlantMaxHealth` 提升（数值 ❗待定） | `Plant::UpdateSpikeweed` | ⚠️ |
| A-22 | 大喷菇对防具击退增强 | `KnockbackArmor` 的冲量乘一个"武器类型系数"（❗待定） | `KnockbackArmor` | ⚠️ |
| A-23 | 三线射手优先攻击没戴防具的僵尸 | 选目标时 `ARMOR_TARGET_PREFER_UNARMORED` 排序：`Zombie::HasAnyArmor()` 为 false 的优先（同分再按最近） | `Plant::FindTargetZombie` | ✅ |
| A-24 | 精确双发射手：对穿防具僵尸本体造成伤害和击退，不打防具 | `ARMOR_HIT_ONLY_BODY` + 对本体也施加位移（`Zombie::mPosX` 微推） | `Projectile::DoImpact` 新策略 | ⚠️ |
| A-25 | 火炬树桩反伤：同时对防具和本体，且增加血量 | `ARMOR_HIT_SPLIT`；血量提升 ❗待定 | `Plant::UpdateTorchwood` | ✅ |
| A-26 | 仙人掌尖刺穿透：同时伤害僵尸和防具 | `ARMOR_HIT_SPLIT`（同一发弹丸两次结算） | `Projectile::DoImpact` | ✅ |
| A-27 | 铁门/报纸/梯子等旧 Shield 也需实体化 | 迁移全部 `HELMTYPE_*` 与 `SHIELDTYPE_*`（见 §4 影响面表） | 迁移表 | ⚠️（范围待确认 Q-19） |
| A-28 | 磁力菇对"落地防具"是否可吸 | ❗建议：可以（默认 `GROUNDED` 可吸），待确认 Q-20 | `MagnetShroomAttactItem` | ⚠️ |
| A-29 | **铲子与地面防具的交互** | 铲子是否可选中并移除 `GROUNDED` 防具（视为"清理垃圾"还是"移除阻挡"）？移除是否给回阳光/金币？ | `Board::ToolHitTest` / `MouseDownWithTool` | ⚠️（并入 Q-10） |

#### 2.1.7 击退与质量模型（给出公式形状，不填数值）

```
击退初速：  v0 = K_weapon * Impulse / (mMass * K_mass)      // K_* 待定
水平位移：  Δx = v0^2 / (2 * a_friction)   （落地前）
质量区间建议（结构层，非数值）：轻（路障/报纸）< 中（铁桶/硬帽）< 重（铁门/雪橇）
```

| 参数 | 含义 | 归口 | 状态 |
|---|---|---|---|
| `K_weapon` | 各植物武器的击退系数（卷心菜/西瓜/大喷菇/爆炸各不同） | 数值策划 | ❗待定 |
| `K_mass` | 质量换算系数 | 数值策划 | ❗待定 |
| `a_friction` | 落地前水平阻尼 | 程序给默认 | ❗待定 |
| `mMass` | 每种防具的质量 | `gArmorDefs` | ❗待定 |
| `IMPULSE_KNOCKDOWN_THRESHOLD` | 判定"被击落"的最小冲量 | 程序常量 | ❗待定 |

#### 2.1.8 漂浮规则（水面）

| 场景 | 规则 | 实现要点 |
|---|---|---|
| 水上僵尸被击落防具 | 防具落水面，**不沉底、不消失**，保持 `GROUNDED` + `mInPool = true` | 用 `Board::IsPoolSquare(mGridX, mGridY)` 判定；绘制时 `mPosZ` 抬高到水面线 |
| 防具落到"无睡莲的泳池行" | 同漂浮（防具比植物轻，视为漂浮物） | 需 Q-21 确认是否区分防具材质 |
| 潜水僵尸死亡 | 防具掉水面（`GROUNDED`），可被拾取 | 与 A-05 同路径；拾取后穿戴者需要"重新变回潜水状态"（见 Z11） |
| 缠绕水草对水上防具 | 加缠绕效果（`mTangleCounter`），僵尸被缠绕防具阻拦 | 需要 `Armor` 参与僵尸移动的阻挡判定（`UpdateZombieWalking`） |
| 陆地行防具落水 | 不应发生（行与水面绑定），但需断言 | `Armor::Update` Debug 断言 |

#### 2.1.9 渲染层级与排序

现有渲染机制：`Board::MakeRenderOrder(RenderLayer, row, offset)` = `row * RENDER_LAYER_ROW_OFFSET + layer + offset`，由 `RenderItem` 收集后统一排序。

| 防具状态 | RenderLayer | offset 建议 | 理由 |
|---|---|---|---|
| `ATTACHED`（穿戴，本体后层：头后/身体） | `RENDER_LAYER_ZOMBIE` | `-2 ~ -1` | 必须在僵尸本体之后绘制（被本体遮挡的部分正确） |
| `ATTACHED`（穿戴，前层：铁门/报纸前脸） | `RENDER_LAYER_ZOMBIE` | `+2 ~ +3` | 挡在僵尸身前 |
| `FALLING` | `RENDER_LAYER_ZOMBIE` | `+5` | 飞行中高于僵尸 |
| `GROUNDED`（陆地） | `RENDER_LAYER_PLANT` | `+900` | 覆盖植物但低于僵尸（与原版 `GRIDITEM_LADDER` 用 `+800` 同理） |
| `GROUNDED`（漂浮水面） | `RENDER_LAYER_LAWN` | `+950` | 必须压在泳池水面之上、植物之下 |
| `ABSORBED`（被磁力菇吸） | `RENDER_LAYER_TOP` | `-1` | 复用 `RENDER_ITEM_PLANT_MAGNET_ITEMS` 的层级（现有代码已用 `RENDER_LAYER_TOP, 0, -1`） |
| 金盏花清空动画（全屏） | `RENDER_LAYER_TOP` | `0` | — |

**渲染改造清单**

1. `ConstEnums.h` 的 `RenderObjectType` 增 `RENDER_ITEM_ARMOR`（放在 `RENDER_ITEM_ZOMBIE` 之后，避免影响既有枚举顺序假设）。
2. `Board.h` 的 `RenderItem` union 增 `Armor* mArmor;`。
3. `Board::DrawGameObjects` 增一段 `for (Armor* aArmor : mArmors)` 收集逻辑（与 `mCoins`/`mProjectiles` 段并列）。
4. **穿戴态不要重建 reanim**：保持僵尸 reanim 的旧轨道可见（`ReanimShowPrefix` 原逻辑），Armor 的 `mArmorReanimID` 只在 `FALLING/GROUNDED/ABSORBED` 时创建；`ATTACHED` 时置 `REANIMATIONID_NULL`。这样可**零成本复用**现有全部头盔美术，是降低美术成本的关键决策。

#### 2.1.10 存档序列化注意点

基于实测的 `Lawn/System/SaveGame.cpp` 结构：

| 事实 | 内容 | 对本系统的影响 |
|---|---|---|
| V4 文件头 | `magic + version + payloadSize + payloadCrc(CRC32)`，`version != SAVE_FILE_V4_VERSION` 直接失败 | 改了棋盘结构需评估是否升 `SAVE_FILE_V4_VERSION` |
| V4 payload | 一串 chunk：`[chunkType(u32), chunkSize(u32), data]` | 可**新增 chunk 类型** 而不破坏旧读端 |
| chunk 内容 | `[chunkVersion(u32), fieldId(u32), fieldSize(u32), fieldBytes]`，且 **`chunkVersion` 必须等于 `SAVE4_CHUNK_VERSION`(=1) 否则整档加载失败** | 改既有 chunk 的字段序列 ⇒ 必须 bump `SAVE4_CHUNK_VERSION` ⇒ 旧档全废 |
| 未知 chunk | `ReadChunkV4` 中 `GetChunkSyncFn` 返回 null → `return true`（**静默跳过**） | 新增 `SAVE4_CHUNK_ARMORS` 对旧读端"安全但丢数据" |
| 实体序列化 | `SyncDataArrayObjectsTLV(theContext, board->mZombies, SyncZombieTailPortable)`，item 内字段顺序**硬编码**在 `SyncZombieTailPortable` | 给 Armor 加字段需同时改 Sync 函数与 chunk 版本 |
| 遗留下存档路径 | `SyncBoard` 用 `SyncBytes(&board->mPaused, sizeof(Board) - offset)` + 每个实体 `sizeof(T)` 裸内存拷贝 | **只要 Board/Zombie/Plant 结构体新增字段，旧存/读必崩**；必须把该路径用版本门控关死 |

**推荐方案（分三步，互不阻塞）**

| 步骤 | 动作 | 兼容效果 |
|---|---|---|
| S1 | 新增 `SAVE4_CHUNK_ARMORS = 21`（当前最大为 20 `SAVE4_CHUNK_MUSIC`），chunk 内用 TLV item（同 `mGridItems` 的做法）；`chunkVersion` 用 **2** 独立版本号，不共用 `SAVE4_CHUNK_VERSION` | 旧读端跳过该 chunk：新旧互读不崩，但旧存档回来会**丢失所有防具**（可接受，见 §7 降级策略） |
| S2 | 在 `SyncZombieTailPortable` **末尾追加** `PORTABLE_FIELD_ARMOR_LINKS = 101` 字段块（僵尸→ArmorID 映射） | 同 S1：旧读端跳过未知 fieldId（`SyncDataArrayObjectsTLV` 的 `default: break`）；新读端对缺该字段的旧档走"按 `mHelmType` 反向重建" |
| S3 | `Zombie`/`Plant`/`Board` 结构体新增字段后，把遗留 `SyncBoard`（裸内存）路径用 `#if`/运行时开关**只对 `RULESET_CLASSIC` + 旧版本号**开放 | 保证经典模式仍可读旧档 |

**必须序列化的 Armor 字段**：见 §2.1.2 表格"存档 = ✅"的行。特别注意：
- `mArmorReanimID` 必须存（否则读档后掉落中的防具没有外观），读取后走 `FixBoardAfterLoad` 同款修复；
- `mWearerZombieID` 必须在**僵尸 chunk 之后**解析（同 `FixBoardAfterLoad` 的两阶段做法）；
- `mState` 必须存，否则无法区分"地上的铁桶"和"身上的铁桶"。

#### 2.1.11 容量、性能与调试

| 项 | 建议 | 说明 |
|---|---|---|
| 数组上限 | `mArmors` 用 `DataArray` 动态容量，不设固定上限 | 掉落物可能短时激增（樱桃炸飞 5×5） |
| 每帧开销 | 仅 `ATTACHED` 遍历僵尸的槽位（≤3/僵尸），`GROUNDED` 用格索引 | 避免 O(植物×防具) |
| 格索引 | 建议 `mArmorsAtGrid[9][6]` 二级索引（或按需扫描，先简单实现） | 地刺/爆炸频繁按格查询 |
| 调试 | 新增 `DebugTextMode` 分支或快捷键显示防具血条/状态/质量 | 便于 QA 验证 A-01~A-28 |
| 上限保护 | `MAX_ARMORS` 软上限 + 超出时优先删最老的 `GROUNDED` | ❗上限待定 |

### 2.2 SYS-B 地砖系统（阳光地砖 / 回血地砖）

#### 2.2.1 载体选型

| 方案 | 说明 | 优点 | 缺点 | 结论 |
|---|---|---|---|---|
| A. 扩展 `GridItem` | 新增 `GRIDITEM_SUN_TILE` / `GRIDITEM_HEAL_TILE` | 复用全部既有机制：`Board::mGridItems`、`GetGridItemAt`、`GridItem::Update/Draw`、`AddGraveStoneAt` 类判定、存档 chunk 现成（`SyncGridItemsPortable`） | `GridItem` 字段较多（`mScaryPotType`、`mMotionTrailFrames`…）有冗余 | ✅ **推荐** |
| B. 新建 `Tile` 实体 | 全新 `DataArray<Tile>` | 干净 | 要新增渲染、更新、存档、拾取判定全链路 | ❌ 成本过高 |
| C. 复用 `Plant` | 假植物 | 无需新实体 | 会被僵尸啃、被铲、占种植位 | ❌ 语义冲突 |

#### 2.2.2 新增枚举与字段

```cpp
// ConstEnums.h
enum GridItemType : int32_t {
    ...
    GRIDITEM_RAKE = 11,
    GRIDITEM_IZOMBIE_BRAIN = 12,
    GRIDITEM_SUN_TILE = 13,   // 新增：阳光地砖
    GRIDITEM_HEAL_TILE = 14   // 新增：回血地砖
};
```

`GridItem` 现有字段已足够承载，**建议零新增字段**，复用语义如下：

| 需求 | 复用字段 | 说明 |
|---|---|---|
| 剩余存在时间 | `mGridItemCounter` | 递减到 0 则移除（时长 ❗待定 Q-22） |
| 产阳光周期 | 复用 `mGridItemCounter` 取模，或用 `mSunCount` 记账 | 建议：`mGridItemCounter` 存剩余寿命，用 `mGridItemState` 细分阶段 |
| 累计产出数量 | `mSunCount` | 统计与上限用 |
| 回血幅度 | 不走字段，走常量 | 回血量 ❗待定 (Q-22) |
| 存续/已激活 | `mGridItemState` | `GRIDITEM_STATE_NORMAL` / 自定义子态 |
| 视觉 | `mGridItemReanimID` / `mGridItemParticleID` | 复用 |

> 若后续需要"阳光地砖叠在回血地砖上"或"每格多块"，再评估加 `mTileOwnerPlantID`/`mTileLevel`（当前不做）。

#### 2.2.3 行为规格

| 编号 | 地砖 | 生成条件 | 周期行为 | 消失条件 | 明确度 |
|---|---|---|---|---|---|
| T-01 | 阳光地砖 | 铲子升级后，用铲子铲除一个格子中**有植物**的格子（Q-23：铲空地砖是否生成？） | 每 N 帧产出一枚阳光（`Board::AddCoin(..., COIN_SUN, COIN_MOTION_FROM_PLANT)`）；N 与产量 ❗待定 | 计时到期 / 被新植物覆盖？/ 被再次铲除 | ⚠️ |
| T-02 | 回血地砖 | `SEED_GRAVEBUSTER` 吞噬墓碑完成后，在该格生成 | 周期性给"该格植物"回血（`Plant::mPlantHealth`，上限 `mPlantMaxHealth`）；回血量/周期 ❗待定 | 计时到期 | ⚠️ |
| T-03 | 与种植的关系 | 地砖不阻止种植（否则回血地砖毫无意义） | — | — | ⚠️（Q-24） |
| T-04 | 与铲子的关系 | 铲掉地砖上的植物，地砖是否保留？ | — | — | ⚠️（Q-23） |
| T-05 | 与墓碑的关系 | 墓碑位已有 `GRIDITEM_GRAVESTONE`，生成回血地砖需要墓碑先被消耗（`Plant::UpdateGraveBuster` 中墓碑 `GridItemDie` 后） | — | — | ✅ |
| T-06 | 与灰烬/爆炸 | 建议：不被灰烬摧毁（它是"地板"），但可被 `GRIDITEM_CRATER` 覆盖时移除 | — | — | ⚠️（Q-25） |
| T-07 | 渲染 | `RENDER_LAYER_GROUND` 之上、`RENDER_LAYER_PLANT` 之下（细节见下） | — | — | ✅ |

**渲染层**：现有 `GRIDITEM_LADDER` 使用 `MakeRenderOrder(RENDER_LAYER_PLANT, row, 800)`。地砖应更低：

| 地砖 | RenderLayer | offset |
|---|---|---|
| 阳光/回血地砖（平铺在地面） | `RENDER_LAYER_GROUND` | `+2`（地面之上、草坪阴影之下） |
| 地砖高亮/脉冲叠加 | `RENDER_LAYER_GROUND` | `+3` |

**存档**：`GridItem` 走 `SyncGridItemTailPortable` + `SAVE4_CHUNK_GRIDITEMS`，只需在 `SyncGridItemTailPortable` 末尾追加 `mGridItemCounter` 等已有字段的复用说明；**若确认无新字段则不 bump chunk 版本**，仅在 `GridItemType` 枚举尾部追加值即可（枚举值存的是 int32，追加安全）。

#### 2.2.4 与铲子升级的关系

铲子升级（SYS-D）只负责"触发条件"，地砖（SYS-B）只负责"存在与生效"，两者解耦：

```
铲子升级状态(mShovelLevel) ──铲除植物──► Board::AddSunTile(gridX, gridY) ──► GridItem 生命周期
```

---

### 2.3 SYS-C 紫卡体系

#### 2.3.1 定义与不变量

| 编号 | 不变量 | 说明 |
|---|---|---|
| PC-1 | 紫卡**不需要**基底即可种植 | 与现有 `Plant::IsUpgrade` 卡（机枪射手/忧郁菇/香蒲/冰瓜/钢地刺/双子向日葵/玉米加农炮）不同——后者在 `Board::CanPlantAt` 里会返回 `PLANTING_NEEDS_UPGRADE` |
| PC-2 | 紫卡种在基底上时，**继承基底属性** | 见 §2.3.3 |
| PC-3 | 紫卡占用卡槽数 ≥1（玉米加农炮 = 2） | 见 §2.3.4 |
| PC-4 | 紫卡继承是**种植时一次性快照**（建议） | 见 Q-26 |
| PC-5 | 吸金磁**不**紫卡化 | 用户明确要求 |
| PC-6 | 冰瓜**无改动** | 保留原升级逻辑 |
| PC-7 | 经典模式下紫卡行为全部回退为原版升级卡 | 见 §7 |

#### 2.3.2 种植规则表

| 卡（`SeedType`） | 用户要求 | 可种基底 | 现有代码对应 | 明确度 |
|---|---|---|---|---|
| 机枪射手 `SEED_GATLINGPEA` | 不需要基底；可种在"部分蘑菇、豌豆类和投手上" | **名单待确认**（Q-01）；用户点名了"蘑菇/豌豆类/投手"三类 | `Plant::IsUpgradableTo` 里仅 `SEED_REPEATER → SEED_GATLINGPEA` | ⚠️ |
| 忧郁菇 `SEED_GLOOMSHROOM` | 同上 | 同上（Q-01） | 仅 `SEED_FUMESHROOM → SEED_GLOOMSHROOM` | ⚠️ |
| 香蒲 `SEED_CATTAIL` | 同上 | 同上（Q-01）；原版必须睡莲 | `SEED_LILYPAD → SEED_CATTAIL`，另有 `CanPlantAt` 里"必须泳池格"限制 | ⚠️ |
| 玉米加农炮 `SEED_COBCANNON` | 占 **2 个卡槽**；可种在"投手和豌豆"上；单格模式=迫击炮，双格模式=加农炮 | 投手类 + 豌豆类（Q-02） | `SEED_KERNELPULT → SEED_COBCANNON`，且必须 `IsValidCobCannonSpot`（右侧一格也是玉米投手） | ⚠️ |
| 钢地刺 `SEED_SPIKEROCK` | 可攻击铁制防具 + 自身血量提高 | 地刺 `SEED_SPIKEWEED` | `SEED_SPIKEWEED → SEED_SPIKEROCK` | ✅ |
| 冰瓜 `SEED_WINTERMELON` | **无改动** | 西瓜 `SEED_MELONPULT` | 已实现 | ➖ |
| 吸金磁 `SEED_GOLD_MAGNET` | **不按紫卡设计** | 磁力菇 | 已实现 | ➖ |

**"可种基底名单"建议数据结构**（把口述的"部分蘑菇/豌豆/投手"变成可配置表，避免硬编码 if）：

```cpp
// Plant.h 或新文件 PurpleCard.h
enum PlantCategory : uint32_t {  // 位掩码
    PLANT_CAT_NONE       = 0,
    PLANT_CAT_PEA        = 1u << 0,  // 豌豆类
    PLANT_CAT_MUSHROOM   = 1u << 1,  // 蘑菇类（建议用现有 Plant::IsFungus 语义）
    PLANT_CAT_PULT       = 1u << 2,  // 投手类（卷心菜/玉米/西瓜）
    PLANT_CAT_SHROOM_ANY = 1u << 3,  // 其他蘑菇（含非真菌类"蘑菇名"植物，Q-01）
    ...
};
uint32_t GetPlantCategoryMask(SeedType theSeedType);        // 分类器
uint32_t GetPurpleCardBaseMask(SeedType thePurpleSeed);     // 该紫卡允许的基底类别
bool IsPurpleCardBase(SeedType thePurpleSeed, SeedType theBaseSeed); // 判定
```

> **复用点**：`Plant::IsFungus` / `IsNocturnal` / `IsAquatic` / `IsFlying` 已经是分类器（`Plant.cpp:5095/5080/5110/5119`），应优先复用，仅补 `PLANT_CAT_PEA` / `PLANT_CAT_PULT`。

#### 2.3.3 继承规则（继承哪些属性）

**继承源**：被覆盖的基底植物**运行时实例**（而不是静态定义表），因为这才能继承"当前血量上限/当前状态"等实例数据。

| 属性 | 是否继承 | 理由 | 备注 |
|---|---|---|---|
| 血量上限 `mPlantMaxHealth` | ✅ 继承（取两者较大？待 Q-27） | 用户说"继承该植物的属性" | 需确认是"取大"还是"直接采用基底值" |
| 当前血量 `mPlantHealth` | ✅ 继承（按比例保留） | 避免"升级即回满"或"升级即残血"的体验撕裂 | 比例 ❗待定 |
| 攻击力 | ✅ 继承 | — | 紫卡自带基础攻击力 ❗待定 |
| 发射周期 `mLaunchRate` | ✅ 继承 | — | — |
| 弹药/投射物类型 | ✅ 继承（但可被紫卡覆盖） | 如香蒲继承豌豆类 → 射豌豆？需 Q-28 | 歧义大 |
| 子类 `mSubclass` | ✅ 继承 | `SUBCLASS_SHOOTER` 决定走 `UpdateShooter` | — |
| 昼夜/睡眠 `mIsAsleep` | ✅ 继承 | 蘑菇类紫卡种在豌豆上时不应睡 | — |
| 水生/飞行属性 | ⚠️ 不继承（用紫卡自身） | 否则香蒲种在豌豆上会"上岸即死" | Q-29 |
| 占用层（under/normal/pumpkin/flying） | ❌ 不继承 | 由紫卡自身决定 | — |
| 视觉/动画 | ❌ 不继承 | 紫卡用自己的 reanim | — |
| 累积状态（`mLaunchCounter` 等计时） | ✅ 继承 | 避免重置攻速节奏 | — |
| 特殊状态（`mSquished` 等） | ❌ 不继承 | — | — |

**实现建议**（避免 200 行 if）：

```cpp
struct PlantInheritMask {  // 位域，定义"继承哪些字段"
    static constexpr uint32_t HEALTH      = 1u << 0;
    static constexpr uint32_t LAUNCH_RATE = 1u << 1;
    static constexpr uint32_t SUBCLASS    = 1u << 2;
    static constexpr uint32_t SLEEP_STATE = 1u << 3;
    static constexpr uint32_t TIMERS      = 1u << 4;
    // ...
};
void Plant::InheritFromBasePlant(const Plant* theBase, uint32_t theMask);
```

调用点：`Board::AddPlant` 之后（或在 `Plant::PlantInitialize` 内判定 `theSeedType` 为紫卡且基底存在时）。

#### 2.3.4 双格卡（玉米加农炮）占格与模式判定

**代码事实**：玉米加农炮在原版**已占两列**——`Board::GetPlantsOnLawn`（`Board.cpp:2166`）中有：

```cpp
// Board.cpp:2166（GetPlantsOnLawn 内）
if (aSeedType == SeedType::SEED_COBCANNON) {
    if (aPlant->mPlantCol < theGridX - 1 || aPlant->mPlantCol > theGridX) continue;  // 覆盖 col 与 col+1
}
```

也就是说 `mPlantCol` 是**左侧格**，右侧格 `mPlantCol + 1` 也属于它（旁证：`Board.cpp:3812` 种植加农炮时会 `Die()` 掉 `aGridX + 1` 上的植物；`Plant.cpp:2596` 的 `IsPartOfUpgradableTo` 同时尝试 `mPlantCol` 与 `mPlantCol - 1`）。`Board::IsValidCobCannonSpot(x,y)` 判定 `(x,y)` 与 `(x+1,y)` 两格都成立。

| 概念 | 用户表述 | 现有实现 | 差异 | 处理 |
|---|---|---|---|---|
| **占格（棋盘）** | 双格模式占两格 | 已占两列（`mPlantCol`, `mPlantCol+1`） | 一致 | 复用 |
| **占卡槽（SeedBank）** | "占两个卡槽" | 只占 1 个 `SeedPacket` | **缺** | 需新增 `SeedPacket::mSlotSpan` |
| **单格/双格模式** | 单格=迫击炮、双格=加农炮 | 无此概念（只有加农炮） | **缺** | 新增模式判定 |

**卡槽占用的实现（新增）**

```cpp
// SeedPacket.h —— 新增字段
int32_t mSlotSpan;                 // 默认 1；玉米加农炮为 2

// SeedBank（SeedPacket.h 内定义）—— 语义/实现变更
int32_t mNumPackets;               // ✏️ 语义变更：由"卡片数"改为"已占用的逻辑槽数"
void AddSeed(SeedType, bool thePlaceOnLeft);   // 需支持"占两槽"
void RemoveSeed(int theIndex);                 // 需同时释放两槽
void UpdateWidth();                            // 宽度按总槽数计算

// Board —— 偏移计算（现状在 Board.h 声明）
int  GetSeedPacketPositionX(int theIndex);     // 需按 mSlotSpan 累计偏移
```

受影响的既有代码（都要跟着改，否则 UI 错位）：

| 位置 | 影响 |
|---|---|
| `Board::GetSeedPacketPositionX` | 偏移累加 |
| `SeedBank::AddSeed` / `RemoveSeed` / `UpdateWidth` / `RefreshAllPackets` | 槽位计算 |
| `SeedChooserScreen`（`Widget/SeedChooserScreen.cpp`，`mChosenSeeds` 列表） | 选卡时占两个选择位 |
| `SaveGame.cpp` 的 `SyncSeedPacketsPortable` | 保存 `mSlotSpan`（或从 `mPacketType` 推导，建议推导，不改存档） |
| `ConstEnums.h` 的 `SEEDBANK_MAX = 10` | 若双格卡多，需要评估"10 槽是否够"（❗Q-03） |

**单格 / 双格模式判定（3 个候选方案，需评审选一）**

| 方案 | 判定规则 | 优点 | 缺点 | 明确度 |
|---|---|---|---|---|
| **A（推荐）** | 种植瞬间：右邻格 `CanPlantAt(x+1,y, SEED_COBCANNON)` 为 OK 且该格空 → **双格模式（加农炮）**；否则 → 单格模式（迫击炮） | 无需新 UI；与现有 `IsValidCobCannonSpot` 天然契合 | 玩家无法主动选 | ⚠️ |
| B | 卡槽 UI 上拆分两段（左=加农炮、右=迫击炮），玩家显式选 | 可控 | 需要新 UI + 新状态位 | ⚠️ |
| C | 落地后再切换（右键/点击） | 灵活 | 与 PvZ 的操作习惯冲突 | ⚠️ |

> **注意**：单格模式"迫击炮"的具体行为（射程/弹道/是否只能打本行/装填时间）用户**完全没说**，属 Q-04 阻塞项。本文只能确定"它是一个占 1 格的、与加农炮不同的形态"。

> **落地记录（2026-11-23）**：按用户选定的方案 C 落地——种植后右键切换，单格迫击炮为全屏/跨行自动索敌的 COBBIG。卡槽没有新增 `SeedPacket::mSlotSpan` 字段，改用 `SeedPacketSlotSpan(SeedType)` 函数（见 docs/22 §34.6），这样不需要改存档字段；`SeedBank` 继续按逻辑槽位编号排卡，玉米炮后保留一个空槽。

#### 2.3.5 紫卡与既有"升级卡"体系的关系

现有代码有两条互斥的种植路径（`Board::CanPlantAt`）：

```cpp
if (aNormalPlant->IsUpgradableTo(theSeedType)) return PLANTING_OK;      // 有基底 → 允许升级
if (Plant::IsUpgrade(theSeedType))           return PLANTING_NEEDS_UPGRADE;  // 无基底 → 拒绝
```

紫卡要打破第二条，但**保留第一条的"覆盖"语义**。建议改造为：

```cpp
// 1) 先判紫卡独立种植
if (IsPurpleCard(theSeedType) && mRuleset == RULESET_MOD) {
    if (!aNormalPlant) return PLANTING_OK;                       // 免基底
    if (IsPurpleCardBase(theSeedType, aNormalPlant->mSeedType))
        return PLANTING_OK;                                      // 基底合法
    return PLANTING_NOT_HERE;                                    // 基底非法（如种在花盆上）
}
// 2) 原逻辑（经典模式 / 非紫卡）
```

**互斥规则**：紫卡与非紫卡升级卡**不得同时命中**——例如冰瓜（无改动）仍然是"必须西瓜"；吸金磁（非紫卡）仍然是"必须磁力菇"。

#### 2.3.6 紫卡的展示与存档

| 项 | 方案 | 状态 |
|---|---|---|
| 卡片外观 | `DrawSeedPacket` 增加紫色描边（`SeedPacket::Draw` + `DrawSeedPacket` 都在 `SeedPacket.h` 声明） | ❗美术资源待定 |
| 图鉴 | `AlmanacDialog` 分类新增"紫卡"页（`AlmanacPage` 枚举已存在） | ⚠️ |
| 存档 | 紫卡只需存 `SeedType`（已有）；**卡槽占用与模式**需额外存：建议在 `SeedPacket` TLV 尾块追加 `mSlotSpan` + `mCobCannonMode`（新 fieldId），或从 `mPacketType` 纯推导 | ⚠️ |
| 图鉴/商店解锁 | 紫卡是否需要购买解锁？用户未提 → Q-30 | ❗ |

---

### 2.4 SYS-D 铲子升级

#### 2.4.1 现状

| 事实 | 位置 |
|---|---|
| 铲子是一个 `CursorType::CURSOR_TYPE_SHOVEL` 的光标工具 | `CursorObject::Draw` |
| 铲除逻辑在 `Board::MouseDownWithTool(x, y, clickCount, CURSOR_TYPE_SHOVEL)`，直接 `aPlant->Die()` | `Board.cpp:3982` |
| 铲子显示与否由 `Board::mShowShovel` 控制 | `Board.h` |
| 有专门的"铲子挑战"关卡 `GAMEMODE_CHALLENGE_SHOVEL` | `ConstEnums.h` |

#### 2.4.2 需求分解

| 编号 | 需求 | 实现要点 | 明确度 |
|---|---|---|---|
| SD-01 | 铲子可升级 | 新增 `Board::mShovelLevel`（或存 `PlayerInfo`），由关卡/商店/成就解锁 | ❗升级条件未知（Q-31） |
| SD-02 | 升级后铲除植物 → 该格留下阳光地砖 | `Board::MouseDownWithTool` 铲除分支后 `AddSunTile(gridX, gridY)` | ✅ |
| SD-03 | 地砖参数 | 时长/产量 ❗待定（并入 Q-22） | ❗ |
| SD-04 | 升级表现 | 铲子外观/光标贴图变化（`CursorObject::Draw` 分支） | ❗美术待定 |
| SD-05 | 与"铲空地砖"的关系 | 铲空植物时是否生成？ | ⚠️（Q-23） |

#### 2.4.3 代码落点

```cpp
// Board.h
int32_t mShovelLevel;   // 0=普通, 1=升级（数值域待定）
GridItem* AddSunTile(int theGridX, int theGridY);
GridItem* AddHealTile(int theGridX, int theGridY);

// Board.cpp :: MouseDownWithTool
else if (theCursorType == CursorType::CURSOR_TYPE_SHOVEL) {
    mApp->PlayFoley(FoleyType::FOLEY_USE_SHOVEL);
    mPlantsShoveled++;
    const int aCol = aPlant->mPlantCol, aRow = aPlant->mRow;   // 必须在 Die() 前抓
    aPlant->Die();
    if (mShovelLevel >= SHOVEL_LEVEL_UPGRADED && mRuleset == RULESET_MOD)
        AddSunTile(aCol, aRow);                                 // ← 新增
    ...
}
```

> **陷阱**：`aPlant->Die()` 之后 `aPlant` 仍在数组里但已 `mDead`，`mPlantCol` 可读；但**不建议**依赖此行为，应在 `Die()` 前缓存坐标。

---

## 3. 植物改动表（P01 – P46；其中 P02/P04 各含两条分支，P39 为系统级条目）

> **列说明**：`实现位置` 一律给真实存在的函数与文件（基线 `src/Lawn/`），便于开发直接定位；`新增依赖` 指向 §2 的系统编号或新增接口。
> **数值条目**：只写"数值待定"，不给建议值。

### 3.1 豌豆 / 射击类

| 编号 | 植物（`SeedType`） | 原版行为 | 改动 | 新增依赖 | 明确度 | 建议实现位置 |
|---|---|---|---|---|---|---|
| P01 | 豌豆射手 `SEED_PEASHOOTER` | 发射豌豆，无产出 | **攻击命中后回复阳光**（回复量/是否每发必回 ❗待定 Q-32） | SYS-A（命中判定点）、阳光经济 | ⚠️ | `Projectile::DoImpact`（`Projectile.cpp:823`）或 `Plant::Fire`（`Plant.cpp:4476`） |
| P02a | 向日葵 `SEED_SUNFLOWER` | 周期产阳光 | **被啃食时掉落阳光**（掉多少/掉几次 ❗待定） | — | ⚠️ | `Zombie::EatPlant`（`Zombie.cpp`）/ `Plant::Die`（`Plant.cpp:4931`） |
| P02b | 向日葵 `SEED_SUNFLOWER` | — | **可被鼠标点击**：消耗阳光 → 发射弹药（消耗量/弹药类型/冷却 ❗待定 Q-33） | 新增植物点击交互 | ⚠️ | `Board::MouseHitTest`（`Board.cpp:4108`）→ `Plant::MouseDown`（`Plant.cpp:4184`，现有仅处理加农炮） |
| P03 | 寒冰射手 `SEED_SNOWPEA` | 命中单体减速 | **命中后 3×3 溅射减速**；**命中僵尸冻结短时间**（时长 ❗待定） | SYS-A（对防具施加寒冰） | ⚠️ | `Projectile::DoImpact` + `IsSplashDamage`/`DoSplashDamage`（`Projectile.cpp:390/460`）、`Zombie::ApplyChill`（`Zombie.cpp:7519`） |
| P04a | 双发射手 `SEED_REPEATER`（基底分支） | 连发两豌豆 | 种在豌豆射手上 → 形态变为"三线双发射手"（**名称/是否三行射击待确认** Q-06） | SYS-C 继承、`Board::AddPlant` 覆盖逻辑 | ⚠️ | `Board::MouseDownWithPlant`（`Board.cpp:3585`）升级替换段、`Plant::Fire` |
| P04b | 双发射手 `SEED_REPEATER`（独立分支） | 连发两豌豆 | **单独种植时攻速加倍**（倍率 ❗待定） | — | ⚠️ | `PlantDefinition::mLaunchRate`（`Plant.cpp` 定义表）+ `Plant::UpdateShooter`（`Plant.cpp:945`） |
| P05 | 精确双发射手（**无对应枚举**，见 C-06） | —（新卡） | 只对**穿过防具打本体**造成伤害与击退，**不伤防具** | SYS-A `ARMOR_HIT_ONLY_BODY` | ⚠️ | 新增 `SeedType`；`Projectile::DoImpact` 目标策略；`KnockbackArmor` |
| P06 | 三线射手 `SEED_THREEPEATER` | 三行各发一豌豆 | **一次发射三个追踪豌豆**，**优先攻击未戴防具的僵尸** | SYS-A 目标排序、追踪弹道 | ✅（追踪细节 ⚠️ Q-06） | `Plant::LaunchThreepeater`（`Plant.cpp:820`）、`Plant::FindTargetZombie`（`Plant.cpp:4770`） |
| P24 | 仙人掌 `SEED_CACTUS` | 单体尖刺 | **尖刺穿透**：同一发**同时**伤害本体与防具 | SYS-A `ARMOR_HIT_SPLIT` | ✅ | `Projectile::DoImpact`、`Plant::UpdateCactus`（`Plant.cpp`） |
| P25 | 杨桃 `SEED_STARFRUIT` | 五向星弹 | **攻击命中后掉阳光**（数量 ❗待定） | 阳光经济 | ⚠️ | `Plant::StarFruitFire` / `LaunchStarFruit`、`Projectile::DoImpact` |

### 3.2 蘑菇类

| 编号 | 植物 | 原版行为 | 改动 | 新增依赖 | 明确度 | 建议实现位置 |
|---|---|---|---|---|---|---|
| P16 | 阳光菇 `SEED_SUNSHROOM` | 小→大，周期产阳光 | ①**可与其他植物重叠放置**；②**立即产阳光后死亡**；③长大后**产多个大阳光后消失**（数量/时长 ❗待定） | 种植合法性（SYS-C/`CanPlantAt`） | ⚠️ | `Board::CanPlantAt`（`Board.cpp:2688`）叠加判定、`Plant::UpdateSunShroom`（`Plant.cpp:1076`）、`Plant::UpdateProductionPlant`（`Plant.cpp:1004`） |
| P17 | 小喷菇 `SEED_PUFFSHROOM` | 单体小喷 | 放置一段时间后**变大体型"大喷菇"**；**非群攻**；**一次吐出很多小喷菇子弹**（数量 ❗待定） | 形态切换 | ⚠️ | `Plant::Update` 主 `switch`（`Plant.cpp:2855`）、`Plant::UpdateShooter`、`PlantDefinition.mReanimationType` |
| P18 | 大喷菇 `SEED_FUMESHROOM` | 单体雾气 | **群攻**：对整行造成伤害；**对防具击退增强** | SYS-A `KnockbackArmor` 系数 | ✅ | `Plant::DoRowAreaDamage`（`Plant.cpp:673`）、`KnockbackArmor` |
| P19 | 胆小菇 `SEED_SCAREDYSHROOM` | 近距离才射击 | ①**离僵尸越远攻速越快**；②**恐惧状态产阳光**；③**铲除/死亡掉阳光**（参数 ❗待定） | 阳光经济 | ⚠️ | `Plant::UpdateScaredyShroom`（`Plant.cpp:1313`）、`Plant::DistanceToClosestZombie`、`Plant::Die`、`Board::MouseDownWithTool` |
| P20 | 魅惑菇 `SEED_HYPNOSHROOM` | 魅惑僵尸，僵尸反打 | **大幅提高被魅惑僵尸攻击力**（倍率 ❗待定） | `Zombie::mMindControlled` 分支 | ⚠️ | `Plant::UpdateAbilities`（`Plant.cpp:2513`）、`Zombie::StartMindControlled`（`Zombie.cpp:6984`）、`Zombie::EatZombie` |
| P21 | 冰菇 `SEED_ICESHROOM` | 全屏冻结僵尸 | **冻结全屏僵尸与防具** | SYS-A `FreezeArmor` | ✅ | `Plant::IceZombies`（`Plant.cpp:4203`）、`Zombie::HitIceTrap`（`Zombie.cpp:8385`）、新增 `Board::FreezeAllArmors` |
| P22 | 海蘑菇 `SEED_SEASHROOM` | 攻击僵尸 | **攻击时给自己加血**（回血量 ❗待定） | — | ⚠️ | `Plant::Fire` / `Projectile::DoImpact` 回调 |
| P23 | 路灯花 `SEED_PLANTERN` | 仅照明 | **种下时卸下全屏僵尸防具**，并**使全部僵尸冻结一段时间**（时长 ❗待定） | SYS-A `DetachArmor` 全屏遍历 | ⚠️（含"卸下后防具去哪" Q-34） | `Plant::UpdateAbilities` 新增 `SEED_PLANTERN` 分支；新增 `Board::StripAllArmors()` |
| P10 | 磁力菇 `SEED_MAGNETSHROOM` | 吸铁桶/铁门/梯子等 | **吸铁质防具**；**消化后得金币**（数量 ❗待定） | SYS-A `ABSORBED` | ✅ | `Plant::MagnetShroomAttactItem`（`Plant.cpp:1857`）、`Plant::UpdateMagnetShroom`（`Plant.cpp:2007`）、`Plant::GetFreeMagnetItem` |

### 3.3 爆炸 / 灰烬 / 近战类

| 编号 | 植物 | 原版行为 | 改动 | 新增依赖 | 明确度 | 建议实现位置 |
|---|---|---|---|---|---|---|
| P07 | 樱桃炸弹 `SEED_CHERRYBOMB` | 3×3 爆炸 | 3×3 爆炸保留；**炸飞 5×5 内防具**；**防具撞僵尸停下并造成伤害** | SYS-A `KnockbackArmor` + 掉落物碰撞 | ⚠️ | `Plant::UpdateAbilities` / `Board::KillAllZombiesInRadius`（`Board.cpp:9292`）、新增 `Armor` 碰撞 |
| P08 | 土豆地雷 `SEED_POTATOMINE` | 埋设后武装，1 格爆炸 | **种下立即就绪**；3×3 爆炸；**可消耗阳光手动引爆**；**可摧毁防具**（消耗阳光量 ❗待定） | SYS-A 摧毁、阳光经济 | ⚠️ | `Plant::UpdatePotato`（`Plant.cpp:1145`）、`Plant::DoSpecial`、`Plant::MouseDown` |
| P09 | 火爆辣椒 `SEED_JALAPENO` | 烧整列 | ①对防具**燃烧持续扣血**；②对**穿燃烧防具的僵尸**造成灼烧；③**燃烧命中冰冻防具 → 爆炸摧毁 + 四射碎片** | SYS-A `mBurnCounter`、冰火交叉规则 | ⚠️ | `Plant::BurnRow`（`Plant.cpp:4226`）、`Zombie::BurnRow`（`Zombie.cpp:2361`）、`Zombie::ApplyBurn`（`Zombie.cpp:8661`）、`Zombie::UpdateBurn`（`Zombie.cpp:4295`） |
| P11 | 大嘴花 `SEED_CHOMPER` | 吞僵尸→消化 | **取消消化时间**；**吃掉带防具僵尸后自身死亡**，并**在该格留下防具阻挡前进** | SYS-A `GROUNDED` + 僵尸阻挡 | ⚠️（"消化时间取消"是否=立即再吃 Q-35） | `Plant::UpdateChomper`（`Plant.cpp:1751`）、`PlantState::STATE_CHOMPER_DIGESTING` 分支 |
| P12 | 窝瓜 `SEED_SQUASH` | 一次性砸击后消失 | **部署一段时间后变回卡牌**（回卡槽？冷却/条件 ❗待定 Q-36） | 卡槽回收 `SeedPacket` | ⚠️ | `Plant::UpdateSquash`（`Plant.cpp:1483`）、`Plant::DoSquashDamage`（`Plant.cpp:1404`）、`SeedPacket::Activate` |
| P13 | 坚果 `SEED_WALLNUT` | 纯肉盾 | **肉盾 + 近战攻击**；**套用吸金磁动画**（美术资源替换） | — | ⚠️（近战伤害/范围 ❗） | `Plant::AnimateNuts`（`Plant.cpp`）、`Plant::UpdateAbilities`、美术：`ReanimationType` |
| P14 | 高坚果 `SEED_TALLNUT` | 高肉盾 | **仅增加血量** | — | ❗数值 | `gPlantDefs` / `Plant::PlantInitialize` 血量赋值 |
| P15 | 火炬树桩 `SEED_TORCHWOOD` | 给豌豆附火 | **反伤**：同时对**防具和本体**；**增加血量** | SYS-A `ARMOR_HIT_SPLIT` | ✅（血量 ❗） | `Plant::UpdateTorchwood`（`Plant.cpp:1377`）、`Projectile::ConvertToFireball` |
| P26 | 地刺 `SEED_SPIKEWEED` | 对踩踏僵尸造成伤害 | **对地上防具造成伤害**；**可透过防具攻击僵尸** | SYS-A `GROUNDED` 命中集 | ✅ | `Plant::UpdateSpikeweed`（`Plant.cpp:1281`）、`Plant::SpikeweedAttack`（`Plant.cpp:1267`）、`Zombie::IsStandingOnSpikeweed`、`Zombie::CheckForZombieStep` |
| P27 | 钢地刺 `SEED_SPIKEROCK` | 地刺升级版 | **可攻击铁制防具** + **自身血量提高**（数值 ❗） | SYS-A `mIsMagnetic` 铁质判定 | ✅ | `Plant::UpdateSpikeweed`、`Plant::SpikeRockTakeDamage`（`Plant.h`） |
| P40 | 大蒜 `SEED_GARLIC` | 被啃后僵尸换行 | 对啃食僵尸**造成换行和减速**（减速幅度/时长 ❗待定） | — | ⚠️ | `Zombie::EatPlant`（`Zombie.cpp`）、`Zombie::ApplyChill` 或新减速字段 |
| P28 | 卷心菜投手 `SEED_CABBAGEPULT` | 无限投掷 | ①**投掷数次后死亡**；②**可消耗阳光投大卷心菜并立即死亡**；③**一次投掷击落路障**（次数/阳光量 ❗待定） | SYS-A `KnockbackArmor` 强制击落 | ⚠️ | `Plant::UpdateShooter` / `Plant::FindTargetAndFire`（`Plant.cpp:732`）、`Projectile::UpdateLobMotion`、`Plant::MouseDown` |
| P29 | 玉米投手 `SEED_KERNELPULT` | 玉米粒/黄油 | ①**无投掷限制**（已如此）；②对防具**产生黄油 buff**；③**穿过黄油防具的僵尸被减速** | SYS-A `mButteredCounter` | ✅ | `Plant::FindTargetAndFire`、`Projectile::PROJECTILE_BUTTER` + `Zombie::ApplyButter`（`Zombie.cpp:8517`） |
| P30 | 西瓜投手 `SEED_MELONPULT` | 溅射西瓜 | ①**无投掷限制**；②**一次击落路障和铁桶（含溅射）**；③**对本体造成伤害** | SYS-A `KnockbackArmor` + `ARMOR_HIT_PIERCE` | ✅ | `Plant::FindTargetAndFire`、`Projectile::IsSplashDamage`/`DoSplashDamage` |

### 3.4 辅助 / 功能类

| 编号 | 植物 | 原版行为 | 改动 | 新增依赖 | 明确度 | 建议实现位置 |
|---|---|---|---|---|---|---|
| P41 | 花盆 `SEED_FLOWERPOT` | 屋顶承载体 | **给其上植物回血**（回血量/周期 ❗待定） | — | ⚠️ | `Plant::UpdateFlowerPot`（`Plant.cpp:1622`，当前仅做 `STATE_FLOWERPOT_INVULNERABLE` 复位，无回血逻辑，需新增） |
| P42 | 墓碑吞噬者 `SEED_GRAVEBUSTER` | 吞墓碑后消失 | 吞墓碑后**留下带回血量的回血地砖** | SYS-B | ✅ | `Plant::UpdateGraveBuster`（`Plant.cpp:1104`）、新增 `Board::AddHealTile` |
| P31 | 睡莲 `SEED_LILYPAD` | 水上载体 | **接触僵尸立刻同归于尽** | — | ✅（触发条件细则 ⚠️） | `Plant::UpdateLilypad`（`Plant.h`）、`Zombie::CheckIfPreyCaught` |
| P32 | 缠绕水草 `SEED_TANGLEKELP` | 拖 1 只僵尸下水 | **每隔一段时间把前后一格僵尸缠入水下**；**对水上防具加缠绕效果**，僵尸**被缠绕的水上防具阻拦** | SYS-A `mTangleCounter` | ⚠️ | `Plant::UpdateTanglekelp`（`Plant.cpp:1197`）、`Zombie::DragUnder`、`Zombie::IsTanglekelpTarget` / `IsTangleKelpTarget` |
| P33 | 咖啡豆 `SEED_INSTANT_COFFEE` | 唤醒蘑菇 | 唤醒蘑菇 + **加快蘑菇生长**（加速倍率 ❗待定） | — | ⚠️ | `Plant::UpdateCoffeeBean`（`Plant.cpp:1634`）、`Plant::SetSleeping`（`Plant.cpp`） |
| P34 | 金盏花 `SEED_MARIGOLD` | 产金币 | **种植后清空全屏防具**，按**血量/种类/数量**结算金币（公式 ❗待定） | SYS-A 全屏清空 + 结算 | ⚠️ | `Plant::UpdateProductionPlant`（`Plant.cpp:1004`）、新增 `Board::ClearAllArmorsForCoins()` |
| P39 | **屋顶种植规则（系统级，非单卡）** | 屋顶必须种在花盆上 | **取消"必须种在花盆上"限制** | — | ✅ | `Board::CanPlantAt` 中 `if (StageHasRoof() && !aHasFlowerPot) return PLANTING_NEEDS_POT;`（`Board.cpp:2806`） |
| P35 | 莴苣（**对应枚举待确认** C-07） | — | **无改动** | — | ➖ | — |
| P36 | 南瓜头 `SEED_PUMPKINSHELL` | 罩住植物 | **无改动** | — | ➖ | — |

### 3.5 紫卡相关植物（明细见 §2.3）

| 编号 | 植物 | 原版行为 | 改动 | 新增依赖 | 明确度 | 建议实现位置 |
|---|---|---|---|---|---|---|
| P37 | 机枪射手 `SEED_GATLINGPEA` | 需双发射手基底 | **不需要基底**；可种在"部分蘑菇/豌豆/投手"上 | SYS-C | ⚠️（名单 Q-01） | `Plant::IsUpgradableTo`（`Plant.cpp:2602`）、`Board::CanPlantAt`、`Plant::IsUpgrade`（`Plant.cpp:5124`） |
| P38 | 忧郁菇 `SEED_GLOOMSHROOM` | 需大喷菇基底 | 同上 | SYS-C | ⚠️（Q-01） | 同上 + `Plant::UpdateAbilities`（群体伤害范围） |
| P43 | 香蒲 `SEED_CATTAIL` | 需睡莲基底 + 泳池 | 同上；**是否仍需睡莲/泳池** 待确认 | SYS-C | ⚠️（Q-29） | `Plant::IsUpgradableTo`（`Plant.cpp:2632`）、`Board::CanPlantAt`（`Plant.cpp` 内 `SEED_CATTAIL` 分支） |
| P44 | 玉米加农炮 `SEED_COBCANNON` | 需两格玉米投手 | **占两个卡槽**；可种在投手/豌豆上；**单格=迫击炮 / 双格=加农炮** | SYS-C 卡槽与模式 | ⚠️（Q-02/Q-04） | `SeedPacket::mSlotSpan`、`SeedBank::*`、`Board::IsValidCobCannonSpot`（`Board.cpp:2307`）、`Plant::UpdateCobCannon`（`Plant.cpp:1668`）、`Plant::CobCannonFire`（`Plant.cpp:4460`） |
| P45 | 冰瓜 `SEED_WINTERMELON` | 需西瓜基底，溅射减速 | **无改动** | — | ➖ | `Plant::IsUpgradableTo`（`Plant.cpp:2608`） |
| P46 | 吸金磁 `SEED_GOLD_MAGNET` | 需磁力菇基底 | **不按紫卡设计**（保持原升级卡） | — | ➖ | `Plant::IsUpgradableTo`（`Plant.cpp:2624`）、`Plant::UpdateGoldMagnetShroom`（`Plant.cpp:2237`） |

---

## 4. 僵尸改动表（14 条 + 系统级）

| 编号 | 僵尸（`ZombieType` / 枚举） | 原版行为 | 改动 | 新增依赖 | 明确度 | 建议实现位置 |
|---|---|---|---|---|---|---|
| Z01 | 普通僵尸 `ZOMBIE_NORMAL` | 直行 + 啃植物 | **可作为"捡起掉落防具"的行为主体**（是否含变体见 Q-13） | SYS-A 拾取 | ⚠️ | `Zombie::UpdateZombieWalking`（`Zombie.cpp:4104`）、新增 `Zombie::TryPickUpArmor()` |
| Z02 | 普通僵尸·**墓碑变体**（`ZOMBIE_NORMAL` + `mVariant`） | 与普通僵尸同行为（`mVariant` 仅换外观） | **只能从墓碑随机生成**；**体型变大**；**血量提高**；**不会移动**；**不会攻击植物** | 墓碑生成路径 | ⚠️（数值 ❗Q-14） | `Board::PickGraveRisingZombieType`（`Board.cpp:2371`）、`Zombie::RiseFromGrave`（`Zombie.cpp`）、`Zombie::UpdateZombieRiseFromGrave`、`Zombie::mScaleZombie` |
| Z03 | 路障僵尸 `ZOMBIE_TRAFFIC_CONE` | 头盔吸收伤害 | ①防具**可被击落**；②**击落后僵尸接触会改变自身路线**；③**掉落在地可被植物摧毁** | SYS-A | ⚠️（"改变路线"语义 Q-15） | `Zombie::TakeHelmDamage`（`Zombie.cpp:7717`）、`Zombie::DropHelm`（`Zombie.cpp:7666`）、`Zombie::UpdateZombieWalking` |
| Z04 | 铁桶僵尸 `ZOMBIE_PAIL` | 头盔吸收伤害 | ①**穿戴时遭受固定次数攻击使防具掉落**；②**掉落可被普通僵尸捡起**；③**防具自身有血量**；④**掉地上时不受伤** | SYS-A（双资源并行 + 掉落态免伤） | ✅ 并行规则已确认；仅"次数数值"待定（Q-08） | 同 Z03；`Armor::mHitCount` |
| Z05 | 铁门僵尸 `ZOMBIE_DOOR` | `SHIELDTYPE_DOOR` 盾 | 随 SYS-A 迁移为 `ARMOR_SLOT_SHIELD` 实体（**是否也支持掉落/拾取待确认** Q-19） | SYS-A | ⚠️ | `Zombie::TakeShieldDamage`（`Zombie.cpp:7600`）、`Zombie::DropShield`（`Zombie.cpp:7539`）、`Zombie::AttachShield`/`DetachShield`（`Zombie.cpp:8811/8839`） |
| Z06 | 读报僵尸 `ZOMBIE_NEWSPAPER` | 报纸盾，掉了变狂暴 | 同上迁移（报纸大概率**不可拾取**——Q-19） | SYS-A | ⚠️ | 同 Z05 + `ZombiePhase::PHASE_NEWSPAPER_MADDENING` |
| Z07 | 橄榄球僵尸 `ZOMBIE_FOOTBALL` | 头盔吸收伤害 | 头盔实体化，可击落/可磁吸 | SYS-A | ⚠️ | `Zombie::TakeHelmDamage`、`MagnetShroomAttactItem`（`Plant.cpp:1881`） |
| Z08 | 挖掘工僵尸 `ZOMBIE_DIGGER` | 头盔 + 镐 | **提高攻击力**（数值 ❗）；**防具掉落后不会被捡起** | SYS-A `mCanBePickedUp=false` | ✅（数值 ❗） | `Zombie::UpdateZombieDigger`（`Zombie.cpp:2712`）、`Zombie::DiggerLoseAxe`、`ArmorDefinition` |
| Z09 | 巨人僵尸 `ZOMBIE_GARGANTUAR` / `ZOMBIE_REDEYE_GARGANTUAR` | 有前摇的碾压 + 可能砸植物 | **无前摇碾压非坚果类植物** | — | ✅（"非坚果类"边界见 Q-37） | `Zombie::UpdateZombieGargantuar`（`Zombie.cpp:2080`）、`Zombie::CheckSquish`（`Zombie.cpp:6555`）、`Zombie::SquishAllInSquare`、`Zombie::CanTargetPlant` |
| Z10 | 气球僵尸 `ZOMBIE_BALLOON` | 飞行，地面植物打不到、能越过植物 | **改成 PvZ2 行为**：①**可被地面植物攻击**；②**不会被地面植物阻拦** | 目标筛选（`DamageRangeFlags`） | ⚠️ | `Zombie::UpdateZombieFlyer`（`Zombie.cpp:1661`）、`Zombie::LandFlyer`（`Zombie.cpp:...`）、`Zombie::EffectedByDamage`（`Zombie.cpp:8081`）、`Plant::GetDamageRangeFlags`（`Plant.cpp:604`）、`Zombie::IsFlying` |
| Z11 | 潜水僵尸 `ZOMBIE_SNORKEL` | 潜水，需特定条件才可被打 | **死亡后防具掉在水面**（`GROUNDED`+漂浮）；**可被僵尸捡起并重新变成潜水僵尸** | SYS-A 漂浮 + 拾取后行为恢复 | ⚠️ | `Zombie::UpdateZombieSnorkel`（`Zombie.cpp:1933`）、`Zombie::CheckForPool`/`UpdateZombiePool`、`Armor::Update` |
| Z12 | 舞王僵尸 `ZOMBIE_DANCER` / `ZOMBIE_BACKUP_DANCER` | 跳舞召唤伴舞 | **原地跳舞时不受伤害**；**随从跳舞时受伤害** | 受击过滤 | ✅（边界 Q-38） | `Zombie::UpdateZombieDancer`（`Zombie.cpp:2952`）、`Zombie::EffectedByDamage`、`ZombiePhase` 中的 DANCER 相位 |
| Z13 | 撑杆跳僵尸 `ZOMBIE_POLEVAULTER` | 跳过第 1 株植物 | **落地时碾压该格植物** | — | ✅（"碾"=压死 or 伤害 Q-39） | `Zombie::UpdateZombiePolevaulter`（`Zombie.cpp:1707`）、`Zombie::SquishAllInSquare` |
| Z14 | 梯子/雪橇/坚果头（迁移影响面） | `SHIELDTYPE_LADDER`、`HELMTYPE_BOBSLED`、`HELMTYPE_WALLNUT`/`TALLNUT` | 是否一并实体化 | SYS-A | ⚠️（Q-19） | `Zombie::SetupReanimLayers`、`GetHelmDamageIndex`（`Zombie.cpp:5797`）、`GetShieldDamageIndex` |
| ZSYS-1 | **系统级**：灰烬可摧毁防具 | 灰烬当前只走 `BurnRow`/`KillAllZombiesInRadius` 杀僵尸 | 新增"防具摧毁"通道（`ATTACHED`+`GROUNDED`） | SYS-A | ✅ | `Board::KillAllZombiesInRadius`（`Board.cpp:9292`）、`Plant::BurnRow`、新增 `Board::KillAllArmorsInRadius` |
| ZSYS-2 | **系统级**：寒冰/黄油/燃烧 作用于防具 | 状态字段在僵尸上（`mChilledCounter`/`mButteredCounter`/`ApplyBurn`） | 同效果需能挂在 Armor 上并反作用僵尸 | SYS-A | ✅ | `Zombie::ApplyChill`（`7519`）、`ApplyButter`（`8517`）、`ApplyBurn`（`8661`）、`RemoveColdEffects`（`8647`） |
| ZSYS-3 | **系统级**：防具被攻击的击退 | 无 | 击退机制 | SYS-A `KnockbackArmor` | ⚠️（数值 Q-09） | 新增 |

---

## 5. 实现映射（基于真实代码）

> 本章所有函数名、行号均来自基线 `third_party/PvZ-Portable/src/`。行号用于快速定位，**重构后请以符号名为准**。

### 5.1 关键文件与职责（已核对）

| 文件 | 规模 | 承载的改动 | 备注 |
|---|---|---|---|
| `src/ConstEnums.h` | 1389 行 | `SeedType`、`ZombieType`、`HelmType`、`ShieldType`、`DamageFlags`、`DamageRangeFlags`、`RenderLayer`、`RenderObjectType`、`GameObjectType`、`GridItemType`、`GameMode`、`PlantPriority`、`PlantingReason` | 枚举**只允许尾部追加**，否则污染存档与美术索引 |
| `src/GameConstants.h` | 53 行 | `SEEDBANK_MAX=10`、`SEED_PACKET_WIDTH/HEIGHT`、`MAX_GRID_SIZE_X/Y`（实际在 `Board.h`）、`BOARD_*` | 紫卡卡槽上限若调整需动 `SEEDBANK_MAX` |
| `src/Lawn/Plant.h` / `.cpp` | 339 / 5230 行 | 全部植物改动、`PlantDefinition` 表（`gPlantDefs`）、升级判定（`IsUpgradableTo`/`IsUpgrade`） | 植物侧改动几乎全部落在这里 |
| `src/Lawn/Zombie.h` / `.cpp` | 412 / 10690 行 | 伤害管线、防具字段（`mHelmType`/`mHelmHealth`/`mShieldType`…）、状态效果、僵尸行为 | **防具系统主战场** |
| `src/Lawn/Board.h` / `.cpp` | 511 / 9499 行 | `mZombies`/`mPlants`/`mGridItems` 等 DataArray、种植合法性、更新与渲染循环、铲子、存档入口 | 防具/地砖需新增数组与循环 |
| `src/Lawn/Projectile.h` / `.cpp` | 108 / 1238 行 | 弹道命中（`DoImpact`）、溅射（`IsSplashDamage`/`DoSplashDamage`）、伤害标志（`GetDamageFlags`） | 防具目标策略的核心 |
| `src/Lawn/GridItem.h` / `.cpp` | 97 / 644 行 | 地砖载体（`GRIDITEM_*`） | SYS-B 落点 |
| `src/Lawn/SeedPacket.h` / `.cpp` | 92 / 1193 行 | 卡槽（`SeedBank::mSeedPackets[SEEDBANK_MAX]`、`mNumPackets`）、`DrawSeedPacket` | 双格卡落点 |
| `src/Lawn/CursorObject.h` / `.cpp` | 63 / 342 行 | 光标工具（含 `CURSOR_TYPE_SHOVEL`、`CURSOR_TYPE_COBCANNON_TARGET`、`mCobCannonPlantID`） | 双格模式/铲子升级的 UI 落点 |
| `src/Lawn/Challenge.h` / `.cpp` | 514 / 5336 行 | `Challenge::CanPlantAt`（第一道种植闸门）、`PlantAdded`、`ZombieAtePlant` | 紫卡规则建议在这里加"模组分支" |
| `src/Lawn/System/SaveGame.cpp` | 2829 行 | V4 分块存档 + 遗留裸内存存档 | §2.1.10 的兼容方案落点 |
| `src/Lawn/Widget/SeedChooserScreen.cpp` | — | 选卡界面（`mChosenSeeds`） | 双格卡占 2 选择位 |
| `src/Lawn/Widget/AlmanacDialog.cpp` | — | 图鉴 | 紫卡分类页 |
| `src/SexyAppFramework/SexyAppBase.cpp` | — | `.dmo` 录制/回放（`DEMO_VERSION=6`、`mDemoFileName`、`ReadDemoBuffer`、`DEMO_ASSERT_INT_EQUAL`） | §7 回放兼容 |

### 5.2 现状管线（改造前必须理解的 6 条链）

**① 伤害链（MOD-1）**

```
Projectile::DoImpact (Projectile.cpp:823)
   ├─ IsSplashDamage → DoSplashDamage → 每个 Zombie::TakeDamage
   └─ else Zombie::TakeDamage(dmg, flags)
         Zombie::TakeDamage (Zombie.cpp:7970)
            ├─ IsFlying → TakeFlyingDamage (7803)
            ├─ mShieldType != NONE → TakeShieldDamage (7600) → 溢出返回值继续
            ├─ mHelmType   != NONE → TakeHelmDamage   (7717) → 溢出返回值继续
            └─ 剩余 → TakeBodyDamage (7821) → 死亡 PlayDeathAnim (8900) + DropLoot (7277)
```

改造要点：把"按字段存在性"改成"按 `mArmors` 槽位遍历"，返回值语义**完全不变**，这样 45 条植物改动里凡是只依赖"防具吸收伤害"的条目可以零改动复用。

**② 种植链（MOD-3）**

```
Board::MouseDownWithPlant (3585)
   └─ CanPlantAt (2688)
        ├─ Challenge::CanPlantAt          ← 第一道闸门（挑战/模组自定义）
        ├─ 墓碑 / 咖啡豆 / 花盆 / 睡莲 / 泳池 / 南瓜 等逐条判定
        ├─ StageHasRoof() && !aHasFlowerPot → PLANTING_NEEDS_POT   ← 屋顶规则（P39）
        ├─ aNormalPlant->IsUpgradableTo(seed) → PLANTING_OK        ← 升级链
        └─ Plant::IsUpgrade(seed) → PLANTING_NEEDS_UPGRADE         ← 紫卡要打破这条
   → 覆盖旧植物（aNormalPlant->Die()）→ AddPlant (2071) → Plant::PlantInitialize (108)
```

**③ 渲染链**

```
Board::DrawGameObjects (6074)
   for mPlants  → RENDER_ITEM_PLANT (+ magnet items on top)
   for mCoins   → RENDER_ITEM_COIN
   for mZombies → RENDER_ITEM_ZOMBIE (+ shadow + bungee target)
   for mProjectiles → RENDER_ITEM_PROJECTILE
   ... → 统一 RenderItem 排序（Board::MakeRenderOrder, 448）
```

新增 `RENDER_ITEM_ARMOR` 段即可，无需改排序逻辑。

**④ 更新链**

```
Board::UpdateGameObjects (4953)：mPlants → mZombies → mProjectiles → mCoins → mLawnMowers
                                → mCursorPreview → mCursorObject → mSeedBank[i]
```

新增 `mArmors` 遍历，**位置建议放在 `mZombies` 之后、`mProjectiles` 之前**（掉落物需要"僵尸本帧位置已更新"再判拾取，且要在弹道命中前就位）。

**⑤ 状态效果链**

```
Zombie::ApplyChill (7519) / ApplyButter (8517) / ApplyBurn (8661) / RemoveColdEffects (8647)
Zombie::UpdateBurn (4295)          ← 燃烧周期扣血
Zombie::IsMovingAtChilledSpeed (6589) / IsImmobilizied (6584) / ApplyAnimRate (6633)   ← 速度中枢
```

Armor 状态必须复用这三个"速度中枢"，否则会出现"寒冰头盔不影响移动"的 bug。

**⑥ 存档链**（详见 §2.1.10）：`LawnSaveGame` → `WriteChunkV4` × 20 chunk（最大 `SAVE4_CHUNK_MUSIC=20`）；读端 `LawnLoadGameV4`（2244）→ `ReadChunkV4`（2041）→ `FixBoardAfterLoad`（2082）。

### 5.3 防具系统（SYS-A）落点清单

#### 5.3.1 新增文件

| 新文件 | 内容 | 行数预估 |
|---|---|---|
| `src/Lawn/Armor.h` | `ArmorType`/`ArmorSlot`/`ArmorState`/`ArmorDetachReason`、`Armor` 类、`ArmorDefinition`、`gArmorDefs` 声明 | ~150 |
| `src/Lawn/Armor.cpp` | `Armor::Update/Draw/Die`、状态机、掉落物理、漂浮、拾取检测、燃烧/寒冰/黄油计时、`AttachArmor`/`DetachArmor`/`KnockbackArmor` | ~700 |
| `src/Lawn/ArmorDefs.cpp`（可选） | `gArmorDefs` 定义表（数值集中于此，便于数值策划填） | ~120 |

#### 5.3.2 "字段级改动 vs 新类"判定表

| 改动点 | 类型 | 落点（真实符号） | 说明 |
|---|---|---|---|
| 防具实体本体 | 🆕 新类 | `Armor` / `ArmorDefinition` | 见 §2.1.2 |
| 防具数组 | 🆕 新成员 | `Board::mArmors`（`DataArray<Armor>`） | 与 `mZombies` 平级 |
| 僵尸→防具引用 | ✏️ 字段级 | `Zombie::mArmorIDs[NUM_ARMOR_SLOTS]`（新增）；`mHelmType`/`mShieldType` 降级为**镜像** | 保留旧字段以免一次性改爆 |
| 伤害分流 | 🔧 重写 | `Zombie::TakeDamage`（7970） | 把 3 个 `if (mXxxType != NONE)` 换成槽位遍历 |
| 头盔伤害 | 🔧 重写 | `Zombie::TakeHelmDamage`（7717） → 转发 `DamageArmor` | 三段外观逻辑（`GetHelmDamageIndex` 5797）保留，数据源换成 `Armor::mDamageIndex` |
| 盾牌伤害 | 🔧 重写 | `Zombie::TakeShieldDamage`（7600） → 转发 `DamageArmor` | 铁门/报纸/梯子三套图像覆盖（`SetImageOverride`）保留 |
| 掉落 | 🔧 重写 | `Zombie::DropHelm`（7666）/`DropShield`（7539） → `DetachArmor` | 现有函数里**大量硬编码轨道名**（`"anim_cone"`/`"anim_bucket"`/`"zombie_football_helmet"`/`"anim_screendoor"`/`"Zombie_paper_paper"`/`"Zombie_ladder_1"`/`"Zombie_digger_hardhat"`）——**必须搬进 `ArmorDefinition::mReanimTrackPrefix` 数据表**，这是本次重构的清债重点 |
| 佩戴 | 🔧 重写 | `Zombie::AttachShield`（8811）/`DetachShield`（8839） → `AttachArmor`/`DetachArmor` | — |
| 磁力吸 | 🔧 重写 | `Plant::MagnetShroomAttactItem`（1857）约 150 行的 `if/else if` 分支 → 查表 + 通用 `ABSORBED` | 顺带新增"吸地面防具"（A-28） |
| 灰烬 | ✏️ 新增分支 | `Board::KillAllZombiesInRadius`（9292）、`Plant::BurnRow`（4226） | 新增防具遍历 |
| 全屏卸甲 | 🆕 新函数 | `Board::StripAllArmors()`（路灯花 P23） | — |
| 全屏清空结算 | 🆕 新函数 | `Board::ClearAllArmorsForCoins()`（金盏花 P34） | — |
| 全屏冻结防具 | 🆕 新函数 | `Board::FreezeAllArmors(int theDuration)`（冰菇 P21） | — |
| 格内防具查询 | 🆕 新函数 | `Board::GetArmorsAt(int gridX, int gridY, ...)`（地刺/爆炸） | — |
| 渲染 | ✏️ 枚举+循环 | `RenderObjectType` 增 `RENDER_ITEM_ARMOR`；`RenderItem` union 增 `Armor* mArmor`；`Board::DrawGameObjects`（6074）增段 | 见 §2.1.9 |
| 更新 | ✏️ 循环 | `Board::UpdateGameObjects`（4953）增段 | 位置见 §5.2④ |
| 清理 | ✏️ 循环 | `Board::ProcessDeleteQueue`（8489） | `mDead` 回收 |
| 序列化 | ✏️ 新增 chunk | `SaveGame.cpp`：`SAVE4_CHUNK_ARMORS=21`、`SyncArmorsPortable`/`SyncArmorTailPortable`、`GetChunkSyncFn`（1965）增 case、`SyncBoardPortable`（1938）增调用 | 见 §2.1.10 |
| 僵尸初始化 | ✏️ 字段级 | `Zombie::ZombieInitialize`（143）里所有赋 `mHelmType`/`mHelmMaxHealth`/`mShieldType`/`mShieldMaxHealth` 的地方 | 改为 `Board::AddArmor` + `AttachArmor`；**这是最容易漏改的地方，共 6+ 处分支** |
| 僵尸死亡 | ✏️ 字段级 | `Zombie::PlayDeathAnim`（8900）/`DieWithLoot`（7320）/`BossDie` | 不变量 I-4 |
| 调试绘制 | 🆕 | `Board::DrawDebugText` 或 `DebugTextMode` 分支 | 验收用 |
| 场景重置 | ✏️ | `Board::DisposeBoard`/`RemoveAllZombies`/`InitLevel` | 必须清空 `mArmors` |

#### 5.3.3 迁移顺序（内部强依赖，不可乱序）

| 步 | 内容 | 完成判据 |
|---|---|---|
| A1 | 建 `Armor` 类 + `gArmorDefs` + `Board::mArmors`（**不接任何逻辑**） | 能编译、能空转 |
| A2 | `ZombieInitialize` 生成 Armor 并 `AttachArmor`，**伤害仍走旧路径**（Armor 只做展示代理） | 关卡可跑，外观无差别 |
| A3 | `TakeDamage` 改走 `DamageArmor`，旧 `mHelmHealth` 变为镜像 | 铁桶/铁门/报纸/梯子/橄榄球被打掉的表现与原版一致 |
| A4 | 掉落 → `GROUNDED` → 物理/漂浮/渲染 | 击落物能落地、水面能漂 |
| A5 | 状态效果 + 拾取 + 磁力/灰烬/金盏花/路灯花 | A-01~A-28 全部可测 |
| A6 | 存档 chunk + 经典模式门控 | 存档/读档往返一致 |

### 5.4 地砖系统（SYS-B）落点

| 改动点 | 类型 | 落点 |
|---|---|---|
| 枚举 | ✏️ 尾部追加 | `ConstEnums.h` `GridItemType` 增 `GRIDITEM_SUN_TILE=13`、`GRIDITEM_HEAL_TILE=14` |
| 生成 | 🆕 新函数 | `Board::AddSunTile(int,int)` / `Board::AddHealTile(int,int)`，**照抄 `Board::AddALadder`（`Board.cpp:453`）的写法**（`mGridItems.DataArrayAlloc()` + `MakeRenderOrder`） |
| 更新 | ✏️ 分支 | `GridItem::Update()`（`GridItem.cpp`）增两个 case；或 `Board::UpdateGridItems()` |
| 绘制 | ✏️ 分支 | `GridItem::DrawGridItem` / `DrawGridItemOverlay` |
| 铲子触发 | ✏️ 分支 | `Board::MouseDownWithTool`（3982）铲子分支 |
| 墓碑触发 | ✏️ 分支 | `Plant::UpdateGraveBuster`（1104）中墓碑 `GridItemDie()` 之后 |
| 回血 | 🆕 逻辑 | 地砖 Update 内直接改 `Plant::mPlantHealth`（注意 clamp 到 `mPlantMaxHealth`） |
| 产阳光 | ✏️ 复用 | `Board::AddCoin(x, y, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT)`（参考 `Plant::UpdateProductionPlant` 1041~1050） |
| 存档 | ✏️ 字段级 | `SyncGridItemTailPortable`（`SaveGame.cpp`）：若复用现有字段则**无需改动**；追加字段则需 chunk 版本策略（同 §2.1.10） |

### 5.5 紫卡体系（SYS-C）落点

| 改动点 | 类型 | 落点 |
|---|---|---|
| 紫卡标记 | ✏️ 字段/查表 | 建议**不新增 `SeedType`**（新卡除外，如 P05），改用 `bool IsPurpleCard(SeedType)` 查表函数（`Plant.h`），避免污染 `SeedType` 与美术索引 |
| 免基底种植 | 🔧 重写 | `Board::CanPlantAt`（2688）末尾"升级卡判定"段：`if (Plant::IsUpgrade(seed)) return PLANTING_NEEDS_UPGRADE;`（2886）改为紫卡分支 |
| 基底白名单 | 🆕 新函数 | `IsPurpleCardBase(SeedType purple, SeedType base)` + 类别位掩码（§2.3.2） |
| 属性继承 | 🆕 新函数 | `Plant::InheritFromBasePlant(const Plant* base, uint32_t mask)`，在 `Board::AddPlant`（2071）覆盖旧植物后调用 |
| 覆盖行为复用 | ✏️ | `Board::MouseDownWithPlant`（3585）中 `aNormalPlant->IsUpgradableTo(aPlantingSeedType)` 段（3789）——`IsUpgradableTo` 需感知紫卡（`Plant.cpp:2602`） |
| 双格卡占槽 | 🆕 字段 | `SeedPacket::mSlotSpan`；`SeedBank::AddSeed/RemoveSeed/UpdateWidth/GetSeedPacketPositionX` 全部改造 |
| 双格模式 | 🆕 字段+判定 | `Plant::mCobCannonMode`（`Plant.h` 新增）+ `Board::IsValidCobCannonSpot`（2307）复用为判定器 |
| 选卡 UI | ✏️ | `SeedChooserScreen` 选卡数量与排队逻辑 |
| 弹紫卡描边 | ✏️ | `DrawSeedPacket`（`SeedPacket.h:89`） |
| 图鉴 | ✏️ | `AlmanacDialog` + `AlmanacPage` 枚举 |
| 存档 | ✏️ | `SyncSeedPacketTailPortable`；建议**从 `mPacketType` 推导 `mSlotSpan` 与模式**，避免改存档格式 |

### 5.6 铲子升级（SYS-D）落点

| 改动点 | 类型 | 落点 |
|---|---|---|
| 等级状态 | 🆕 字段 | `Board::mShovelLevel`（或 `PlayerInfo`，看是否跨关保留 → Q-31） |
| 铲除后地砖 | ✏️ 分支 | `Board::MouseDownWithTool`（3982）铲子分支 |
| 光标外观 | ✏️ | `CursorObject::Draw`（`CursorObject.cpp:84` `CURSOR_TYPE_SHOVEL` 分支） |
| 显示条件 | ✏️ | `Board::mShowShovel`、`Board::DrawShovel` |
| 存档 | ✏️ | `SyncBoardBasePortable` 的 `BOARD_FIELD_*` 表追加字段（注意 chunk 版本策略） |

### 5.7 横切改动清单（按真实函数汇总）

| 真实函数（文件:行） | 一次性要满足的条目 |
|---|---|
| `Zombie::TakeDamage`（`Zombie.cpp:7970`） | ZSYS-1/2、P05、P24、P28、P29、P30、A-02/06/22/25/26 |
| `Zombie::TakeHelmDamage`（7717）/`TakeShieldDamage`（7600） | Z03/Z04/Z05/Z06/Z07/A-04/07/18 |
| `Zombie::DropHelm`（7666）/`DropShield`（7539） | A-02/07/10/18、Z03/Z04 |
| `Zombie::ApplyChill`（7519）/`ApplyButter`（8517）/`ApplyBurn`（8661） | P03、P09、P29、ZSYS-2、A-11~A-16 |
| `Zombie::IsMovingAtChilledSpeed`（6589） | A-12/13/14、P40 |
| `Zombie::EffectedByDamage`（8081） | Z10（气球）、Z12（舞王）、A-23（三线优先无防具的筛选基础） |
| `Zombie::UpdateZombieWalking`（4104） | Z01、Z02、Z03（改变路线）、P32（被缠绕防具阻拦） |
| `Zombie::CheckSquish`（6555）/`SquishAllInSquare` | Z09（无前摇碾压）、Z13（撑杆落地碾压） |
| `Zombie::ZombieInitialize`（143） | SYS-A 全部（防具生成）、Z02（变体属性） |
| `Plant::FindTargetZombie`（4770） | P06（优先无防具）、Z10（气球可被打） |
| `Plant::Fire`（4476）/`FindTargetAndFire`（732） | P01、P17、P21、P28/P29/P30 次数限制 |
| `Plant::DoRowAreaDamage`（673） | P18（整行群体 + 防具击退增强） |
| `Plant::UpdateSpikeweed`（1281）/`SpikeweedAttack`（1267）/`SpikeRockTakeDamage`（646） | P26、P27、A-20/21 |
| `Plant::MagnetShroomAttactItem`（1857） | P10、A-17、A-28 |
| `Plant::UpdateProductionPlant`（1004） | P02a/b、P16、P19、P34、T-01/T-02 |
| `Plant::MouseDown`（4184） | P02b（点击发射）、P08（手雷引爆）、P28（大卷心菜）、P44（加农炮已有） |
| `Plant::Die`（4931） | P19（死亡掉阳光）、P11（留防具） |
| `Board::CanPlantAt`（2688） | P16（重叠）、P39（屋顶）、P37~P44（紫卡）、P04a（基底） |
| `Board::MouseDownWithPlant`（3585） | P04a（基底替换）、紫卡覆盖、SD-02 |
| `Board::MouseDownWithTool`（3982） | SD-02、T-03/T-04、A-29（铲子清理地面防具） |
| `Board::KillAllZombiesInRadius`（9292） | P07（樱桃）、ZSYS-1（灰烬摧毁防具）、A-10 |
| `Board::DrawGameObjects`（6074） | A-09 层、T-07、§2.1.9 全部 |
| `Board::UpdateGameObjects`（4953） | Armor 更新、地砖更新（若不放 GridItem） |
| `Projectile::DoImpact`（`Projectile.cpp:823`） | P01、P03、P05、P24、P28/29/30 |
| `Projectile::IsSplashDamage`（390）/`DoSplashDamage`（460） | P03（3×3 溅射）、P30（含溅射击落） |
| `Board::PickGraveRisingZombieType`（2371） | Z02（墓碑变体唯一来源） |
| `Board::IsValidCobCannonSpot`（2307） | P44（双格判定复用） |
| `SeedBank::AddSeed/RemoveSeed/UpdateWidth`（`SeedPacket.h`） | P44（占两槽）、P12（窝瓜回卡） |

### 5.8 分阶段实施建议

| 阶段 | 内容 | 交付物 | 风险 |
|---|---|---|---|
| **P0 骨架** | 枚举追加、`Armor` 空类、`Board::mArmors`、经典模式开关（§7）、调试面板 | 可编译可跑、开关可切换 | 低 |
| **P1 防具只读化** | A2（生成+展示代理）、A-01 完成 | 外观无回归 | 中（`ZombieInitialize` 分支多） |
| **P2 防具伤害化** | A3（`TakeDamage` 重写）、三段外观迁移 | 原版手感不回归 | **高**（最容易出回归） |
| **P3 防具实体化** | A4/A5（掉落/漂浮/拾取/状态/磁力/灰烬/清空） | A-01~A-28 可验收 | 高 |
| **P4 地砖 + 铲子** | SYS-B + SYS-D | T-01~T-07、SD-01~SD-05 | 低 |
| **P5 紫卡** | SYS-C（含双格卡、UI） | PC-1~PC-7 | 高（涉及 UI 与存档） |
| **P6 单卡改动** | §3/§4 的 45+14 条 | 逐条验收 | 中（数量多、互相耦合在 `TakeDamage`/`DoImpact`） |
| **P7 兼容与回放** | §7 门控、`.dmo` 标记、旧档迁移 | 经典模式回归通过 | 中 |

> **建议并行度**：P2/P3 不能与"单卡改动"并行修改同一批函数（`Zombie.cpp` 的 `TakeDamage` 系列），必须排队；地砖/铲子/P4 与防具系统**无文件冲突**，可并行。

### 5.9 测试与验收要点

| 类别 | 用例 |
|---|---|
| 防具状态机 | 铁桶被打掉→落地→被普通僵尸捡起→再次被打掉；水面击落→漂浮→被潜水僵尸捡起 |
| 防具免伤 | 落地铁桶不被豌豆/西瓜伤害，但被灰烬/樱桃/地刺摧毁（对比 A-06/A-09/A-10 的差异） |
| 状态 | 寒冰头盔→僵尸减速→计时结束恢复；黄油头盔；燃烧头盔周期掉血；冰火交叉爆炸 |
| 目标策略 | 精确双发射手只掉本体血不减防具；三线射手优先选无防具目标；仙人掌双结算 |
| 紫卡 | 免基底种机枪射手；种在花盆/南瓜上应失败；玉米加农炮占两槽、单双格切换 |
| 地砖 | 铲子升级后铲植物出阳光地砖；墓碑吞噬者出回血地砖；地砖到期消失；地砖上可正常种植 |
| 存档 | 存→读往返后 `mArmors` 各状态一致；经典模式读旧档不崩 |
| 回放 | 同版本 `.dmo` 往返一致；跨版本给出明确提示而非静默分歧 |

---

## 6. 歧义与待确认问题

> **编号说明**：编号与正文交叉引用一致，**不按顺序排列**；请按"组别"列决定处理优先级。
> **原则**：任何带数值的问题，本文只登记，不给建议值。

### 6.1 A 组：阻塞开发（答案未定则无法开工）

| 编号 | 问题 | 影响 | 当前唯一确定的部分 | 需谁拍板 |
|---|---|---|---|---|
| **Q-01** | 紫卡的"**部分蘑菇、豌豆类和投手**"具体是哪些植物？机枪射手/忧郁菇/香蒲三张卡是共用一份名单还是各自不同？ | SYS-C 无法实现（**最大阻塞项**） | 只需一张 `SeedType` → 类别映射表 | 制作人/系统策划 |
| **Q-02** | 玉米加农炮"可种在**投手和豌豆**上"——是全部投手（卷心菜/玉米/西瓜）与全部豌豆（豌豆/双发/三线/机枪…）？ | 同 Q-01 | 用户点名"投手和豌豆"两类 | 同上 |
| **Q-04** | "单格模式为**迫击炮**"的具体行为：射程、弹道、是否只能打本行、装填时间、伤害与加农炮的关系？ | 无法实现 P44 | 仅知"占 1 格的另一种形态" | 同上 |
| **Q-05** | "**精确双发射手**"是**新卡**，还是对现有 `SEED_SPLITPEA` 的改写？ | P05 无法落 `SeedType` | 行为已清楚（只打本体+击退） | 同上 |
| **Q-08** | 铁桶规则：**并行已确认**（2026-11-19：`mHealth` 与 `mHitCount` 同时生效、先到者掉落）。**仍待定**：①"固定次数"的具体数值是多少？②该规则是否也适用于橄榄球头盔/铁门？（并行语义本身不再是问题） | A-04 数值/适用范围 | 并行规则已定；剩余是数值与迁移范围 | 系统策划（数值）/ 制作人（范围） |
| **Q-10** | "掉在地上时**不受伤**" vs "掉落在地**可被植物摧毁**"的边界：<br>①普通弹药能否削减地面防具血量？②"摧毁"是否仅限于特定植物（地刺/樱桃/土豆雷）？③**铲子能否移除地面防具**（A-29）？ | A-06/A-09/A-29 冲突风险 | 用户两条都说了 | 制作人 |
| **Q-14** | 墓碑变体的**体型倍率/血量/是否永远不移动**；是否受灰烬/磁力/寒冰影响；能否被强迫位移 | Z02 无法落数值 | 行为骨架已清楚 | 数值策划 |
| **Q-15** | 路障击落后"僵尸**接触会改变自身路线**"：是①绕行一格？②被推开？③改走相邻行？④只是视觉偏航？ | A-08 无法实现 | 仅知"会改变路线" | 制作人 |
| **Q-19** | 防具实体化的**迁移范围**：铁门/报纸/梯子/雪橇/坚果头/红眼 是否全部实体化？铁门和报纸是否也能掉落/被拾取？ | 决定 §2.1 工作量与 A-27 | 用户明确点了铁桶/路障/橄榄球头盔 | 系统策划 |
| **Q-26** | 紫卡继承是**种植瞬间快照**，还是**持续跟随基底**？若基底被铲/死亡，紫卡属性回退吗？ | SYS-C 数据模型根基 | 用户说"继承该植物的属性" | 系统策划 |
| **Q-27** | 血量继承规则：**取基底值**、**取两者较大**、还是**按比例换算**？升级瞬间当前血量保留比例？ | 同上 | — | 数值策划 |
| **Q-28** | 弹药/投射物类型是否继承？例：香蒲种在豌豆上 → 射豌豆还是射香蒲刺？机枪射手种在大喷菇上 → 打单体还是整行？ | 同上 | — | 系统策划 |
| **Q-29** | 水生/飞行属性是否继承？**香蒲是否仍需睡莲与泳池格**？（原版强制） | P43 无法实现 | 用户只说可种在蘑菇/豌豆/投手上 | 制作人 |
| **Q-31** | 铲子**升级条件**（商店购买？关卡解锁？成就？）与是否跨关保留 | SYS-D 无法落数据 | 用户明说"暂时不确定升级条件" | 制作人 |
| **Q-34** | 路灯花"卸下全屏僵尸防具"后，**防具去哪**？掉落在地（之后可被捡回/被植物摧毁）还是直接消失？ | P23 无法实现 | 行为（卸下+冻结）清楚 | 系统策划 |
| **Q-40** | 防具的 `mMaxHealth` 用**原版回填**（现有 `mHelmMaxHealth` 赋值）还是重新定？谁来填 `gArmorDefs`？ | 全部 A-* 数值 | 建议回填（避免重新发明） | 数值策划 |

### 6.2 B 组：影响体验（可先按默认实现，上线前定案）

| 编号 | 问题 | 影响 | 建议默认（可改） |
|---|---|---|---|
| Q-03 | `SEEDBANK_MAX = 10` 是否够用（玉米加农炮占 2 槽后实际卡片数变少，且有紫卡免基底后卡池更大） | UI/关卡配置 | 暂不改上限，观察 |
| Q-06 | "三线双发射手"与"三线射手"是否同一实体；"三线双发射手"是否也打三行 | P04a/P06 | 视为两种实体：P04a 是双发基底形态，P06 是三线本体 |
| Q-07 | "**莴苣**"对应哪个植物：`SEED_UMBRELLA`（叶子保护伞）/ `SEED_BLOVER`（三叶草）/ 其他？ | P35 无法回归 | 暂按 `SEED_UMBRELLA` 占位并标 ➖ |
| Q-13 | 捡起防具的"**普通僵尸**"是否含墓碑变体？（变体不移动，理论上捡不到） | A-05 | 仅 `ZOMBIE_NORMAL` 且非变体 |
| Q-16 | "**加速会加快寒冰失效**"：加速来源是什么（挑战模式？道具？）？倍率多少？ | A-13 | 先实现"按逻辑帧递减"，加速来源留桩 |
| Q-18 | 卷心菜/西瓜"**一次投掷击落**"是否对铁桶也生效？与 A-07 的"击落阈值"是**两条路**（强制 vs 阈值）吗？ | A-07/A-18 | 两路并存：强制击落优先于阈值判定 |
| Q-22 | 地砖全部参数：阳光地砖**时长/产量/周期**；回血地砖**时长/每次回血量/周期** | T-01/T-02 | 全部落 `gTileDefs` 常量表，值为 ❗ |
| Q-23 | 铲子铲**空地砖格**是否生成阳光地砖？铲掉地砖上的植物后地砖保留吗？ | T-04/SD-02 | 仅"铲掉植物"时生成；地砖保留 |
| Q-32 | 豌豆射手"攻击回复阳光"：**每发必回**还是概率？回多少？是否要命中才回？ | P01 | 命中才回，数值 ❗ |
| Q-33 | 向日葵点击：消耗多少阳光？发射什么弹药（阳光弹？普通豌豆？）？有无冷却？ | P02b | 数值/弹药均 ❗ |
| Q-35 | 大嘴花"取消消化时间"= 立即可以再吃？还是仅缩短为 0 帧但保留咀嚼动画？ | P11 | 视为"无消化等待，仅播完咀嚼动画即可再吃" |
| Q-36 | 窝瓜"部署一段时间后变回卡牌"：回到**卡槽**还是光标？有冷却吗？变回后是否消耗阳光？ | P12 | 回原卡槽并进入冷却，数值 ❗ |
| Q-37 | 巨人"**非坚果类**"：坚果/高坚果/南瓜头 算不算？爆炸坚果（`SEED_EXPLODE_O_NUT`）呢？ | Z09 | 参见 `HELMTYPE_WALLNUT` 语义：按"坚果家族"处理 |
| Q-38 | 舞王"**原地跳舞时不受伤害**"：是完全无敌还是只免疫弹道？灰烬/爆炸/地刺/魅惑呢？随从"受伤害"是全额？ | Z12 | 跳舞相位免疫直接伤害，灰烬类仍生效；随从正常 |
| Q-39 | 撑杆跳"落地时**碾压**"= 秒杀（等同 `Squish`）还是造成伤害？对高坚果/南瓜头是否无效？ | Z13 | 等同 `SquishAllInSquare` 秒杀，坚果类免疫 |

### 6.3 C 组：细节（可延后，不阻塞开发）

| 编号 | 问题 | 说明 |
|---|---|---|
| Q-09 | 击退公式与距离：`K_weapon`/`K_mass`/摩擦系数、各植物击退强度、防具质量分级 | 需数值策划出表；本文只给公式形状（§2.1.7） |
| Q-11 | 落地防具是否会自动消失（寿命）？还是永久存在直到被摧毁？ | 影响内存与关卡节奏 |
| Q-12 | `mFloatsOnWater == false` 的防具落水：沉底消失？还是不可到达但保留数据？ | 建议消失并播水花（`Zombie::PoolSplash` 同类效果） |
| Q-17 | 冰火交叉爆炸的**溅射范围/伤害/碎片数量与方向**（用户说"四射碎片"） | 范围 4 向固定，数值 ❗ |
| Q-20 | 磁力菇能否吸**地面防具**（`GROUNDED`）？吸了给不给金币？ | A-28 |
| Q-21 | 防具漂浮是否区分材质（铁桶会沉？） | 当前建议：凡 `mFloatsOnWater` 为 true 的一律漂浮 |
| Q-24 | 地砖是否**阻止种植**、是否算 `GRIDITEM` 占用导致墓碑无法生成 | 建议都不阻止 |
| Q-25 | 地砖是否被灰烬/爆炸/弹坑移除 | 建议：灰烬不移除，弹坑（`GRIDITEM_CRATER`）覆盖时移除 |
| Q-30 | 紫卡是否需要**购买解锁**？在图鉴中是否单独分类？ | 影响商店/存档 |
| Q-41 | 火炬树桩"反伤"的**触发条件**：被僵尸啃？被踩？还是"任何伤害来源反弹"？ | P15 的关键歧义 |
| Q-42 | 花盆"给其上植物回血"的**触发方式**：周期回血 or 被啃时回血？对南瓜头内的植物有效吗？ | P41 |
| Q-43 | 金盏花结算公式：血量/种类/数量三者的**权重关系**；清空的防具是否给"摧毁"特效 | P34 |
| Q-44 | 向日葵"被啃食**掉阳光**"是掉 `Coin`（可拾取）还是直接加 `mSunMoney`？掉几次？ | P02a |
| Q-45 | 燃烧对防具的**扣血速率**与是否"烧到摧毁为止"；离开火源后是否继续燃烧 | P09/A-15 |
| Q-46 | "**加速**"效果在现版本是否已存在？若不存在，A-13 的"加速加快寒冰失效"如何验证 | 与 Q-16 联动 |
| Q-47 | 一格内允许多个 `GridItem`（现有 `GetGridItemAt` 按类型查，多类型可共存）；阳光地砖 + 回血地砖同格是否允许 | SYS-B 数据模型 |
| Q-48 | 精确双发射手（P05）及其他可能新增卡的 `SeedType` **枚举位置**与美术资源来源 | 影响 `ConstEnums.h` 与 `gPlantDefs` |
| Q-49 | 变体普通僵尸"体型变大"是 `mScaleZombie` 缩放还是新 reanim | Z02 美术成本 |
| Q-50 | 巨人"无前摇碾压"是否也影响 `Zombie::CheckSquish` 之外的其他碾压路径（Boss 践踏 `BossStompContact`） | Z09 |

---

## 7. 兼容性影响与"经典模式"开关建议

### 7.1 对 `.dmo` 回放的影响（已核对代码）

| 事实 | 位置 | 结论 |
|---|---|---|
| `.dmo` 是**输入流回放**：记录 `DEMO_MOUSE_POSITION` / `DEMO_KEY_DOWN` / `DEMO_KEY_UP` / `DEMO_KEY_CHAR` / `DEMO_MOUSE_WHEEL` 等命令，按 update tick 重放 | `SexyAppFramework/SexyAppBase.h` 的 `DemoCommand` 枚举 | 回放**不存状态**，只存输入 ⇒ 任何玩法逻辑变化都会导致分歧 |
| 文件头含 `DEMO_FILE_ID = 0x42BEEF78`、`DEMO_VERSION = 6`；版本不符 **直接拒绝** | `SexyAppBase.cpp:85-86, 457-471` | 破坏性改动若升 `DEMO_VERSION`，旧 `.dmo` **直接不可放** |
| 程序版本标签不符**只告警不拒绝**："replay may diverge" | `SexyAppBase.cpp:493-495` | 默认行为是"允许放但可能分歧"，**风险最高** |
| 有确定性断言命令 `DEMO_ASSERT_INT_EQUAL` / `DEMO_ASSERT_STRING_EQUAL`、`DEMO_SYNC` | 同上 | 可用于"同版本自检" |
| 分歧检测：`if (mDemoCommandQueued && mUpdateCount != mDemoQueuedSince)` → "the replay has diverged" | `SexyAppBase.cpp:2164` | 已有检测点，可复用为"改版模式下拒绝回放"的闸门 |

**建议方案**

| 建议 | 内容 |
|---|---|
| R-1 | **不改** `DEMO_VERSION`（保持 6），避免一刀切禁掉所有旧回放；改为在 `.dmo` 里追加一个 **marker**：`DemoAddMarker("ruleset=classic|mod")` + `DemoAddMarker("modver=<版本号>")`（`DemoMarker` 机制已存在：`mDemoMarkerList`） |
| R-2 | 播放前校验：`ruleset`/`modver` 与当前不一致 → **明确提示并拒绝**（而不是静默分歧）；仅在 `RULESET_CLASSIC` + 同 `modver` 时允许播放 |
| R-3 | 经典模式下**所有新系统必须完全旁路**（见 §7.3 矩阵），使 `RULESET_CLASSIC` 的确定性等价于原版 |
| R-4 | 录制时把规则集写进 marker（默认按当前 `mRuleset`） |

### 7.2 对 `.v4` 存档的影响

| 场景 | 现状行为（代码事实） | 改动后行为 | 建议 |
|---|---|---|---|
| 旧读端读新档（新增 `SAVE4_CHUNK_ARMORS=21`） | `ReadChunkV4` → `GetChunkSyncFn` 返回 null → `return true` **静默跳过** | 不崩，但**防具全部丢失** | 可接受；若防具丢失会导致僵尸"无甲"，需在读档后按 `mHelmType` 镜像字段**重建**（这就是保留镜像字段的价值） |
| 新读端读旧档 | 缺 chunk → `mArmors` 为空 | 需 `FixBoardAfterLoad` 中按 `Zombie::mHelmType/mShieldType` **反向生成 Armor** | **必须实现**，否则旧档打开后所有防具消失 |
| 改既有 chunk 字段序列 | `chunkVersion != SAVE4_CHUNK_VERSION(1)` → **整档加载失败** | 灾难 | **禁止**：给僵尸/植物加字段时优先用"新增 fieldId"而不是改既有 tail 序列 |
| 结构体新增字段 + 遗留裸内存路径 | `SyncBoard` 用 `sizeof(Board)` / `sizeof(T)` 裸拷贝 | 崩溃或数据错乱 | 遗留路径必须**版本门控**：仅 `RULESET_CLASSIC` + 旧版本号开放；新存档一律走 V4 |
| `SAVE_FILE_V4_VERSION` | 版本号不符直接失败 | — | 若必须升，需同时提供"旧档迁移器" |

### 7.3 经典模式开关（推荐方案）

**数据模型**

```cpp
// ConstEnums.h
enum RulesetType : int32_t {
    RULESET_CLASSIC = 0,   // 原版行为（默认；用于旧存档/旧回放/回归测试）
    RULESET_MOD     = 1,   // 改版行为（全部新系统生效）
    NUM_RULESETS
};

// Board.h
RulesetType mRuleset;      // 本局规则集，进存档

// PlayerInfo（系统/System/PlayerInfo.h）
RulesetType mDefaultRuleset;  // 用户偏好，新建关卡时的默认值
```

**取值优先级**：读档时以存档内 `mRuleset` 为准 → 新建关卡用 `PlayerInfo::mDefaultRuleset` → 兜底 `RULESET_CLASSIC`。

**门控矩阵（逐系统）**

| 系统/条目 | `RULESET_CLASSIC` | `RULESET_MOD` | 门控点（真实位置） |
|---|---|---|---|
| 防具实体（SYS-A） | 不创建 Armor，走原 `mHelmType`/`mShieldType` 路径 | 全量启用 | `Zombie::ZombieInitialize`（143）头部 |
| 防具掉落/拾取/漂浮 | 关闭 | 启用 | `DetachArmor` / `CanPickUpArmor` |
| 灰烬摧毁防具 | 关闭 | 启用 | `Board::KillAllZombiesInRadius`（9292）新增分支 |
| 冰/火/黄油对防具 | 关闭 | 启用 | `ApplyChill`/`ApplyButter`/`ApplyBurn` |
| 地砖（SYS-B） | 不生成 | 启用 | `Board::AddSunTile` / `AddHealTile` 内 `if (mRuleset != RULESET_MOD) return nullptr;` |
| 铲子升级（SYS-D） | `mShovelLevel` 恒为 0 | 启用 | `MouseDownWithTool`（3982） |
| 紫卡（SYS-C） | 走原 `IsUpgrade` 规则 | 启用免基底 + 继承 + 双格卡 | `Board::CanPlantAt`（2688）、`Plant::IsUpgrade`（5124） |
| 屋顶免花盆（P39） | 保留 `PLANTING_NEEDS_POT` | 放开 | `Board::CanPlantAt:2806` |
| 单卡改动（§3/§4） | 全部回退 | 启用 | 各改动点统一加 `IsModRuleset()` 判定 **或** 用数据表（推荐后者，见下） |
| 存档 chunk（`SAVE4_CHUNK_ARMORS`） | 不写 | 写 | `SyncBoardPortable`（1938） |

**降低门控成本的建议**：单卡改动**不要**在每个 `if` 里塞 `mRuleset` 判断（会污染 45+14 个点）。推荐：

1. **数据驱动**：把差异全部放进数据表（`gPlantDefs` / 新增 `gModPlantRules` / `gArmorDefs` / `gTileDefs`），经典模式下加载原版表，改版模式加载 mod 表；
2. **行为开关集中化**：新增 `RulesetRules` 单例（`bool EnableArmorEntities()`, `bool EnableSunTiles()`, `bool EnablePurpleCards()`, `int PurpleCardBaseMask()` …），所有分支只查这一个对象；
3. **差异最大的 3 处**（`Zombie::TakeDamage`、`Board::CanPlantAt`、`Board::MouseDownWithTool`）允许显式分支，其余全部走数据表。

### 7.4 版本与降级矩阵

| 输入 \ 运行 | 经典模式 | 改版模式 |
|---|---|---|
| 原版 `.v4` 存档 | ✅ 完整可读 | ⚠️ 读取后按镜像字段重建防具；紫卡/地砖缺失（视为无） |
| 改版 `.v4` 存档（含 Armor chunk） | ⚠️ 跳过 Armor chunk + 按镜像重建（信息损失可接受） | ✅ 完整 |
| 原版 `.dmo` | ✅ 允许（逻辑等价） | ⛔ 应拒绝（必然分歧） |
| 改版 `.dmo` | ⛔ 拒绝 | ✅ 允许（校验 `modver`） |
| 遗留裸内存存档 | ✅ 仅经典模式 | ⛔ 拒绝并提示 |

### 7.5 需要在评审时一并确认的兼容决策

| 编号 | 决策 | 影响 |
|---|---|---|
| CP-1 | 是否保留 `Zombie::mHelmType`/`mHelmHealth`/`mShieldType` 作为镜像字段 | 直接决定"旧档能否优雅降级"，**建议保留至少一个大版本** |
| CP-2 | 是否升 `SAVE_FILE_V4_VERSION` | 升则旧档全废，**建议不升**（用新增 chunk + fieldId） |
| CP-3 | 是否升 `DEMO_VERSION` | **建议不升**（用 marker 校验，见 R-1/R-2） |
| CP-4 | 经典模式默认值 | **建议默认 `RULESET_CLASSIC`**，避免老玩家误触发 |
| CP-5 | 是否提供"存档迁移器"（旧档 → 新档一次性转换） | 若 CP-2 不升则不需要 |

---

## 附录 A：用户口述条目 → 本文条目覆盖索引

> 用于自查"无遗漏、无擅自增删"。左列按用户口述顺序。

### A.1 系统层

| 用户口述 | 本文条目 |
|---|---|
| 铲子升级后铲除留下阳光地砖（升级条件/时长不确定） | SYS-D（SD-01~SD-05）、T-01、Q-22、Q-31 |
| 屋顶取消必须种花盆 | P39 |
| 紫卡不需基底即可种植 | SYS-C（PC-1） |
| 种在基底上继承属性 | §2.3.3、Q-26~Q-29 |
| 吸金磁暂不按紫卡设计 | P46（➖） |
| 机枪射手/忧郁菇/香蒲可种在部分蘑菇、豌豆、投手 | P37/P38/P43、Q-01 |
| 玉米加农炮占两卡槽、可种投手和豌豆、单格迫击炮/双格加农炮 | P44、§2.3.4、Q-02、Q-04 |
| 钢地刺可攻击铁制防具并提高血量 | P27 |
| 冰瓜无改动 | P45（➖） |
| 防具是独立实体、有自身血量、被攻击会被击退、水上防具漂浮 | SYS-A（A-01~A-03） |
| 铁桶：固定次数掉落、可被普通僵尸捡起、有血量、地上不受伤 | A-04~A-06、Q-08、Q-10 |
| 路障：可被击落、击落后改变路线、落地可被植物摧毁 | A-07~A-09、Q-15 |
| 普通僵尸变体（墓碑随机、体型大、血高、不动、不攻击） | Z02、Q-14、Q-49 |
| 巨人无前摇碾压非坚果类 | Z09、Q-37 |
| 矿工提高攻击力、防具掉落后不被捡起 | Z08 |
| 气球改 PvZ2 行为 | Z10、C-04 |
| 潜水死亡后防具掉水面可被捡起重新潜水 | Z11、A-03 |
| 灰烬可摧毁防具 | ZSYS-1、A-10 |
| 寒冰可作用防具并失效、戴寒冰防具减速、加速加快失效 | A-11~A-13、Q-16、Q-46 |
| 舞王原地跳舞不受伤害、随从跳舞受伤害 | Z12、Q-38 |
| 撑杆跳落地碾压该格 | Z13、Q-39 |
| 防具受到击退、黄油、燃烧 | A-02、A-14、A-15、ZSYS-2 |

### A.2 植物层

| 用户口述 | 本文条目 |
|---|---|
| 豌豆射手（攻击回阳光） | P01、Q-32 |
| 向日葵（被啃掉阳光；点击消耗阳光发射） | P02a、P02b、Q-33、Q-44 |
| 花盆（给其上植物回血）×2 | P41（合并，C-02）、Q-42 |
| 坚果（肉盾+近战，吸金磁动画） | P13 |
| 寒冰豌豆（寒冰子弹、3×3 溅射减速、命中冻结） | P03 |
| 阳光菇（可重叠、立即产阳光后死、长大后多阳光后消失） | P16 |
| 小喷菇（变大体型"大喷菇"、非群攻、一次多弹） | P17 |
| 大喷菇（群攻整行、对防具击退增强） | P18 |
| 胆小菇（越远越快、恐惧产阳光、铲除/死亡掉阳光） | P19 |
| 路灯花（卸全屏防具、全屏冻结） | P23、Q-34 |
| 双发射手（种豌豆上→三线双发；单独攻速加倍）×2 | P04a/P04b（C-01）、Q-06 |
| 精确双发射手（打本体不打防具） | P05、Q-05、Q-48 |
| 樱桃（3×3 爆炸、5×5 炸飞防具、防具撞僵尸） | P07、A-19 |
| 土豆雷（立即就绪、3×3、可花阳光手动引爆、可摧毁防具） | P08 |
| 大嘴花（取消消化、吃带甲僵尸后死亡留防具） | P11、Q-35 |
| 墓碑吞噬者（留回血地砖） | P42、T-02 |
| 魅惑菇（魅惑、大幅提高被魅惑僵尸攻击力） | P20 |
| 冰菇（冻结全屏僵尸和防具） | P21、A-11 |
| 睡莲（接触同归于尽） | P31 |
| 三线（三个追踪豌豆、优先无防具） | P06、A-23 |
| 缠绕水草（周期性缠前后格、水上防具缠绕、被缠绕防具阻拦） | P32 |
| 火爆辣椒（燃烧整列、防具燃烧扣血、灼烧穿甲僵尸、冰冻防具爆炸碎片） | P09、A-15、A-16、Q-17 |
| 窝瓜（部署后变回卡牌） | P12、Q-36 |
| 火炬树桩（反伤对防具与本体、加血） | P15、A-25、Q-41 |
| 高坚果（加血） | P14 |
| 海蘑菇（攻击给自己加血） | P22 |
| 仙人掌（穿透、同时伤害僵尸和防具） | P24、A-26 |
| 杨桃（攻击掉阳光） | P25 |
| 南瓜（无改动） | P36（➖） |
| 地刺（对地上防具伤害、可透过防具打僵尸） | P26、A-20 |
| 卷心菜投手（数次后死亡、花阳光投大卷心菜即死、一次击落路障） | P28、A-18 |
| 玉米投手（无限制、对防具黄油、穿黄油防具僵尸减速） | P29、A-14 |
| 西瓜投手（无限制、一次击落路障和铁桶含溅射、对本体伤害） | P30、A-18 |
| 咖啡豆（唤醒+加快蘑菇生长） | P33 |
| 大蒜（换行和减速） | P40 |
| 莴苣（无改动） | P35（➖、C-07、Q-07） |
| 金盏花（清空全屏防具、按血量/种类/数量得金币） | P34、Q-43 |
| 磁力菇（吸铁质防具、消化得金币） | P10、A-17、A-28 |

## 附录 B：需数值策划填写的常量清单

| 常量/表 | 内容 | 项数 |
|---|---|---|
| `gArmorDefs[]` | 每类防具：`mMaxHealth`/`mMass`/`mHitCountLimit`/`mIsMagnetic`/`mFloatsOnWater`/`mCanBePickedUp` | ~13 种 |
| `KNOCKBACK_*` | `K_weapon`（各武器）、`K_mass`、`a_friction`、`IMPULSE_KNOCKDOWN_THRESHOLD` | ~6 |
| `gTileDefs[]` | 阳光地砖（时长/周期/产量）、回血地砖（时长/周期/回血量） | 6~8 |
| `SHOVEL_*` | 升级等级、地砖参数引用 | ~3 |
| 单卡数值 | P01 回阳光、P02a 掉阳光、P02b 点击消耗、P03 冻结时长、P14/P15 血量、P16 阳光数量、P17 子弹数、P19 攻速曲线、P20 魅惑倍率、P21 冻结时长、P22 回血、P23 冻结时长、P28 投掷次数/阳光、P34 结算、Z08 攻击力、Z02 变体数值 | ~18 |
| 冰火交叉 | 爆炸溅射范围/伤害/碎片 | ~3 |

> 上述全部落在**具名常量或数据表**中，禁止内联魔法数字（见 §0.1）。

## 附录 C：本文未覆盖/明确不做的事项

| 项 | 状态 | 原因 |
|---|---|---|
| 平衡性评估（强弱、性价比） | 不做 | 任务明确"不要把平衡性当工作内容" |
| 具体数值 | 不做 | 用户未给出，一律"待定"并登记 |
| 代码实现 | 不做 | 本文只到接口与落点一级 |
| 美术资源制作 | 不做 | 只登记需求（紫卡描边、地砖贴图、铲子升级外观、防具碎屑） |
| 新植物/新僵尸的原创设计 | 不做 | 用户清单只有改动项与"精确双发射手"一个疑似新卡 |
| 挑战/小游戏模式的逐模式适配 | 未展开 | 需在 CP-4 定案后按模式补充（Q-03 关联） |

