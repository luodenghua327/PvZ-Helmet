/*
 * ModConfig.cpp -- 改版配置的启动日志
 *
 * 只在启动阶段向 stderr 打印当前生效的改版数值，
 * 便于确认"源码改动已经进入 exe"，不影响游戏逻辑与界面。
 */

#include "ModConfig.h"

#include <cstdio>

namespace ModConfig
{
void LogSummary()
{
	std::fprintf(stderr, "[PVZ-MOD] mod config loaded (code-only mod build)\n");
	std::fprintf(stderr, "[PVZ-MOD] adventure first level start sun = %d (vanilla 150)\n", ADVENTURE_FIRST_LEVEL_SUN);
	std::fprintf(stderr, "[PVZ-MOD] adventure normal level start sun = %d (vanilla 50)\n", ADVENTURE_START_SUN);
	std::fprintf(stderr, "[PVZ-MOD] peashooter sun per attack = %d (vanilla 0)\n", PEASHOOTER_SUN_PER_ATTACK);
	std::fprintf(stderr, "[PVZ-MOD] sunflower sun shot: cost %d sun, damage %d (vanilla: no such skill)\n",
		SUNFLOWER_SUNSHOT_COST, SUNFLOWER_SUNSHOT_DAMAGE);
	std::fprintf(stderr, "[PVZ-MOD] sunflower sun when eaten = %d per stage (vanilla 0; I,Zombie always drops)\n",
		SUNFLOWER_SUN_WHEN_EATEN);
	std::fprintf(stderr, "[PVZ-MOD] cone helm: hp %d (vanilla 370), drops after %d hits, dropped hp %d, pickup %s\n",
		CONE_HELM_MAX_HEALTH, CONE_HELM_DROP_HITS, CONE_DROPPED_MAX_HEALTH,
		CONE_DROPPED_PICKUPABLE ? "on" : "off");
	std::fprintf(stderr, "[PVZ-MOD] cone dropped attracts plants: %s\n", CONE_ATTRACTS_PLANTS ? "on" : "off");
	std::fprintf(stderr, "[PVZ-MOD] bucket helm: hp %d (vanilla 1100), drops after %d hits, dropped hp %d, knockback %.1f px\n",
		BUCKET_HELM_MAX_HEALTH, BUCKET_HELM_DROP_HITS, BUCKET_DROPPED_MAX_HEALTH, BUCKET_DROPPED_KNOCKBACK);
	std::fprintf(stderr, "[PVZ-MOD] auto collect sun = %s (delay %d frames)\n",
		AUTO_COLLECT_SUN ? "on" : "off", AUTO_COLLECT_SUN_DELAY);
	std::fprintf(stderr, "[PVZ-MOD] sun per attack: snow pea %d, repeater %d\n",
		SNOWPEA_SUN_PER_ATTACK, REPEATER_SUN_PER_ATTACK);
	std::fprintf(stderr, "[PVZ-MOD] sun drops: wallnut eaten %d/stage, cherry bomb %d, potato mine %d, chomper %d/kill\n",
		ModConfig::WALLNUT_SUN_WHEN_EATEN, ModConfig::CHERRYBOMB_SUN_ON_EXPLODE,
		ModConfig::POTATOMINE_SUN_ON_EXPLODE, ModConfig::CHOMPER_SUN_PER_KILL);
	std::fprintf(stderr, "[PVZ-MOD] batch2: tallnut %d hp, torchwood %d hp, reflect threshold/area (wallnut %d/%d, tallnut %d/%d, torchwood %d/%d), flowerpot %d hp/%d frames, seashroom heal %d, starfruit sun %d, garlic chill %d, cactus armor %d, spikeweed armor %d\n",
		ModConfig::TALLNUT_PLANT_HEALTH, ModConfig::TORCHWOOD_PLANT_HEALTH,
		ModConfig::WALLNUT_REFLECT_THRESHOLD, ModConfig::WALLNUT_REFLECT_AREA_DAMAGE,
		ModConfig::TALLNUT_REFLECT_THRESHOLD, ModConfig::TALLNUT_REFLECT_AREA_DAMAGE,
		ModConfig::TORCHWOOD_REFLECT_THRESHOLD, ModConfig::TORCHWOOD_REFLECT_AREA_DAMAGE,
		ModConfig::FLOWERPOT_REGEN_AMOUNT, ModConfig::FLOWERPOT_REGEN_PERIOD,
		ModConfig::SEASHROOM_HEAL_PER_SHOT, ModConfig::STARFRUIT_SUN_PER_ATTACK,
		ModConfig::GARLIC_CHILL_FRAMES, ModConfig::CACTUS_ARMOR_DAMAGE, ModConfig::SPIKEWEED_ARMOR_DAMAGE);
	std::fprintf(stderr, "[PVZ-MOD] batch3: potato mine instant arm %d, manual cost %d sun, blast radius %d, "
		"fume armor dmg %d, marigold strip %d, magnet digest coin %d (small %d, large %d)\n",
		ModConfig::POTATOMINE_INSTANT_ARM, ModConfig::POTATOMINE_MANUAL_COST, ModConfig::POTATOMINE_BLAST_RADIUS,
		ModConfig::FUMESHROOM_ARMOR_DAMAGE, ModConfig::MARIGOLD_STRIP_ARMOR, ModConfig::MAGNET_DIGEST_COIN,
		ModConfig::MAGNET_COIN_SMALL, ModConfig::MAGNET_COIN_LARGE);
	std::fprintf(stderr, "[PVZ-MOD] cactus pierce = %s\n", ModConfig::CACTUS_PIERCE > 0 ? "on" : "off");
	std::fprintf(stderr, "[PVZ-MOD] threepeater homing = %s (prefer no armor = %s, speed %.1f px/frame)\n",
		ModConfig::THREEPEATER_HOMING > 0 ? "on" : "off",
		ModConfig::THREEPEATER_PREFER_NO_ARMOR > 0 ? "on" : "off",
		ModConfig::THREEPEATER_HOMING_SPEED);
	std::fprintf(stderr, "[PVZ-MOD] tangle kelp: periodic %s (interval %d frames, range %.0f px), "
		"tangle armor %s (%d frames), blocked by tangled armor %s\n",
		ModConfig::TANGLEKELP_PERIODIC > 0 ? "on" : "off", ModConfig::TANGLEKELP_INTERVAL,
		ModConfig::TANGLEKELP_RANGE,
		ModConfig::TANGLEKELP_TANGLE_ARMOR > 0 ? "on" : "off", ModConfig::TANGLEKELP_ARMOR_TANGLE_TIME,
		ModConfig::TANGLEKELP_BLOCK_ARMOR > 0 ? "on" : "off");
	std::fprintf(stderr, "[PVZ-MOD] squash idle card = %s (%d idle frames, drops a free usable seed packet)\n",
		ModConfig::SQUASH_IDLE_CARD > 0 ? "on" : "off", ModConfig::SQUASH_IDLE_FRAMES);
	std::fprintf(stderr, "[PVZ-MOD] squash idle card lifetime = %d frames\n", ModConfig::SQUASH_IDLE_CARD_LIFETIME);
	std::fprintf(stderr, "[PVZ-MOD] grave buster heal tile = %s (lifetime %d frames, +%d hp every %d frames)\n",
		ModConfig::GRAVEBUSTER_HEAL_TILE > 0 ? "on" : "off", ModConfig::HEAL_TILE_LIFETIME,
		ModConfig::HEAL_TILE_AMOUNT, ModConfig::HEAL_TILE_INTERVAL);
	std::fprintf(stderr, "[PVZ-MOD] charmed zombie damage mult = %d (vanilla 1)\n",
		ModConfig::CHARMED_ZOMBIE_DAMAGE_MULT);
	std::fprintf(stderr, "[PVZ-MOD] hidden ambush spots = %s (%d-%d cells in the rightmost %d columns, delay %d-%d frames)\n",
		ModConfig::HIDDEN_AMBUSH > 0 ? "on" : "off", ModConfig::AMBUSH_MIN_COUNT, ModConfig::AMBUSH_MAX_COUNT,
		ModConfig::AMBUSH_COLUMNS, ModConfig::AMBUSH_DELAY_MIN_FRAMES, ModConfig::AMBUSH_DELAY_MAX_FRAMES);
	std::fprintf(stderr, "[PVZ-MOD] chomper armor rule: instant bite on unarmored, digest armored (rate %d/frame), die at %d armor hp, leave pile hp %d\n",
		ModConfig::CHOMPER_ARMOR_DIGEST_RATE, ModConfig::CHOMPER_ARMOR_HP_LIMIT, ModConfig::CHOMPER_PILE_HP);
	std::fprintf(stderr, "[PVZ-MOD] coffee bean speeds up mushroom growth = %s (+%d frames)\n",
		ModConfig::COFFEEBEAN_SPEEDUP_GROW > 0 ? "on" : "off", ModConfig::COFFEEBEAN_GROW_JUMP);
	if (ModConfig::MARIGOLD_CARD > 0)
	{
		std::fprintf(stderr, "[PVZ-MOD] marigold card drops = on (support %d%%, cob %d%%, rest = ash bundle; lifetime %d frames)\n",
			ModConfig::MARIGOLD_CARD_SUPPORT_CHANCE, ModConfig::MARIGOLD_CARD_COB_CHANCE, ModConfig::MARIGOLD_CARD_LIFETIME);
	}
}
}
