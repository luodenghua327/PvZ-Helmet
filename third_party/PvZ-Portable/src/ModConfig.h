/*
 * ModConfig.h -- 改版配置（本站分支的唯一数入口）
 *
 * 本文件属?只改代码"的改版工程：扢有玩法数值集中在这里?
 * 不修?main.pak、不修改 properties/、不修改界面美术与布屢?
 * 原版数写在注释里，方便对照与回滚? */

#pragma once

namespace ModConfig
{
// ---- 阳光经济 ----
// 冒险模式第一关（1-1）初始阳光：原版 150
constexpr int ADVENTURE_FIRST_LEVEL_SUN = 500;
// 冒险模式其余关卡初始阳光：原?50
constexpr int ADVENTURE_START_SUN = 200;

// ---- 植物改动 ----
// 豌豆射手：每攻击丢次（每发射一发豌豆）在自身位置生?25 阳光：原?0
// 实现?生成可捡的阳?（与向日葵同?COIN_MOTION_FROM_PLANT），
// 数必须是 25 的整数（阳光币面?25）；设为 0 即关闭该改动?
constexpr int PEASHOOTER_SUN_PER_ATTACK = 25;

// 向日葵：右键点击消阳光，发射丢枚阳光弹」（直线飞行、命中僵尸成伤害?// 单次消的阳光：原版没有这个技能（设为 0 即关闭）
constexpr int SUNFLOWER_SUNSHOT_COST = 200;
// 阳光弹命中伤害（豌豆?20?
constexpr int SUNFLOWER_SUNSHOT_DAMAGE = 100;

// 向日葵：被僵尸啃食时掉落阳光（机制照抄我是僵尸模式里的向日葵?// 原版普模式不掉落；每咬掉 40 点生命（丢个阶段）掉一?25 阳光的阳光币?// 数?= 每个阶段掉多少阳光，必须?25 的整数；0 = 关闭（恢复原版普通模式行为）?// 注意：我是僵尸模式自身的行为不受此开关影响，始终按原版掉落?
constexpr int SUNFLOWER_SUN_WHEN_EATEN = 25;

// ---- 防具（路?/ 交锥?---
// 戴在僵尸头上的路障：衢量大幅提高（原版 370?
constexpr int CONE_HELM_MAX_HEALTH = 3000;
// 挨打多少次后防具整块掉落? = 关闭掉落，回原?打碎消失"?
constexpr int CONE_HELM_DROP_HITS = 20;
// 掉落到地面后防具自身的血量（植物可以打掉它；打掉即消失）
constexpr int CONE_DROPPED_MAX_HEALTH = 800;
// 僵尸掉防具后再次拾取的冷却（帧）；报纸僵尸单独缩短
constexpr int HELM_PICKUP_COOLDOWN = 240;
constexpr int NEWSPAPER_PICKUP_COOLDOWN = 120;
// 掉落地面的防具是否能被经过的僵尸（没戴防具的）捡起重新戴上：1 = 可以? = 不可?
constexpr int CONE_DROPPED_PICKUPABLE = 1;
// 地面上的防具是否算作植物?目标"? = 本行前方有掉落防具时射手会主动开火打它（即使没有僵尸?
constexpr int CONE_ATTRACTS_PLANTS = 1;

// ---- 防具（铁桶）----
// 戴在僵尸头上的铁桶：衢量大幅提高（原版 1100?
constexpr int BUCKET_HELM_MAX_HEALTH = 5000;
// 挨打多少次后铁桶整块掉落? = 关闭掉落，回原?打碎消失"?
constexpr int BUCKET_HELM_DROP_HITS = 30;
// 掉落到地面后铁桶自身的血量（植物可以打掉它；打掉即消失）
constexpr int BUCKET_DROPPED_MAX_HEALTH = 1500;
// 掉在地上的铁桶被植物打中时，向远离植物的方向撞的像素距离（可累加）? = 不动
constexpr float BUCKET_DROPPED_KNOCKBACK = 36.0f;

// ---- 阳光自动收集 ----
// 1 = 关卡内的阳光（天上掉的植物产的阳光币）落地后自动收取? = 原版手动点击
constexpr int AUTO_COLLECT_SUN = 1;
// 从出现到自动收走的延迟（帧），留丢点时间让玩家看到阳光掉出?
constexpr int AUTO_COLLECT_SUN_DELAY = 60;

// ---- 第二批植物改动（数?0 = 关闭该改动）----
// 寒冰射手：每次攻击掉多少阳光
constexpr int SNOWPEA_SUN_PER_ATTACK = 25;
// 双发射手：每次攻击掉多少阳光
constexpr int REPEATER_SUN_PER_ATTACK = 25;
// 坚果墙：被僵尸每啃掉 40 衢（一个阶段）掉多少阳?
constexpr int WALLNUT_SUN_WHEN_EATEN = 0;
// 樱桃炸弹：爆炸时掉多少阳?
constexpr int CHERRYBOMB_SUN_ON_EXPLODE = 125;
// 土豆雷：爆炸时掉多少阳光
constexpr int POTATOMINE_SUN_ON_EXPLODE = 75;
// 大嘴花：每吞掉一只僵尸掉多少阳光
constexpr int CHOMPER_SUN_PER_KILL = 50;
// 第二批：防御 / 反伤?
constexpr int TALLNUT_PLANT_HEALTH = 16000;
constexpr int TORCHWOOD_PLANT_HEALTH = 600;
constexpr int WALLNUT_REFLECT_THRESHOLD = 100;
constexpr int WALLNUT_REFLECT_AREA_DAMAGE = 50;
constexpr int TALLNUT_REFLECT_THRESHOLD = 100;
constexpr int TALLNUT_REFLECT_AREA_DAMAGE = 80;
constexpr int TORCHWOOD_REFLECT_THRESHOLD = 60;
constexpr int TORCHWOOD_REFLECT_AREA_DAMAGE = 40;
constexpr float REFLECT_AREA_RADIUS = 100.0f;
// [PVZ-MOD] batch 4
constexpr int SUNSHROOM_OVERLAP = 1;              // 1 = sun-shroom may be planted on an occupied cell
constexpr int SUNSHROOM_SUN_ON_PLANT = 50;        // sun given immediately when planted on another plant (then it dies)
constexpr int SUNSHROOM_GROW_FRAMES = 3600;       // frames until a solo sun-shroom grows up (+300%)
constexpr int SUNSHROOM_GROWN_SUN_COUNT = 3;      // sun coins dropped when a grown sun-shroom disappears
constexpr int PUFFSHROOM_GROW_FRAMES = 3600;      // frames until puff-shroom grows into a big burst shooter (+300%)
constexpr int PUFFSHROOM_GROWN_BURST = 3;         // extra puffs per shot when grown
constexpr float PUFFSHROOM_GROWN_SCALE = 1.35f;  // visual scale when puff-shroom grows (vanilla has no big art)
constexpr int SUNSHROOM_VANILLA_GROW = 1;       // 1 = also trigger vanilla anim_grow/anim_bigidle so the sprite grows
constexpr int SCAREDY_FAR_EXTRA_TICK = 1;         // extra launch countdown per frame when no near zombie
constexpr int SCAREDY_FEAR_SUN_INTERVAL = 300;   // frames between fear sun coins
constexpr int SCAREDY_SUN_ON_DEATH = 25;
constexpr int SQUASH_RETURN_CARD = 0;             // 1 = 窝瓜砸完后种子卡回到卡槽
constexpr int SQUASH_REFRESH_TIME = 2000;         // 窝瓜种子卡冷却（毫秒，原版 3000）
constexpr int PEASHOOTER_REFRESH_TIME = 500;
constexpr int SUNFLOWER_REFRESH_TIME = 500;
constexpr int WALLNUT_REFRESH_TIME = 1500;
constexpr int CHERRYBOMB_REFRESH_TIME = 2500;
constexpr int SQUASH_CARD_COOLDOWN = 600;
// 砸罐子（Vasebreaker）式回卡：砸完后卡片立即原地恢复可用，不进入冷却
constexpr int SQUASH_CARD_INSTANT = 1;
// [PVZ-MOD] 模仿者：种在其它植物上，变换动画结束后自身消失，掉落一张该植物的卡（固定 125 阳光）
constexpr int IMITATER_COPY = 1;
constexpr int IMITATER_CARD_COST = 125;
constexpr int IMITATER_CARD_LIFETIME = 3600;
// [PVZ-MOD] batch 10: 窝瓜放置一段时间没砸到僵尸 -> 原地掉一张不花阳光的窝瓜卡
constexpr int SQUASH_IDLE_CARD = 1;               // 1 = 空闲超时后原地掉可用窝瓜卡
constexpr int SQUASH_IDLE_FRAMES = 1800;
constexpr int SQUASH_IDLE_CARD_LIFETIME = 2400;  // dropped free squash card stays this many frames

// 墓碑吞噬者吞掉墓碑后留下的回血地砖
constexpr int GRAVEBUSTER_HEAL_TILE = 1;
constexpr int HEAL_TILE_LIFETIME = 6000;   // 地砖存在帧数（约 60 秒）
constexpr int HEAL_TILE_INTERVAL = 100;    // 每多少帧回一次血
constexpr int HEAL_TILE_AMOUNT = 50;       // 每次回多少血

// 魅惑菇：被魅惑的僵尸啃咬其它僵尸时的伤害倍率（1 = 原版 4 点/口）
constexpr int CHARMED_ZOMBIE_DAMAGE_MULT = 5;

// 咖啡豆：唤醒蘑菇之外，额外推进阳光菇 / 小喷菇的成长计时
constexpr int COFFEEBEAN_SPEEDUP_GROW = 1;
constexpr int COFFEEBEAN_GROW_JUMP = 900;  // 直接加这么多成长帧（阳光菇/小喷菇的 GROW_FRAMES 都是 900）          // 空闲多少帧后掉落（约 18 秒）
// [PVZ-MOD] batch 6: lily pad
constexpr int LILYPAD_SUICIDE = 1;          // 1 = 僵尸踩到睡莲立刻同归于尽
constexpr int LILYPAD_SUICIDE_RANGE = 42;

// 荷叶击杀僵尸的动画是否套用缠绕水草（拖入水下 + 水花 + 落水音效）；0 = 原来的普通水花
constexpr int LILYPAD_KELP_ANIM = 1;

// 隐藏突袭：开局在最右边 N 列随机选 2-5 个格子（不显示、不可见），
// 经过一段随机时间后从土里冒出僵尸（墓碑拉起动画）；格子上有植物时会先被啃掉。
constexpr int HIDDEN_AMBUSH = 1;              // 0 = 关闭
constexpr int AMBUSH_ZOMBIE_MULTIPLIER = 1;   // 1 = 埋伏僵尸数量跟随设置里的僵尸数量倍率
constexpr int AMBUSH_MIN_COUNT = 2;           // 最少格子数
constexpr int AMBUSH_MAX_COUNT = 5;           // 最多格子数
constexpr int AMBUSH_COLUMNS = 4;             // 取最右边几列
constexpr int AMBUSH_SETUP_FRAMES = 30;       // 开局多少帧后开始选址
constexpr int AMBUSH_DELAY_MIN_FRAMES = 2400;  // 冒出延迟下限（帧，约 24 秒）
constexpr int AMBUSH_DELAY_MAX_FRAMES = 6000; // 冒出延迟上限（帧，约 60 秒）
constexpr int AMBUSH_EAT_PLANT = 1;
constexpr int AMBUSH_REPEAT = 1;                    // 1 = 一轮打完后换格子继续埋伏（整局持续）
constexpr int AMBUSH_REPEAT_MIN_FRAMES = 3000;      // 下一轮最短间隔（帧，100 帧/秒）
constexpr int AMBUSH_REPEAT_MAX_FRAMES = 6000;      // 下一轮最长间隔            // 格子上有植物时是否先啃掉
constexpr int AMBUSH_FREEZE_UNTIL_RISEN = 1;   // 未完全出土前完全不能移动
constexpr int CHOMPER_ARMOR_HP_LIMIT = 6000;     // 累计吃下的防具总血量达到此值：撑死
constexpr int CHOMPER_ARMOR_DIGEST_RATE = 1;     // 每帧消化的防具血量（20/20）
constexpr int CHOMPER_ARMOR_PILE = 1;            // 撑死后在原地留下防具堆
constexpr int CHOMPER_PILE_HP = 2000;
constexpr int CHOMPER_PILE_KELP_IMAGE = 1;            // 防具堆血量（僵尸可以慢慢啃掉、铲子可铲）
// [PVZ-MOD] batch 9: tangle kelp
constexpr int TANGLEKELP_PERIODIC = 1;            // 1 = 水草留在场上，每隔一段时间把前后一格僵尸缠入水下
constexpr int TANGLEKELP_INTERVAL = 3000;         // 两次缠绕之间的帧数（30 秒）
constexpr float TANGLEKELP_RANGE = 120.0f;        // 缠绕范围（像素，约前后各一格）
constexpr int TANGLEKELP_TANGLE_ARMOR = 1;        // 1 = 同时给水上的掉落防具加上缠绕效果
constexpr int TANGLEKELP_ARMOR_TANGLE_TIME = 3600; // 防具缠绕持续时间（帧，覆盖下一次缠绕间隔）
constexpr int TANGLEKELP_BLOCK_ARMOR = 1;         // 1 = 僵尸会被缠绕中的水上防具拦住
constexpr int SCAREDY_FEAR_FORM = 1;             // 1 = 完整恐惧形态：僵尸靠近缩起、缩着掉阳光、走了站起来
// [PVZ-MOD] batch 5: repeater variants
constexpr int REPEATER_ALONE_EXTRA_TICK = 1;      // extra launch countdown per frame when planted alone (double fire rate)
// [PVZ-MOD] batch 6: shooters / lobbers vs armor
constexpr int SNOWPEA_SPLASH_RADIUS = 58;         // px; snow pea hits nearby zombies too (horizontal half of 115)
constexpr int SNOWPEA_SPLASH_DAMAGE = 10;         // extra damage to nearby zombies
constexpr int SNOWPEA_SPLASH_FREEZE = 1;          // 1 = briefly freeze nearby zombies
constexpr int SNOWPEA_FREEZE_FRAMES = 200;        // direct-hit freeze duration (vanilla 300-600)
constexpr int SNOWPEA_LAUNCH_RATE = 170;          // attack interval (vanilla 150, peashooter 150)
constexpr int MELON_KNOCKS_HELM = 1;              // melon / winter melon knock the helmet off
constexpr int WINTERMELON_FREEZE_FRAMES = 120;    // 冰瓜直击：短暂冰冻帧数（1.2 秒）
constexpr int WINTERMELON_SPLASH_SLOW = 1;        // 冰瓜溅射：只减速不冰冻
constexpr int CORN_BUTTER_SLOW = 1;               // kernel / butter slows the zombie
constexpr int CHERRYBOMB_BLAST_ARMOR = 1;         // cherry bomb launches dropped armor in a 5x5 area
constexpr int CHERRYBOMB_ARMOR_KNOCKBACK = 400;   // px of launch distance
constexpr int JALAPENO_BURN_ARMOR_DAMAGE = 1500;  // jalapeno destroys dropped armor (max bucket HP), never zombie damage
// [PVZ-MOD] batch 7: chomper / potato mine / cabbage-pult vs armor
constexpr int POTATOMINE_ARMOR_BLAST = 1;          // potato mine blast also damages dropped armor
constexpr int POTATOMINE_ARMOR_DAMAGE = 500;
constexpr int CHOMPER_EAT_ARMOR_DIES = 0;   // 旧规则已停用（改为下面的防具堆机制）          // chomper eats an armored zombie -> armor drops, chomper dies
constexpr int CHOMPER_NO_DIGEST = 1;               // 1 = skip the long digest time
constexpr int CABBAGE_KNOCKS_HELM = 1;             // cabbage knocks the helmet off in one hit
constexpr int CABBAGEPULT_THROW_LIMIT = 5;         // throws before the plant dies (0 = unlimited)
constexpr int CABBAGEPULT_BIG_COST = 100;          // sun cost of the manual big cabbage throw
constexpr int CABBAGEPULT_BIG_DAMAGE = 400;        // damage of the manual big cabbage

// [PVZ-MOD] batch 8: homing threepeater
constexpr int THREEPEATER_HOMING = 1;              // 1 = each threepeater pea homing-chases zombies (0 = vanilla 3 diagonal peas)
constexpr int THREEPEATER_PREFER_NO_ARMOR = 1;     // 1 = prefer zombies without helmet as targets
constexpr float THREEPEATER_HOMING_SPEED = 3.3f;   // homing pea speed in px/frame
constexpr int REPEATER_PRECISE = 1;               // stacked repeater damages the zombie body through helmets
constexpr int REPEATER_STACK_THREE_LANES = 1;     // planted on a threepeater: also fires into the rows above/below
constexpr int REPEATER_THREE_BURST = 3;           // threepeater base: 3 consecutive homing precise peas per attack
constexpr int REPEATER_THREE_INTERVAL = 100;      // threepeater base: faster than peashooter (frames)
constexpr int FLOWERPOT_REGEN_PERIOD = 30;
constexpr int FLOWERPOT_REGEN_AMOUNT = 5;
constexpr int SEASHROOM_HEAL_PER_SHOT = 25;
constexpr int STARFRUIT_SUN_PER_ATTACK = 25;
constexpr int STARFRUIT_DAMAGE = 25;              // 星星果单发伤害（原版 20）
constexpr int STARFRUIT_LAUNCH_RATE = 125;        // 星星果攻击间隔（原版 150 帧，小幅加快）
constexpr int CABBAGEPULT_REFRESH_TIME = 300;     // 卷心菜投手种植冷却（原版 750 毫秒）
constexpr int CABBAGEPULT_PLANT_HEALTH = 600;     // 卷心菜投手生命值（原版 300）
constexpr int STARFRUIT_PIERCE_HITS = 3;          // 星星果子弹最多命中几个僵尸（含第一发精确）
constexpr int GARLIC_CHILL_FRAMES = 600;
constexpr int CACTUS_ARMOR_DAMAGE = 40;
constexpr int CACTUS_LAUNCH_RATE = 100;            // 仙人掌攻击间隔（原版 150 帧）
constexpr int CACTUS_REFLECT_DAMAGE = 20;          // 每次被啃咬对啃食者造成的反伤（非每帧）
// 仙人掌尖刺是否穿透（穿防具穿僵尸继续飞；0 = 原版，命中即消失?
constexpr int CACTUS_PIERCE = 1;
constexpr int SPIKEWEED_ARMOR_DAMAGE = 40;
// [PVZ-MOD] batch 3
constexpr int POTATOMINE_INSTANT_ARM = 1;      // 1 = planted mine is armed immediately
constexpr int POTATOMINE_MANUAL_COST = 50;     // sun cost of right-click manual detonation (0 = off)
constexpr int POTATOMINE_BLAST_RADIUS = 115;   // 3x3 blast radius in pixels
constexpr int FUMESHROOM_ARMOR_DAMAGE = 40;    // fume-shroom damage to dropped armor per puff
constexpr int FUMESHROOM_FULL_ROW = 1;         // 1 = fume-shroom hits the whole row instead of 4 tiles
constexpr int WHACK_A_ZOMBIE_WAVE_INTERVAL = 1000; // 锤僵尸两波之间的倒计时（原版 2000 帧 = 20 秒）
constexpr int WHACK_A_ZOMBIE_ZOMBIE_MULTIPLIER = 3; // 锤僵尸每次冒出的僵尸数量倍率（独立于设置面板僵尸数量倍率）
constexpr int WHACK_A_ZOMBIE_MAX_PER_BURST = 30; // 单次冒出数量上限，避免最后一波 20*10 卡死
constexpr int MARIGOLD_STRIP_ARMOR = 1;        // 1 = planting marigold strips all dropped armor and pays coins
// [PVZ-MOD] 磁力菇：吸铁质防具沿用原版机制，消化完成后给金币
constexpr int MAGNET_DIGEST_COIN = 1;          // 1 = 消化给币开启
constexpr int MAGNET_COIN_SMALL = 1;           // 铁桶 / 橄榄球头盔 / 夹子 / 镐 / 弹簧高跷：金币数
constexpr int MAGNET_COIN_LARGE = 2;           // 铁门 / 梯子：金币数

// 启动时把生效的改版数值打印到 stderr，便于构建验证与玩家反馈?
void LogSummary();

// [PVZ-MOD] 金盏花改成产卡：支援卡 / 玉米炮弹卡 / 灰烬卡牌组合包
constexpr int MARIGOLD_CARD = 1;                    // 1 = 金盏花产卡
constexpr int MARIGOLD_CARD_SUPPORT_CHANCE = 40;    // 支援卡概率（%）
constexpr int MARIGOLD_CARD_COB_CHANCE = 40;        // 玉米炮弹卡概率（%），其余给灰烬组合包
constexpr int MARIGOLD_CARD_LIFETIME = 2400;        // 卡牌在地上停留的帧数
constexpr int SUPPORT_CARD_VOLLEY_COUNT = 12;       // 支援卡：一波投掷物数量
constexpr int ASH_BUNDLE_CARD_COUNT = 3;            // 灰烬组合包：开出几张卡
constexpr int ASH_BUNDLE_MAX_SAME = 2;             // 灰烬组合包：同种卡最多几张
// [PVZ-MOD] 紫卡合并体系：紫卡可独立种植；种在基底植物上则合并继承攻击方式与产出
constexpr int PURPLE_CARD_MERGE = 1;             // 1 = 紫卡种在基底上合并（继承子弹/产出）
constexpr int PURPLE_CARD_FREE_PLANT = 1;        // 1 = 紫卡不需要基底也能直接种
constexpr int GATLING_MERGE_COIN_PER_SHOT = 1;   // 机枪射手合并后每次开火掉几枚阳光币
// 玉米加农炮：卡槽占 2 格；右键切换单格迫击炮 / 双格加农炮
constexpr int COBCANNON_CARD_SLOTS = 2;           // 玉米炮在选卡界面/种子栏占几个槽位
constexpr int PURPLE_CARD_COB_FORM_SWITCH = 0;   // 双卡后不再靠右键切换形态    // 1 = 玉米炮可右键切换单格/双格形态
constexpr int COBCANNON_MORTAR_AUTO_FIRE = 1;     // 1 = 单格迫击炮就绪后自动索敌开火
constexpr int COBCANNON_MORTAR_ARM_TIME = 150;     // 单格迫击炮的初始预装填帧数（双格仍用原版 500）
constexpr int COBCANNON_MORTAR_RELOAD = 803;    // 加农炮 206+3000+90=3296 帧，迫击炮约 1/3 ≈ 1099 帧 → 206+803+90
// 双格加农炮：炮弹伤害 = 基底单发伤害 × 这个倍率；爆炸后向四周散射的基底弹药数量
constexpr int COBCANNON_CANNON_DAMAGE_MULTIPLIER = 3;
constexpr int COBCANNON_CANNON_PAYLOAD_COUNT = 24;        // 加农炮爆炸后 360° 散射的基底弹药数量
constexpr int COBCANNON_PLANT_HEALTH = 1000;       // 玉米炮本体血量（原版 300；2 槽重炮提高到 1000）

// 忧郁菇：单独种植时向 8 个方向喷小喷菇弹药，射程 1 格；合并大喷菇时同时保留原版 3×3 范围伤害
constexpr int GLOOMSHROOM_PUFF_DIRECTIONS = 8;
constexpr float GLOOMSHROOM_PUFF_RANGE = 80.0f;    // 一格（80px）后消失
constexpr float GLOOMSHROOM_PUFF_SPEED = 3.6f;     // 每帧速度，约 22 帧飞满一格

// 钢地刺：打铁制防具吸血（满血时提高上限）
constexpr int SPIKEROCK_ARMOR_DRAIN = 1;
constexpr int SPIKEROCK_DRAIN_HEAL = 20;
constexpr int SPIKEROCK_DRAIN_MAX_HEALTH = 2000;

// 游戏内调试面板：F1 开关；F2 加阳光、F3 刷僵尸、F4 切换僵尸类型、F5 清怪、F6 秒冷却、F7 植物无敌、F8 直接胜利
constexpr int DEBUG_PANEL = 1;

// [PVZ-MOD] 冒险关传送带卡牌刷新权重（3-5 / 3-10 / 5-5）
constexpr int CONVEYOR_3_5_CHERRY_WEIGHT = 50;     // 3-5 樱桃炸弹（原 35）
constexpr int CONVEYOR_3_10_JALAPENO_WEIGHT = 20;  // 3-10 火爆辣椒（原 10）
constexpr int CONVEYOR_5_5_CHERRY_WEIGHT = 25;     // 5-5 樱桃炸弹（原 10）
constexpr int CONVEYOR_5_5_PUMPKIN_WEIGHT = 10;    // 5-5 南瓜罩（原 15，降低）
// 3-5 / 3-10 / 5-5 传送带基础出卡间隔（帧，100fps；原版 400 = 4 秒）
constexpr int CONVEYOR_1_5_CARD_FRAMES = 250;      // 1-5 新卡间隔
constexpr int CONVEYOR_1_5_BELT_SPEED = 2;         // 1-5 传送带滑动（原 4）
constexpr int CONVEYOR_3_5_CARD_FRAMES = 350;      // 3.5 秒
constexpr int CONVEYOR_3_10_CARD_FRAMES = 300;     // 3.0 秒
constexpr int CONVEYOR_5_5_CARD_FRAMES = 350;      // 3.5 秒
constexpr int CONVEYOR_5_10_CARD_FRAMES = 75;      // 5-10 新卡出现间隔：原 300 帧
constexpr int CONVEYOR_5_10_BELT_SPEED = 1;        // 5-10 卡牌在传送带上的移动间隔：原 4 帧/像素
}

namespace ModConfig {
	constexpr int BLACK_FOOTBALL_FIRST_BITE_DAMAGE = 500;
	constexpr int BLACK_FOOTBALL_SLOW_FRAMES = 2000;
}
