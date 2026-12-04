/*
 * Copyright (C) 2026 Zhou Qiankang <wszqkzqk@qq.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * This file is part of PvZ-Portable.
 *
 * PvZ-Portable is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * PvZ-Portable is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with PvZ-Portable. If not, see <https://www.gnu.org/licenses/>.
 */

#include "Coin.h"
#include <cmath>
#include <cstdio>

#include "ModConfig.h"
#include "Plant.h"
#include "Board.h"
#include "Zombie.h"
#include "Cutscene.h"
#include "GridItem.h"
#include "ZenGarden.h"
#include "Challenge.h"
#include "Projectile.h"
#include "SeedPacket.h"
#include "../LawnApp.h"
#include "CursorObject.h"
#include "../GameConstants.h"
#include "System/PlayerInfo.h"
#include "System/ReanimationLawn.h"
#include "../PvzpLib/PvzpFoley.h"
#include "../PvzpLib/PvzpDebug.h"
#include "../PvzpLib/Attachment.h"
#include "../PvzpLib/Reanimator.h"
#include "../PvzpLib/ReanimAtlas.h"
#include "../PvzpLib/PvzpParticle.h"
#include "../PvzpLib/EffectSystem.h"
#include "../PvzpLib/PvzpStringFile.h"
#include "Widget/AchievementsScreen.h"
#include <algorithm>
#include <format>

constinit const PlantDefinition gPlantDefs[SeedType::NUM_SEED_TYPES] = {
	{ .mSeedType = SeedType::SEED_PEASHOOTER,        .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_PEASHOOTER,    .mPacketIndex = 0,  .mSeedCost = 100, .mRefreshTime = ModConfig::PEASHOOTER_REFRESH_TIME, .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 150,  .mPlantName = "PEASHOOTER" },
	{ .mSeedType = SeedType::SEED_SUNFLOWER,         .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_SUNFLOWER,     .mPacketIndex = 1,  .mSeedCost = 50,  .mRefreshTime = ModConfig::SUNFLOWER_REFRESH_TIME, .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 2500, .mPlantName = "SUNFLOWER" },
	{ .mSeedType = SeedType::SEED_CHERRYBOMB,        .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_CHERRYBOMB,    .mPacketIndex = 3,  .mSeedCost = 150, .mRefreshTime = ModConfig::CHERRYBOMB_REFRESH_TIME, .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "CHERRY_BOMB" },
	{ .mSeedType = SeedType::SEED_WALLNUT,           .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_WALLNUT,       .mPacketIndex = 2,  .mSeedCost = 50,  .mRefreshTime = ModConfig::WALLNUT_REFRESH_TIME, .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "WALL_NUT" },
	{ .mSeedType = SeedType::SEED_POTATOMINE,        .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_POTATOMINE,    .mPacketIndex = 37, .mSeedCost = 25,  .mRefreshTime = 3000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "POTATO_MINE" },
	{ .mSeedType = SeedType::SEED_SNOWPEA,           .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_SNOWPEA,       .mPacketIndex = 4,  .mSeedCost = 175, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = ModConfig::SNOWPEA_LAUNCH_RATE, .mPlantName = "SNOW_PEA" },
	{ .mSeedType = SeedType::SEED_CHOMPER,           .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_CHOMPER,       .mPacketIndex = 31, .mSeedCost = 150, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "CHOMPER" },
	{ .mSeedType = SeedType::SEED_REPEATER,          .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_REPEATER,      .mPacketIndex = 5,  .mSeedCost = 200, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 150,  .mPlantName = "REPEATER" },
	{ .mSeedType = SeedType::SEED_PUFFSHROOM,        .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_PUFFSHROOM,    .mPacketIndex = 6,  .mSeedCost = 0,   .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 150,  .mPlantName = "PUFF_SHROOM" },
	{ .mSeedType = SeedType::SEED_SUNSHROOM,         .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_SUNSHROOM,     .mPacketIndex = 7,  .mSeedCost = 25,  .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 2500, .mPlantName = "SUN_SHROOM" },
	{ .mSeedType = SeedType::SEED_FUMESHROOM,        .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_FUMESHROOM,    .mPacketIndex = 9,  .mSeedCost = 75,  .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 150,  .mPlantName = "FUME_SHROOM" },
	{ .mSeedType = SeedType::SEED_GRAVEBUSTER,       .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_GRAVE_BUSTER,  .mPacketIndex = 40, .mSeedCost = 75,  .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "GRAVE_BUSTER" },
	{ .mSeedType = SeedType::SEED_HYPNOSHROOM,       .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_HYPNOSHROOM,   .mPacketIndex = 10, .mSeedCost = 75,  .mRefreshTime = 3000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "HYPNO_SHROOM" },
	{ .mSeedType = SeedType::SEED_SCAREDYSHROOM,     .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_SCRAREYSHROOM, .mPacketIndex = 33, .mSeedCost = 25,  .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 150,  .mPlantName = "SCAREDY_SHROOM" },
	{ .mSeedType = SeedType::SEED_ICESHROOM,         .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_ICESHROOM,     .mPacketIndex = 36, .mSeedCost = 75,  .mRefreshTime = 5000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "ICE_SHROOM" },
	{ .mSeedType = SeedType::SEED_DOOMSHROOM,        .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_DOOMSHROOM,    .mPacketIndex = 20, .mSeedCost = 125, .mRefreshTime = 5000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "DOOM_SHROOM" },
	{ .mSeedType = SeedType::SEED_LILYPAD,           .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_LILYPAD,       .mPacketIndex = 19, .mSeedCost = 25,  .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "LILY_PAD" },
	{ .mSeedType = SeedType::SEED_SQUASH,            .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_SQUASH,        .mPacketIndex = 21, .mSeedCost = 50,  .mRefreshTime = ModConfig::SQUASH_REFRESH_TIME,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "SQUASH" },
	{ .mSeedType = SeedType::SEED_THREEPEATER,       .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_THREEPEATER,   .mPacketIndex = 12, .mSeedCost = 325, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 100,  .mPlantName = "THREEPEATER" },
	{ .mSeedType = SeedType::SEED_TANGLEKELP,        .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_TANGLEKELP,    .mPacketIndex = 17, .mSeedCost = 25,  .mRefreshTime = 3000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "TANGLE_KELP" },
	{ .mSeedType = SeedType::SEED_JALAPENO,          .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_JALAPENO,      .mPacketIndex = 11, .mSeedCost = 125, .mRefreshTime = 5000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "JALAPENO" },
	{ .mSeedType = SeedType::SEED_SPIKEWEED,         .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_SPIKEWEED,     .mPacketIndex = 22, .mSeedCost = 100, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "SPIKEWEED" },
	{ .mSeedType = SeedType::SEED_TORCHWOOD,         .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_TORCHWOOD,     .mPacketIndex = 29, .mSeedCost = 175, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "TORCHWOOD" },
	{ .mSeedType = SeedType::SEED_TALLNUT,           .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_TALLNUT,       .mPacketIndex = 28, .mSeedCost = 125, .mRefreshTime = 3000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "TALL_NUT" },
	{ .mSeedType = SeedType::SEED_SEASHROOM,         .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_SEASHROOM,     .mPacketIndex = 39, .mSeedCost = 0,   .mRefreshTime = 3000,   .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 150,  .mPlantName = "SEA_SHROOM" },
	{ .mSeedType = SeedType::SEED_PLANTERN,          .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_PLANTERN,      .mPacketIndex = 38, .mSeedCost = 25,  .mRefreshTime = 3000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 2500, .mPlantName = "PLANTERN" },
	{ .mSeedType = SeedType::SEED_CACTUS,            .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_CACTUS,        .mPacketIndex = 15, .mSeedCost = 125, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = ModConfig::CACTUS_LAUNCH_RATE, .mPlantName = "CACTUS" },
	{ .mSeedType = SeedType::SEED_BLOVER,            .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_BLOVER,        .mPacketIndex = 18, .mSeedCost = 100, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "BLOVER" },
	{ .mSeedType = SeedType::SEED_SPLITPEA,          .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_SPLITPEA,      .mPacketIndex = 32, .mSeedCost = 125, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 150,  .mPlantName = "SPLIT_PEA" },
	{ .mSeedType = SeedType::SEED_STARFRUIT,         .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_STARFRUIT,     .mPacketIndex = 30, .mSeedCost = 125, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = ModConfig::STARFRUIT_LAUNCH_RATE, .mPlantName = "STARFRUIT" },
	{ .mSeedType = SeedType::SEED_PUMPKINSHELL,      .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_PUMPKIN,       .mPacketIndex = 25, .mSeedCost = 125, .mRefreshTime = 3000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "PUMPKIN" },
	{ .mSeedType = SeedType::SEED_MAGNETSHROOM,      .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_MAGNETSHROOM,  .mPacketIndex = 35, .mSeedCost = 100, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "MAGNET_SHROOM" },
	{ .mSeedType = SeedType::SEED_CABBAGEPULT,       .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_CABBAGEPULT,   .mPacketIndex = 13, .mSeedCost = 100, .mRefreshTime = ModConfig::CABBAGEPULT_REFRESH_TIME, .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 300,  .mPlantName = "CABBAGE_PULT" },
	{ .mSeedType = SeedType::SEED_FLOWERPOT,         .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_FLOWER_POT,    .mPacketIndex = 33, .mSeedCost = 25,  .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "FLOWER_POT" },
	{ .mSeedType = SeedType::SEED_KERNELPULT,        .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_KERNELPULT,    .mPacketIndex = 13, .mSeedCost = 100, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 300,  .mPlantName = "KERNEL_PULT" },
	{ .mSeedType = SeedType::SEED_INSTANT_COFFEE,    .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_COFFEEBEAN,    .mPacketIndex = 33, .mSeedCost = 75,  .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "COFFEE_BEAN" },
	{ .mSeedType = SeedType::SEED_GARLIC,            .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_GARLIC,        .mPacketIndex = 8,  .mSeedCost = 50,  .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "GARLIC" },
	{ .mSeedType = SeedType::SEED_UMBRELLA,          .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_UMBRELLALEAF,  .mPacketIndex = 23, .mSeedCost = 100, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "UMBRELLA_LEAF" },
	{ .mSeedType = SeedType::SEED_MARIGOLD,          .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_MARIGOLD,      .mPacketIndex = 24, .mSeedCost = 50,  .mRefreshTime = 3000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 2500, .mPlantName = "MARIGOLD" },
	{ .mSeedType = SeedType::SEED_MELONPULT,         .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_MELONPULT,     .mPacketIndex = 14, .mSeedCost = 300, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 300,  .mPlantName = "MELON_PULT" },
	{ .mSeedType = SeedType::SEED_GATLINGPEA,        .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_GATLINGPEA,    .mPacketIndex = 5,  .mSeedCost = 250, .mRefreshTime = 5000,   .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 150,  .mPlantName = "GATLING_PEA" },
	{ .mSeedType = SeedType::SEED_TWINSUNFLOWER,     .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_TWIN_SUNFLOWER,.mPacketIndex = 1,  .mSeedCost = 150, .mRefreshTime = 5000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 2500, .mPlantName = "TWIN_SUNFLOWER" },
	{ .mSeedType = SeedType::SEED_GLOOMSHROOM,       .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_GLOOMSHROOM,   .mPacketIndex = 27, .mSeedCost = 150, .mRefreshTime = 5000,   .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 200,  .mPlantName = "GLOOM_SHROOM" },
	{ .mSeedType = SeedType::SEED_CATTAIL,           .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_CATTAIL,       .mPacketIndex = 27, .mSeedCost = 225, .mRefreshTime = 5000,   .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 150,  .mPlantName = "CATTAIL" },
	{ .mSeedType = SeedType::SEED_WINTERMELON,       .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_WINTER_MELON,  .mPacketIndex = 27, .mSeedCost = 200, .mRefreshTime = 5000,   .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 300,  .mPlantName = "WINTER_MELON" },
	{ .mSeedType = SeedType::SEED_GOLD_MAGNET,       .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_GOLD_MAGNET,   .mPacketIndex = 27, .mSeedCost = 50,  .mRefreshTime = 5000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "GOLD_MAGNET" },
	{ .mSeedType = SeedType::SEED_SPIKEROCK,         .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_SPIKEROCK,     .mPacketIndex = 27, .mSeedCost = 125, .mRefreshTime = 5000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "SPIKEROCK" },
	{ .mSeedType = SeedType::SEED_COBCANNON,         .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_COBCANNON,     .mPacketIndex = 16, .mSeedCost = 500, .mRefreshTime = 5000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 600,  .mPlantName = "COB_CANNON" },
	{ .mSeedType = SeedType::SEED_IMITATER,          .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_IMITATER,      .mPacketIndex = 33, .mSeedCost = 0,   .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "IMITATER" },
	{ .mSeedType = SeedType::SEED_EXPLODE_O_NUT,     .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_WALLNUT,       .mPacketIndex = 2,  .mSeedCost = 0,   .mRefreshTime = 3000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "EXPLODE_O_NUT" },
	{ .mSeedType = SeedType::SEED_GIANT_WALLNUT,     .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_WALLNUT,       .mPacketIndex = 2,  .mSeedCost = 0,   .mRefreshTime = 3000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "GIANT_WALLNUT" },
	{ .mSeedType = SeedType::SEED_SPROUT,            .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_ZENGARDEN_SPROUT, .mPacketIndex = 33, .mSeedCost = 0,   .mRefreshTime = 3000,   .mSubClass = PlantSubClass::SUBCLASS_NORMAL,  .mLaunchRate = 0,    .mPlantName = "SPROUT" },
	{ .mSeedType = SeedType::SEED_LEFTPEATER,        .mPlantImage = nullptr, .mReanimationType = ReanimationType::REANIM_REPEATER,      .mPacketIndex = 5,  .mSeedCost = 200, .mRefreshTime = 750,    .mSubClass = PlantSubClass::SUBCLASS_SHOOTER, .mLaunchRate = 150,  .mPlantName = "REPEATER" }
};

Plant::Plant()
{
}

void Plant::PlantInitialize(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType)
{
	mPlantCol = theGridX;
	mRow = theGridY;
	if (mBoard)
	{
		mX = mBoard->GridToPixelX(theGridX, theGridY);
		mY = mBoard->GridToPixelY(theGridX, theGridY);
	}
	mAnimCounter = 0;
	mAnimPing = true;
	mFrame = 0;
	mShootingCounter = 0;
	mShakeOffsetX = 0.0f;
	mShakeOffsetY = 0.0f;
	mFrameLength = RandRangeInt(12, 18);
	mTargetX = -1;
	mTargetY = -1;
	mStartRow = mRow;
	mNumFrames = 5;
	mState = PlantState::STATE_NOTREADY;
	mDead = false;
	mSquished = false;
	mSeedType = theSeedType;
	mImitaterType = theImitaterType;
	mPlantHealth = 300;
	mDoSpecialCountdown = 0;
	mDisappearCountdown = 200;
	mStateCountdown = 0;
	mParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
	mBodyReanimID = ReanimationID::REANIMATIONID_NULL;
	mHeadReanimID = ReanimationID::REANIMATIONID_NULL;
	mHeadReanimID2 = ReanimationID::REANIMATIONID_NULL;
	mHeadReanimID3 = ReanimationID::REANIMATIONID_NULL;
	mBlinkReanimID = ReanimationID::REANIMATIONID_NULL;
	mLightReanimID = ReanimationID::REANIMATIONID_NULL;
	mSleepingReanimID = ReanimationID::REANIMATIONID_NULL;
	mBlinkCountdown = 0;
	mRecentlyEatenCountdown = 0;
	mEatenFlashCountdown = 0;
	mBeghouledFlashCountdown = 0;
	mWidth = 80;
	mHeight = 80;
	memset(mMagnetItems, 0, sizeof(mMagnetItems));
	const PlantDefinition& aPlantDef = GetPlantDefinition(theSeedType);
	mIsAsleep = false;
	mWakeUpCounter = 0;
	mOnBungeeState = PlantOnBungeeState::NOT_ON_BUNGEE;
	mPottedPlantIndex = -1;
	mLaunchRate = aPlantDef.mLaunchRate;
	mSubclass = aPlantDef.mSubClass;
	mRenderOrder = CalcRenderOrder();

	Reanimation* aBodyReanim = nullptr;
	if (aPlantDef.mReanimationType != ReanimationType::REANIM_NONE)
	{
		float aOffsetY = PlantDrawHeightOffset(mBoard, this, mSeedType, mPlantCol, mRow);
		aBodyReanim = mApp->AddReanimation(0.0f, aOffsetY, mRenderOrder + 1, aPlantDef.mReanimationType);
		aBodyReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
		aBodyReanim->mAnimRate = RandRangeFloat(10.0f, 15.0f);

		if (aBodyReanim->TrackExists("anim_idle"))
			aBodyReanim->SetFramesForLayer("anim_idle");

		if (mApp->IsWallnutBowlingLevel() && aBodyReanim->TrackExists("_ground"))
		{
			aBodyReanim->SetFramesForLayer("_ground");
			if (mSeedType == SeedType::SEED_WALLNUT || mSeedType == SeedType::SEED_EXPLODE_O_NUT)
				aBodyReanim->mAnimRate = RandRangeFloat(12.0f, 18.0f);
			else if (mSeedType == SeedType::SEED_GIANT_WALLNUT)
				aBodyReanim->mAnimRate = RandRangeFloat(6.0f, 10.0f);
		}

		aBodyReanim->mIsAttachment = true;
		mBodyReanimID = mApp->ReanimationGetID(aBodyReanim);
		mBlinkCountdown = 400 + Sexy::Rand(400);
	}

	bool aModForceAwake = mBoard != nullptr && mBoard->mApp->IsAdventureMode() && mBoard->mLevel == 50;
	if (IsNocturnal(mSeedType) && mBoard && !mBoard->StageIsNight() && !aModForceAwake)
		SetSleeping(true);

	if (mLaunchRate > 0)
	{
		if (MakesSun())
			mLaunchCounter = RandRangeInt(300, mLaunchRate / 2);
		else
			mLaunchCounter = RandRangeInt(0, mLaunchRate);
	}
	else
		mLaunchCounter = 0;

	switch (theSeedType)
	{
	case SeedType::SEED_BLOVER:
	{
		mDoSpecialCountdown = 50;

		if (IsInPlay())
		{
			aBodyReanim->SetFramesForLayer("anim_blow");
			aBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
			aBodyReanim->mAnimRate = 20.0f;
		}
		else
		{
			aBodyReanim->SetFramesForLayer("anim_idle");
			aBodyReanim->mAnimRate = 10.0f;
		}

		break;
	}
	case SeedType::SEED_PEASHOOTER:
	case SeedType::SEED_SNOWPEA:
	case SeedType::SEED_REPEATER:
	case SeedType::SEED_LEFTPEATER:
	case SeedType::SEED_GATLINGPEA:
		if (aBodyReanim)
		{
			aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
			Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder + 2, aPlantDef.mReanimationType);
			aHeadReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
			aHeadReanim->mAnimRate = aBodyReanim->mAnimRate;
			aHeadReanim->SetFramesForLayer("anim_head_idle");
			mHeadReanimID = mApp->ReanimationGetID(aHeadReanim);

			if (aBodyReanim->TrackExists("anim_stem"))
				aHeadReanim->AttachToAnotherReanimation(aBodyReanim, "anim_stem");
			else if (aBodyReanim->TrackExists("anim_idle"))
				aHeadReanim->AttachToAnotherReanimation(aBodyReanim, "anim_idle");
		}
		break;
	case SeedType::SEED_SPLITPEA:
	{
		PVZP_ASSERT(aBodyReanim);

		aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
		Reanimation* aHeadReanim1 = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder + 2, aPlantDef.mReanimationType);
		aHeadReanim1->mLoopType = ReanimLoopType::REANIM_LOOP;
		aHeadReanim1->mAnimRate = aBodyReanim->mAnimRate;
		aHeadReanim1->SetFramesForLayer("anim_head_idle");
		aHeadReanim1->AttachToAnotherReanimation(aBodyReanim, "anim_idle");
		mHeadReanimID = mApp->ReanimationGetID(aHeadReanim1);

		Reanimation* aHeadReanim2 = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder + 2, aPlantDef.mReanimationType);
		aHeadReanim2->mLoopType = ReanimLoopType::REANIM_LOOP;
		aHeadReanim2->mAnimRate = aBodyReanim->mAnimRate;
		aHeadReanim2->SetFramesForLayer("anim_splitpea_idle");
		aHeadReanim2->AttachToAnotherReanimation(aBodyReanim, "anim_idle");
		mHeadReanimID2 = mApp->ReanimationGetID(aHeadReanim2);

		break;
	}
	case SeedType::SEED_THREEPEATER:
	{
		PVZP_ASSERT(aBodyReanim);

		aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
		Reanimation* aHeadReanim1 = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder + 2, aPlantDef.mReanimationType);
		aHeadReanim1->mLoopType = ReanimLoopType::REANIM_LOOP;
		aHeadReanim1->mAnimRate = aBodyReanim->mAnimRate;
		aHeadReanim1->SetFramesForLayer("anim_head_idle1");
		aHeadReanim1->AttachToAnotherReanimation(aBodyReanim, "anim_head1");
		mHeadReanimID = mApp->ReanimationGetID(aHeadReanim1);

		Reanimation* aHeadReanim2 = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder + 2, aPlantDef.mReanimationType);
		aHeadReanim2->mLoopType = ReanimLoopType::REANIM_LOOP;
		aHeadReanim2->mAnimRate = aBodyReanim->mAnimRate;
		aHeadReanim2->SetFramesForLayer("anim_head_idle2");
		aHeadReanim2->AttachToAnotherReanimation(aBodyReanim, "anim_head2");
		mHeadReanimID2 = mApp->ReanimationGetID(aHeadReanim2);

		Reanimation* aHeadReanim3 = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder + 2, aPlantDef.mReanimationType);
		aHeadReanim3->mLoopType = ReanimLoopType::REANIM_LOOP;
		aHeadReanim3->mAnimRate = aBodyReanim->mAnimRate;
		aHeadReanim3->SetFramesForLayer("anim_head_idle3");
		aHeadReanim3->AttachToAnotherReanimation(aBodyReanim, "anim_head3");
		mHeadReanimID3 = mApp->ReanimationGetID(aHeadReanim3);

		break;
	}
	case SeedType::SEED_WALLNUT:
		mPlantHealth = 4000;
		mBlinkCountdown = 1000 + Sexy::Rand(1000);
		break;
	case SeedType::SEED_EXPLODE_O_NUT:
		mPlantHealth = 4000;
		mBlinkCountdown = 1000 + Sexy::Rand(1000);
		aBodyReanim->mColorOverride = Color(255, 64, 64);
		break;
	case SeedType::SEED_GIANT_WALLNUT:
		mPlantHealth = 4000;
		mBlinkCountdown = 1000 + Sexy::Rand(1000);
		break;
	case SeedType::SEED_TALLNUT:
		mPlantHealth = ModConfig::TALLNUT_PLANT_HEALTH;		// 改版：原版 8000
		mHeight = 80;
		mBlinkCountdown = 1000 + Sexy::Rand(1000);
		break;
	case SeedType::SEED_CABBAGEPULT:
		mPlantHealth = ModConfig::CABBAGEPULT_PLANT_HEALTH;
		break;
	case SeedType::SEED_GARLIC:
		PVZP_ASSERT(aBodyReanim);
		mPlantHealth = 400;
		aBodyReanim->SetTruncateDisappearingFrames();
		break;
	case SeedType::SEED_GOLD_MAGNET:
		PVZP_ASSERT(aBodyReanim);
		aBodyReanim->SetTruncateDisappearingFrames();
		break;
	case SeedType::SEED_IMITATER:
		PVZP_ASSERT(aBodyReanim);
		aBodyReanim->mAnimRate = RandRangeFloat(25.0f, 30.0f);
		mStateCountdown = 200;
		break;
	case SeedType::SEED_CHERRYBOMB:
	case SeedType::SEED_JALAPENO:
	{
		PVZP_ASSERT(aBodyReanim);

		if (IsInPlay())
		{
			mDoSpecialCountdown = 100;

			aBodyReanim->SetFramesForLayer("anim_explode");
			aBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;

			mApp->PlayFoley(FoleyType::FOLEY_REVERSE_EXPLOSION);
		}

		break;
	}
	case SeedType::SEED_POTATOMINE:
	{
		PVZP_ASSERT(aBodyReanim);

		aBodyReanim->mAnimRate = 12.0f;

		if (IsInPlay())
		{
			aBodyReanim->AssignRenderGroupToTrack("anim_glow", RENDER_GROUP_HIDDEN);
			mStateCountdown = 1500;
		}
		else
		{
			aBodyReanim->SetFramesForLayer("anim_armed");
			mState = PlantState::STATE_POTATO_ARMED;
		}

		break;
	}
	case SeedType::SEED_GRAVEBUSTER:
	{
		PVZP_ASSERT(aBodyReanim);

		if (IsInPlay())
		{
			aBodyReanim->SetFramesForLayer("anim_land");
			aBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;

			mState = PlantState::STATE_GRAVEBUSTER_LANDING;
			mApp->PlayFoley(FoleyType::FOLEY_GRAVEBUSTERCHOMP);
		}

		break;
	}
	case SeedType::SEED_SUNSHROOM:
	{
		PVZP_ASSERT(aBodyReanim);

		aBodyReanim->mFrameBasePose = 6;

		if (IsInPlay())
		{
			mX += Sexy::Rand(10) - 5;
			mY += Sexy::Rand(10) - 5;
		}
		else if (mIsAsleep)
			aBodyReanim->SetFramesForLayer("anim_bigsleep");
		else
			aBodyReanim->SetFramesForLayer("anim_bigidle");

		mState = PlantState::STATE_SUNSHROOM_SMALL;
		mStateCountdown = 12000;

		break;
	}
	case SeedType::SEED_PUFFSHROOM:
	case SeedType::SEED_SEASHROOM:
		if (IsInPlay())
		{
			mX += Sexy::Rand(10) - 5;
			mY += Sexy::Rand(6) - 3;
		}
		break;
	case SeedType::SEED_PUMPKINSHELL:
	{
		mPlantHealth = 4000;
		mWidth = 120;

		PVZP_ASSERT(aBodyReanim);
		aBodyReanim->AssignRenderGroupToTrack("Pumpkin_back", 1);
		break;
	}
	case SeedType::SEED_CHOMPER:
		mState = PlantState::STATE_READY;
		break;
	case SeedType::SEED_PLANTERN:
	{
		mStateCountdown = 50;

		if (!IsOnBoard() || mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
		{
			AddAttachedParticle(mX + 40, mY + 40, static_cast<int>(RenderLayer::RENDER_LAYER_FOG) + 1, ParticleEffect::PARTICLE_LANTERN_SHINE);
		}
		if (IsInPlay())
		{
			mApp->PlaySample(Sexy::SOUND_PLANTERN);
		}

		break;
	}
	case SeedType::SEED_TORCHWOOD:
		mPlantHealth = ModConfig::TORCHWOOD_PLANT_HEALTH;	// 改版：原版 300
		mPlantMaxHealth = mPlantHealth;
		break;
	case SeedType::SEED_MARIGOLD:
		PVZP_ASSERT(aBodyReanim);
		aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
		break;
	case SeedType::SEED_CACTUS:
		mState = PlantState::STATE_CACTUS_LOW;
		break;
	case SeedType::SEED_INSTANT_COFFEE:
		mDoSpecialCountdown = 100;
		break;
	case SeedType::SEED_SCAREDYSHROOM:
		mState = PlantState::STATE_READY;
		break;
	case SeedType::SEED_COBCANNON:
		if (IsInPlay())
		{
			mState = PlantState::STATE_COBCANNON_ARMING;

			// [PVZ-MOD] 右边界没有第二格时只能落成单格迫击炮，其余默认双格加农炮
			mModCobMortar = (mPlantCol + 1 >= MAX_GRID_SIZE_X);
			// 单格迫击炮只有一格、通常更靠前，给更短的初始预装填，避免还没开炮就被吃掉
			mStateCountdown = mModCobMortar ? ModConfig::COBCANNON_MORTAR_ARM_TIME : 500;
			// 2 槽重炮比普通植物耐啃，保证被贴身时至少能把第一发打出去
			mPlantHealth = ModConfig::COBCANNON_PLANT_HEALTH;
			mPlantMaxHealth = mPlantHealth;
			if (mModCobMortar)
				std::fprintf(stderr, "[PVZ-MOD] cob cannon at (%d,%d) defaults to single-cell mortar (no right cell)\n",
					mPlantCol, mRow);

			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetFramesForLayer("anim_unarmed_idle");
		}
		break;
	case SeedType::SEED_KERNELPULT:
		PVZP_ASSERT(aBodyReanim);
		aBodyReanim->AssignRenderGroupToPrefix("Cornpult_butter", RENDER_GROUP_HIDDEN);
		break;
	case SeedType::SEED_MAGNETSHROOM:
		PVZP_ASSERT(aBodyReanim);
		aBodyReanim->SetTruncateDisappearingFrames();
		break;
	case SeedType::SEED_SPIKEROCK:
		mPlantHealth = 450;
		PVZP_ASSERT(aBodyReanim);
		break;
	case SeedType::SEED_SPROUT:
		break;
	case SeedType::SEED_FLOWERPOT:
		if (IsInPlay())
		{
			mState = PlantState::STATE_FLOWERPOT_INVULNERABLE;
			mStateCountdown = 100;
		}
		break;
	case SeedType::SEED_LILYPAD:
		if (IsInPlay())
		{
			mState = PlantState::STATE_LILYPAD_INVULNERABLE;
			mStateCountdown = 100;
		}
		break;
	case SeedType::SEED_TANGLEKELP:
		PVZP_ASSERT(aBodyReanim);
		aBodyReanim->SetTruncateDisappearingFrames();
	default:
		break;
	}

	if ((mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BIG_TIME) &&
		(theSeedType == SeedType::SEED_WALLNUT || theSeedType == SeedType::SEED_SUNFLOWER || theSeedType == SeedType::SEED_MARIGOLD))
	{
		mPlantHealth *= 2;
	}
	mPlantMaxHealth = mPlantHealth;

	if (mSeedType != SeedType::SEED_FLOWERPOT && IsOnBoard())
	{
		PVZP_ASSERT(mBoard);
		Plant* aFlowerPot = mBoard->GetFlowerPotAt(mPlantCol, mRow);
		if (aFlowerPot)
			mApp->ReanimationGet(aFlowerPot->mBodyReanimID)->mAnimRate = 0.0f;
	}
}

int Plant::CalcRenderOrder()
{
	PLANT_ORDER anOrder = PLANT_ORDER::PLANT_ORDER_NORMAL;
	RenderLayer aLayer = RenderLayer::RENDER_LAYER_PLANT;

	SeedType aSeedType = mSeedType;
	if (mSeedType == SeedType::SEED_IMITATER && mImitaterType != SeedType::SEED_NONE)
		aSeedType = mImitaterType;

	if (mApp->IsWallnutBowlingLevel())
	{
		aLayer = RenderLayer::RENDER_LAYER_PROJECTILE;
	}
	else if (aSeedType == SeedType::SEED_PUMPKINSHELL)
	{
		anOrder = PLANT_ORDER::PLANT_ORDER_PUMPKIN;
	}
	else if (IsFlying(aSeedType))
	{
		anOrder = PLANT_ORDER::PLANT_ORDER_FLYER;
	}
	else if (aSeedType == SeedType::SEED_FLOWERPOT || (aSeedType == SeedType::SEED_LILYPAD && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN))
	{
		anOrder = PLANT_ORDER::PLANT_ORDER_LILYPAD;
	}

	return Board::MakeRenderOrder(aLayer, mRow, anOrder * 5 - mX + 800);
}

void Plant::SetSleeping(bool theIsAsleep)
{
	if (mIsAsleep == theIsAsleep || NotOnGround())
		return;

	mIsAsleep = theIsAsleep;
	if (theIsAsleep)
	{
		float aPosX = mX + 50.0f;
		float aPosY = mY + 40.0f;
		if (mSeedType == SeedType::SEED_FUMESHROOM)
			aPosX += 12.0f;
		else if (mSeedType == SeedType::SEED_SCAREDYSHROOM)
			aPosY -= 20.0f;
		else if (mSeedType == SeedType::SEED_GLOOMSHROOM)
			aPosY -= 12.0f;

		Reanimation* aSleepReanim = mApp->AddReanimation(aPosX, aPosY, mRenderOrder + 2, ReanimationType::REANIM_SLEEPING);
		aSleepReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
		aSleepReanim->mAnimRate = RandRangeFloat(6.0f, 8.0f);
		aSleepReanim->mAnimTime = RandRangeFloat(0.0f, 0.9f);
		mSleepingReanimID = mApp->ReanimationGetID(aSleepReanim);
	}
	else
	{
		mApp->RemoveReanimation(mSleepingReanimID);
		mSleepingReanimID = ReanimationID::REANIMATIONID_NULL;
	}

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	if (theIsAsleep)
	{
		if (!IsInPlay() && mSeedType == SeedType::SEED_SUNSHROOM)
		{
			aBodyReanim->SetFramesForLayer("anim_bigsleep");
		}
		else if (aBodyReanim->TrackExists("anim_sleep"))
		{
			float aAnimTime = aBodyReanim->mAnimTime;
			aBodyReanim->StartBlend(20);
			aBodyReanim->SetFramesForLayer("anim_sleep");
			aBodyReanim->mAnimTime = aAnimTime;
		}
		else
		{
			aBodyReanim->mAnimRate = 1.0f;
		}

		EndBlink();
	}
	else
	{
		if (!IsInPlay() && mSeedType == SeedType::SEED_SUNSHROOM)
		{
			aBodyReanim->SetFramesForLayer("anim_bigidle");
		}
		else if (aBodyReanim->TrackExists("anim_idle"))
		{
			float aAnimTime = aBodyReanim->mAnimTime;
			aBodyReanim->StartBlend(20);
			aBodyReanim->SetFramesForLayer("anim_idle");
			aBodyReanim->mAnimTime = aAnimTime;
		}

		if (aBodyReanim->mAnimRate < 2.0f && IsInPlay())
			aBodyReanim->mAnimRate = RandRangeFloat(10.0f, 15.0f);
	}
}

int Plant::GetDamageRangeFlags(PlantWeapon thePlantWeapon)
{
	switch (mSeedType)
	{
	case SeedType::SEED_CACTUS:
		return thePlantWeapon == PlantWeapon::WEAPON_SECONDARY ? 1 : 2;
	case SeedType::SEED_CHERRYBOMB:
	case SeedType::SEED_JALAPENO:
	case SeedType::SEED_COBCANNON:
	case SeedType::SEED_DOOMSHROOM:
		return 127;
	case SeedType::SEED_MELONPULT:
	case SeedType::SEED_CABBAGEPULT:
	case SeedType::SEED_KERNELPULT:
	case SeedType::SEED_WINTERMELON:
		return 13;
	case SeedType::SEED_POTATOMINE:
		return 77;
	case SeedType::SEED_SQUASH:
		return 13;
	case SeedType::SEED_PUFFSHROOM:
	case SeedType::SEED_SEASHROOM:
	case SeedType::SEED_FUMESHROOM:
	case SeedType::SEED_GLOOMSHROOM:
	case SeedType::SEED_CHOMPER:
		return 9;
	case SeedType::SEED_CATTAIL:
		return 11;
	case SeedType::SEED_TANGLEKELP:
		return 5;
	case SeedType::SEED_GIANT_WALLNUT:
		return 17;
	default:
		return 1;
	}
}

bool Plant::IsOnHighGround()
{
	return mBoard && mBoard->mGridSquareType[mPlantCol][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND;
}

void Plant::SpikeRockTakeDamage()
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

	SpikeweedAttack();

	mPlantHealth -= 50;
	if (mPlantHealth <= 300)
	{
		aBodyReanim->AssignRenderGroupToTrack("bigspike3", RENDER_GROUP_HIDDEN);
	}
	if (mPlantHealth <= 150)
	{
		aBodyReanim->AssignRenderGroupToTrack("bigspike2", RENDER_GROUP_HIDDEN);
	}
	if (mPlantHealth <= 0)
	{
		mApp->PlayFoley(FoleyType::FOLEY_SQUISH);
		Die();
	}
}

bool Plant::IsSpiky()
{
	return mSeedType == SeedType::SEED_SPIKEWEED || mSeedType == SeedType::SEED_SPIKEROCK;
}

void Plant::DoRowAreaDamage(int theDamage, unsigned int theDamageFlags)
{
	int aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
	Rect aAttackRect = GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		int aDiffY = (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS) ? 0 : (aZombie->mRow - mRow);
		if (mSeedType == SeedType::SEED_GLOOMSHROOM)
		{
			if (aDiffY < -1 || aDiffY > 1)
				continue;
		}
		else if (aDiffY)
			continue;

		if (aZombie->mOnHighGround == IsOnHighGround() && aZombie->EffectedByDamage(aDamageRangeFlags))
		{
			Rect aZombieRect = aZombie->GetZombieRect();
			if (GetRectOverlap(aAttackRect, aZombieRect) > 0)
			{
				int aDamage = theDamage;
				if ((aZombie->mZombieType == ZombieType::ZOMBIE_ZAMBONI || aZombie->mZombieType == ZombieType::ZOMBIE_CATAPULT) &&
					(TestBit(theDamageFlags, DamageFlags::DAMAGE_SPIKE)))
				{
					aDamage = 1800;

					if (mSeedType == SeedType::SEED_SPIKEROCK)
					{
						SpikeRockTakeDamage();
					}
					else
					{
						Die();
					}
				}

				aZombie->TakeDamage(aDamage, theDamageFlags);
				mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
			}
		}
	}
}

PvzpParticleSystem* Plant::AddAttachedParticle(int thePosX, int thePosY, int theRenderPosition, ParticleEffect theEffect)
{
	PvzpParticleSystem* aParticle = mApp->ParticleTryToGet(mParticleID);
	if (aParticle)
		aParticle->ParticleSystemDie();

	PvzpParticleSystem* aNewParticle = mApp->AddPvzpParticle(thePosX, thePosY, theRenderPosition, theEffect);
	if (aNewParticle)
		mParticleID = mApp->ParticleGetID(aNewParticle);

	return aNewParticle;
}

bool Plant::FindTargetAndFire(int theRow, PlantWeapon thePlantWeapon)
{
	Zombie* aZombie = FindTargetZombie(theRow, thePlantWeapon);
	if (aZombie == nullptr && mSeedType == SeedType::SEED_GATLINGPEA && mModMerged &&
		mModMergedBase == SeedType::SEED_THREEPEATER)
	{
		// [PVZ-MOD] 机枪射手继承三线射手：本行没目标时，上/下行的目标也能触发开火（弹体本身会追踪）。
		for (int aRowDelta = -1; aRowDelta <= 1; aRowDelta += 2)
		{
			int aTargetRow = mRow + aRowDelta;
			if (aTargetRow < 0 || aTargetRow >= MAX_GRID_SIZE_Y)
				continue;
			if (!mBoard->RowCanHaveZombies(aTargetRow))
				continue;
			aZombie = FindTargetZombie(aTargetRow, thePlantWeapon);
			if (aZombie != nullptr)
				break;
		}
	}
	if (aZombie == nullptr)
	{
		// [PVZ-MOD] 地面上的掉落防具也算"目标"：本行前方有掉落防具时，射手照样开火（子弹由弹丸碰撞去打它）。
		if (ModConfig::CONE_ATTRACTS_PLANTS <= 0 || !mBoard->ModHasDroppedArmorAhead(theRow, mX))
		{
			return false;
		}
	}

	EndBlink();
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mHeadReanimID);

	if (mSeedType == SeedType::SEED_SPLITPEA && thePlantWeapon == PlantWeapon::WEAPON_SECONDARY)
	{
		Reanimation* aHeadReanim2 = mApp->ReanimationGet(mHeadReanimID2);
		aHeadReanim2->StartBlend(20);
		aHeadReanim2->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
		aHeadReanim2->mAnimRate = 35.0f;
		aHeadReanim2->SetFramesForLayer("anim_splitpea_shooting");
		mShootingCounter = 26;
	}
	else if (aHeadReanim && aHeadReanim->TrackExists("anim_shooting"))
	{
		aHeadReanim->StartBlend(20);
		aHeadReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
		aHeadReanim->mAnimRate = 35.0f;
		aHeadReanim->SetFramesForLayer("anim_shooting");

		mShootingCounter = 35;
		if (mSeedType == SeedType::SEED_REPEATER || mSeedType == SeedType::SEED_SPLITPEA || mSeedType == SeedType::SEED_LEFTPEATER)
		{
			aHeadReanim->mAnimRate = 45.0f;
			mShootingCounter = 26;
		}
		else if (mSeedType == SeedType::SEED_GATLINGPEA)
		{
			aHeadReanim->mAnimRate = 38.0f;
			mShootingCounter = 100;
		}
	}
	else if (mState == PlantState::STATE_CACTUS_HIGH)
	{
		PlayBodyReanim("anim_shootinghigh", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 35.0f);
		mShootingCounter = 23;
	}
	else if (mSeedType == SeedType::SEED_GLOOMSHROOM)
	{
		PlayBodyReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 14.0f);
		mShootingCounter = 200;
	}
	else if (mSeedType == SeedType::SEED_CATTAIL)
	{
		PlayBodyReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 30.0f);
		mShootingCounter = 50;
	}
	else if (aBodyReanim && aBodyReanim->TrackExists("anim_shooting"))
	{
		PlayBodyReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 35.0f);

		switch (mSeedType)
		{
		case SeedType::SEED_FUMESHROOM:     mShootingCounter = 50;  break;
		case SeedType::SEED_PUFFSHROOM:     mShootingCounter = 29;  break;
		case SeedType::SEED_SCAREDYSHROOM:  mShootingCounter = 25;  break;
		case SeedType::SEED_CABBAGEPULT:    mShootingCounter = 32;  break;
		case SeedType::SEED_MELONPULT:
		case SeedType::SEED_WINTERMELON:    mShootingCounter = 36;  break;
		case SeedType::SEED_KERNELPULT:
		{
			if (Sexy::Rand(4) == 0)
			{
				aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
				aBodyReanim->AssignRenderGroupToPrefix("Cornpult_butter", RENDER_GROUP_NORMAL);
				aBodyReanim->AssignRenderGroupToPrefix("Cornpult_kernal", RENDER_GROUP_HIDDEN);
				mState = PlantState::STATE_KERNELPULT_BUTTER;
			}

			mShootingCounter = 30;
			break;
		}
		case SeedType::SEED_CACTUS:         mShootingCounter = 35;  break;
		default:                            mShootingCounter = 29;  break;
		}
	}
	else
		Fire(aZombie, theRow, thePlantWeapon);

	return true;
}

void Plant::LaunchThreepeater()
{
	int rowAbove = mRow - 1;
	int rowBelow = mRow + 1;

	Zombie* aMainTarget = FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY);
	Zombie* aAboveTarget = mBoard->RowCanHaveZombies(rowAbove) ? FindTargetZombie(rowAbove, PlantWeapon::WEAPON_PRIMARY) : nullptr;
	Zombie* aBelowTarget = mBoard->RowCanHaveZombies(rowBelow) ? FindTargetZombie(rowBelow, PlantWeapon::WEAPON_PRIMARY) : nullptr;
	if (aMainTarget || aAboveTarget || aBelowTarget)
	{
		Reanimation* aHeadReanim1 = mApp->ReanimationGet(mHeadReanimID);
		Reanimation* aHeadReanim2 = mApp->ReanimationGet(mHeadReanimID2);
		Reanimation* aHeadReanim3 = mApp->ReanimationGet(mHeadReanimID3);

		if (mBoard->RowCanHaveZombies(rowBelow))
		{
			aHeadReanim1->StartBlend(10);
			aHeadReanim1->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
			aHeadReanim1->mAnimRate = 20.0f;
			aHeadReanim1->SetFramesForLayer("anim_shooting1");
		}

		aHeadReanim2->StartBlend(10);
		aHeadReanim2->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
		aHeadReanim2->mAnimRate = 20.0f;
		aHeadReanim2->SetFramesForLayer("anim_shooting2");

		if (mBoard->RowCanHaveZombies(rowAbove))
		{
			aHeadReanim3->StartBlend(10);
			aHeadReanim3->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
			aHeadReanim3->mAnimRate = 20.0f;
			aHeadReanim3->SetFramesForLayer("anim_shooting3");
		}

		mShootingCounter = 35;
	}
}

bool Plant::FindStarFruitTarget()
{
	if (mRecentlyEatenCountdown > 0)
		return true;

	int aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
	int aCenterStarX = mX + 40;
	int aCenterStarY = mY + 40;

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		Rect aZombieRect = aZombie->GetZombieRect();
		if (aZombie->EffectedByDamage(aDamageRangeFlags))
		{
			if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS && mPlantCol >= 5)
				return true;

			if (aZombie->mRow == mRow)
			{
				if (aZombieRect.mX + aZombieRect.mWidth < aCenterStarX)
					return true;
			}
			else
			{
				if (aZombie->mZombieType == ZombieType::ZOMBIE_DIGGER)
					aZombieRect.mWidth += 10;

				float aProjectileTime = Distance2D(aCenterStarX, aCenterStarY, aZombieRect.mX + aZombieRect.mWidth / 2, aZombieRect.mY + aZombieRect.mHeight / 2) / 3.33f;
				int aZombieHitX = aZombie->ZombieTargetLeadX(aProjectileTime) - aZombieRect.mWidth / 2;
				if ((aZombieHitX + aZombieRect.mWidth > aCenterStarX) && (aZombieHitX < aCenterStarX))
					return true;

				int aCenterZombieX = aZombieHitX + aZombieRect.mWidth / 2;
				int aCenterZombieY = aZombieRect.mY + aZombieRect.mHeight / 2;
				float angle = RAD_TO_DEG(atan2(aCenterZombieY - aCenterStarY, aCenterZombieX - aCenterStarX));
				if (abs(aZombie->mRow - mRow) < 2)
				{
					if ((angle > 20.0f && angle < 40.0f) || (angle < -25.0f && angle > -45.0f))
						return true;
				}
				else
				{
					if ((angle > 25.0f && angle < 35.0f) || (angle < -28.0f && angle > -38.0f))
						return true;
				}
			}
		}
	}

	return false;
}

void Plant::LaunchStarFruit()
{
	if (FindStarFruitTarget())
	{
		PlayBodyReanim("anim_shoot", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 28.0f);
		mShootingCounter = 40;
	}
}

void Plant::StarFruitFire()
{
	mApp->PlayFoley(FoleyType::FOLEY_THROW);

	float aShootAngleX = cos(DEG_TO_RAD(30.0f)) * 3.33f;
	float aShootAngleY = sin(DEG_TO_RAD(30.0f)) * 3.33f;
	for (int i = 0; i < 5; i++)
	{
		Projectile* aProjectile = mBoard->AddProjectile(mX + 25, mY + 25, mRenderOrder - 1, mRow, ProjectileType::PROJECTILE_STAR);
		aProjectile->mDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
		aProjectile->mMotionType = ProjectileMotion::MOTION_STAR;
		if (ModConfig::STARFRUIT_PIERCE_HITS > 0)
		{
			aProjectile->mModPierceHitsLeft = ModConfig::STARFRUIT_PIERCE_HITS;
			aProjectile->mModFirstHitPrecise = true;
			aProjectile->mModDamageOverride = ModConfig::STARFRUIT_DAMAGE;
		}

		switch (i)
		{
		case 0:     aProjectile->mVelX = -3.33f;         aProjectile->mVelY = 0.0f;             break;
		case 1:     aProjectile->mVelX = 0.0f;          aProjectile->mVelY = 3.33f;             break;
		case 2:     aProjectile->mVelX = 0.0f;          aProjectile->mVelY = -3.33f;            break;
		case 3:     aProjectile->mVelX = aShootAngleX;  aProjectile->mVelY = aShootAngleY;      break;
		case 4:     aProjectile->mVelX = aShootAngleX;  aProjectile->mVelY = -aShootAngleY;     break;
		default:    PVZP_ASSERT(false);                                                               break;
		}
	}
}

void Plant::UpdateShooter()
{
	// [PVZ-MOD] repeater fires twice as fast when planted alone
	if (mSeedType == SeedType::SEED_REPEATER && !mModStackedOnPeashooter && !mModStackedOnThreepeater && ModConfig::REPEATER_ALONE_EXTRA_TICK > 0)
	{
		mLaunchCounter -= ModConfig::REPEATER_ALONE_EXTRA_TICK;
	}
	// [PVZ-MOD] scaredy-shroom: the farther the zombie, the faster the plant shoots
	if (mSeedType == SeedType::SEED_SCAREDYSHROOM && ModConfig::SCAREDY_FAR_EXTRA_TICK > 0 &&
		mState == PlantState::STATE_READY)
	{
		Zombie* aNearTarget = FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY);
		bool aFarAway = (aNearTarget == nullptr) || (aNearTarget->mPosX - mX > 170.0f);
		if (aFarAway)
			mLaunchCounter -= ModConfig::SCAREDY_FAR_EXTRA_TICK;
	}
	mLaunchCounter--;
	if (mLaunchCounter <= 0)
	{
		int aLaunchRate = mLaunchRate;
		if (mModMerged && mModMergedBase == SeedType::SEED_THREEPEATER && ModConfig::REPEATER_THREE_INTERVAL > 0)
			aLaunchRate = ModConfig::REPEATER_THREE_INTERVAL;
		mLaunchCounter = aLaunchRate - Sexy::Rand(15);

		if (mSeedType == SeedType::SEED_THREEPEATER)
		{
			LaunchThreepeater();
		}
		else if (mSeedType == SeedType::SEED_STARFRUIT)
		{
			LaunchStarFruit();
		}
		else if (mSeedType == SeedType::SEED_SPLITPEA)
		{
			FindTargetAndFire(mRow, PlantWeapon::WEAPON_PRIMARY);
			FindTargetAndFire(mRow, PlantWeapon::WEAPON_SECONDARY);
		}
		else if (mSeedType == SeedType::SEED_CACTUS)
		{
			if (mState == PlantState::STATE_CACTUS_HIGH)
			{
				FindTargetAndFire(mRow, PlantWeapon::WEAPON_PRIMARY);
			}
			else if (mState == PlantState::STATE_CACTUS_LOW)
			{
				FindTargetAndFire(mRow, PlantWeapon::WEAPON_SECONDARY);
			}
		}
		else
		{
			FindTargetAndFire(mRow, PlantWeapon::WEAPON_PRIMARY);
		}
	}

	if (mLaunchCounter == 50 && mSeedType == SeedType::SEED_CATTAIL)
	{
		FindTargetAndFire(mRow, PlantWeapon::WEAPON_PRIMARY);
	}
	if (mLaunchCounter == 25)
	{
		if (mSeedType == SeedType::SEED_REPEATER || mSeedType == SeedType::SEED_LEFTPEATER)
		{
			FindTargetAndFire(mRow, PlantWeapon::WEAPON_PRIMARY);
		}
		else if (mSeedType == SeedType::SEED_SPLITPEA)
		{
			FindTargetAndFire(mRow, PlantWeapon::WEAPON_SECONDARY);
		}
	}
}

bool Plant::MakesSun()
{
	return mSeedType == SeedType::SEED_SUNFLOWER || mSeedType == SeedType::SEED_TWINSUNFLOWER || mSeedType == SeedType::SEED_SUNSHROOM;
}

void Plant::UpdateProductionPlant()
{
	if (!IsInPlay() || mApp->IsIZombieLevel() || mApp->mGameMode == GameMode::GAMEMODE_UPSELL || mApp->mGameMode == GameMode::GAMEMODE_INTRO)
		return;

	if (mBoard->HasLevelAwardDropped())
		return;

	if (mSeedType == SeedType::SEED_MARIGOLD && mBoard->mCurrentWave == mBoard->mNumWaves)
	{
		if (mState != PlantState::STATE_MARIGOLD_ENDING)
		{
			mState = PlantState::STATE_MARIGOLD_ENDING;
			mStateCountdown = 6000;
		}
		else if (mStateCountdown <= 0)
			return;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND && mBoard->mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT)
		return;

	mLaunchCounter--;
	if (mLaunchCounter <= 100)
	{
		int aFlashCountdown = PvzpAnimateCurve(100, 0, mLaunchCounter, 0, 100, PvzpCurves::CURVE_LINEAR);
		mEatenFlashCountdown = std::max(mEatenFlashCountdown, aFlashCountdown);
	}
	if (mLaunchCounter <= 0)
	{
		mLaunchCounter = RandRangeInt(mLaunchRate - 150, mLaunchRate);
		mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);

		if (mSeedType == SeedType::SEED_SUNSHROOM)
		{
			if (mState == PlantState::STATE_SUNSHROOM_SMALL)
			{
				mBoard->AddCoin(mX, mY, CoinType::COIN_SMALLSUN, CoinMotion::COIN_MOTION_FROM_PLANT);
			}
			else
			{
				mBoard->AddCoin(mX, mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
			}
		}
		else if (mSeedType == SeedType::SEED_SUNFLOWER)
		{
			mBoard->AddCoin(mX, mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
		}
		else if (mSeedType == SeedType::SEED_TWINSUNFLOWER)
		{
			mBoard->AddCoin(mX, mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
			mBoard->AddCoin(mX, mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
		}
		else if (mSeedType == SeedType::SEED_MARIGOLD)
		{
			if (ModConfig::MARIGOLD_CARD > 0)
			{
				mBoard->ModMarigoldProduceCard(this);
				return;
			}
			mBoard->AddCoin(mX, mY, (Sexy::Rand(100) < 10) ? CoinType::COIN_GOLD : CoinType::COIN_SILVER, CoinMotion::COIN_MOTION_COIN);
		}

		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BIG_TIME)
		{
			if (mSeedType == SeedType::SEED_SUNFLOWER)
			{
				mBoard->AddCoin(mX, mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
			}
			else if (mSeedType == SeedType::SEED_MARIGOLD)
			{
				mBoard->AddCoin(mX, mY, CoinType::COIN_SILVER, CoinMotion::COIN_MOTION_COIN);
			}
		}
	}
}

void Plant::UpdateSunShroom()
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (mState == PlantState::STATE_SUNSHROOM_SMALL)
	{
		if (mStateCountdown == 0)
		{
			PlayBodyReanim("anim_grow", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 12.0f);
			mState = PlantState::STATE_SUNSHROOM_GROWING;
			mApp->PlayFoley(FoleyType::FOLEY_PLANTGROW);
		}

		UpdateProductionPlant();
	}
	else if (mState == PlantState::STATE_SUNSHROOM_GROWING)
	{
		if (aBodyReanim->mLoopCount > 0)
		{
			PlayBodyReanim("anim_bigidle", ReanimLoopType::REANIM_LOOP, 10, RandRangeFloat(12.0f, 15.0f));
			mState = PlantState::STATE_SUNSHROOM_BIG;
			std::fprintf(stderr, "[PVZ-MOD] sun-shroom visual state -> big (anim_bigidle)\n");
		}
	}
	else
	{
		UpdateProductionPlant();
	}
}

void Plant::UpdateGraveBuster()
{
	if (mState == PlantState::STATE_GRAVEBUSTER_LANDING)
	{
		if (mApp->ReanimationGet(mBodyReanimID)->mLoopCount > 0)
		{
			PlayBodyReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 10, 12.0f);
			mStateCountdown = 400;
			mState = PlantState::STATE_GRAVEBUSTER_EATING;
			AddAttachedParticle(mX + 40, mY + 40, mRenderOrder + 4, ParticleEffect::PARTICLE_GRAVE_BUSTER);
		}
	}
	else if (mState == PlantState::STATE_GRAVEBUSTER_EATING && mStateCountdown == 0)
	{
		GridItem* aGraveStone = mBoard->GetGraveStoneAt(mPlantCol, mRow);
		if (aGraveStone)
		{
			aGraveStone->GridItemDie();
			mBoard->mGravesCleared++;
			// [PVZ-MOD] 墓碑吞噬者吞掉墓碑后，原地留下一块回血地砖
			if (ModConfig::GRAVEBUSTER_HEAL_TILE > 0)
			{
				mBoard->AddHealTile(mPlantCol, mRow);
				std::fprintf(stderr, "[PVZ-MOD] grave buster ate a gravestone: heal tile created at (%d, %d)\n",
					mPlantCol, mRow);
			}
		}

		mApp->AddPvzpParticle(mX + 40, mY + 80, mRenderOrder + 4, ParticleEffect::PARTICLE_GRAVE_BUSTER_DIE);
		Die();
		mBoard->DropLootPiece(mX + 40, mY, 12);
	}
}

void Plant::PlayBodyReanim(const char* theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate)
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

	if (theBlendTime > 0)
		aBodyReanim->StartBlend(theBlendTime);
	if (theAnimRate > 0.0f)
		aBodyReanim->mAnimRate = theAnimRate;

	aBodyReanim->mLoopType = theLoopType;
	aBodyReanim->mLoopCount = 0;
	aBodyReanim->SetFramesForLayer(theTrackName);
}

void Plant::UpdatePotato()
{
	// [PVZ-MOD] 大嘴花留下的防具堆：永远不会武装、也不会爆炸
	if (mModArmorPile)
	{
		if (mPlantHealth != mPlantMaxHealth && mFrame % 300 == 0 && SDL_getenv("PVZ_MOD_TEST_CHOMPERPILE") != nullptr)
			std::fprintf(stderr, "[PVZ-MOD] armor pile hp %d/%d\n", mPlantHealth, mPlantMaxHealth);
		return;
	}

	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

	// [PVZ-MOD] potato mine armed immediately after planting
	if (ModConfig::POTATOMINE_INSTANT_ARM > 0 && mState == PlantState::STATE_NOTREADY)
		mStateCountdown = 0;

	if (mState == PlantState::STATE_NOTREADY)
	{
		if (mStateCountdown == 0)
		{
			mApp->AddPvzpParticle(mX + mWidth / 2, mY + mHeight / 2, mRenderOrder, ParticleEffect::PARTICLE_POTATO_MINE_RISE);
			PlayBodyReanim("anim_rise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 18.0f);
			mState = PlantState::STATE_POTATO_RISING;
			mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
		}
	}
	else if (mState == PlantState::STATE_POTATO_RISING)
	{
		if (aBodyReanim->mLoopCount > 0)
		{
			float aRate = RandRangeFloat(12.0f, 15.0f);
			PlayBodyReanim("anim_armed", ReanimLoopType::REANIM_LOOP, 0, aRate);

			Reanimation* aLightReanim = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder + 2, GetPlantDefinition(mSeedType).mReanimationType);
			aLightReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
			aLightReanim->mAnimRate = aRate - 2.0f;
			aLightReanim->SetFramesForLayer("anim_glow");
			aLightReanim->mFrameCount = 10;
			aLightReanim->ShowOnlyTrack("anim_glow");
			aLightReanim->SetTruncateDisappearingFrames("anim_glow", false);
			mLightReanimID = mApp->ReanimationGetID(aLightReanim);
			aLightReanim->AttachToAnotherReanimation(aBodyReanim, "anim_light");

			mState = PlantState::STATE_POTATO_ARMED;
			mBlinkCountdown = 400 + Sexy::Rand(4000);
		}
	}
	else if (mState == PlantState::STATE_POTATO_ARMED)
	{
		if (FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY))
		{
			DoSpecial();
		}
		else
		{
			Reanimation* aLightReanim = mApp->ReanimationTryToGet(mLightReanimID);
			if (aLightReanim)
			{
				aLightReanim->mFrameCount = PvzpAnimateCurve(200, 50, DistanceToClosestZombie(), 10, 3, PvzpCurves::CURVE_LINEAR);
			}
		}
	}
}

void Plant::UpdateTanglekelp()
{
	// [PVZ-MOD] batch 9：水草不再一次性自毁，而是每隔一段时间把前后一格的僵尸缠入水下，
	// 顺便给同一行水面的掉落防具加上缠绕效果（见 TANGLEKELP_* 常量）。
	if (ModConfig::TANGLEKELP_PERIODIC > 0)
	{
		if (mModTangleTimer > 0)
		{
			mModTangleTimer--;
			return;
		}

		for (Zombie* aZombie : mBoard->mZombies)
		{
			if (aZombie == nullptr || aZombie->mDead || aZombie->IsDeadOrDying())
				continue;
			if (aZombie->mRow != mRow)
				continue;
			if (std::fabs(aZombie->mPosX - static_cast<float>(mX)) > ModConfig::TANGLEKELP_RANGE)
				continue;

			std::fprintf(stderr, "[PVZ-MOD] tangle kelp dragged zombie under (row %d, x %.0f)\n",
				aZombie->mRow, aZombie->mPosX);
			aZombie->PoolSplash(false);
			aZombie->DragUnder();
			aZombie->DieWithLoot();
		}

		if (ModConfig::TANGLEKELP_TANGLE_ARMOR > 0)
		{
			int aTangled = 0;
			for (GridItem* aItem : mBoard->mGridItems)
			{
				if (aItem == nullptr || (aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_CONE &&
					aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_BUCKET))
					continue;
				if (aItem->mGridY != mRow || !mBoard->IsPoolSquare(aItem->mGridX, aItem->mGridY))
					continue;
				if (std::fabs(aItem->mPosX - static_cast<float>(mX)) > ModConfig::TANGLEKELP_RANGE)
					continue;

				aItem->mModTangleCounter = ModConfig::TANGLEKELP_ARMOR_TANGLE_TIME;
				aTangled++;
			}
			if (aTangled > 0)
			{
				std::fprintf(stderr, "[PVZ-MOD] tangle kelp tangled %d water armor(s) for %d frames\n",
					aTangled, ModConfig::TANGLEKELP_ARMOR_TANGLE_TIME);
			}
		}

		mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
		mModTangleTimer = ModConfig::TANGLEKELP_INTERVAL;
		return;
	}

	if (mState != PlantState::STATE_TANGLEKELP_GRABBING)
	{
		Zombie* aZombie = FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY);
		if (aZombie)
		{
			mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
			mState = PlantState::STATE_TANGLEKELP_GRABBING;
			mStateCountdown = 100;
			aZombie->PoolSplash(false);

			float aVinesPosX = -13.0f;
			float aVinesPosY = 15.0f;
			if (aZombie->mZombieType == ZombieType::ZOMBIE_SNORKEL)
			{
				aVinesPosX = -43.0f;
				aVinesPosY = 55.0f;
			}
			if (aZombie->mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING)
			{
				aVinesPosX = -20.0f;
				aVinesPosY = 37.0f;
			}
			Reanimation* aGrabReanim = aZombie->AddAttachedReanim(aVinesPosX, aVinesPosY, ReanimationType::REANIM_TANGLEKELP);
			if (aGrabReanim)
			{
				aGrabReanim->SetFramesForLayer("anim_grab");
				aGrabReanim->mAnimRate = 24.0f;
				aGrabReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
			}

			mTargetZombieID = mBoard->ZombieGetID(aZombie);
		}
	}
	else
	{
		if (mStateCountdown == 50)
		{
			Zombie* aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
			if (aZombie)
			{
				aZombie->DragUnder();
				aZombie->PoolSplash(false);
			}
		}

		if (mStateCountdown == 20)
		{
			int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
			Reanimation* aSplashReanim = mApp->AddReanimation(mX - 23, mY + 7, aRenderPosition, ReanimationType::REANIM_SPLASH);
			aSplashReanim->OverrideScale(1.3f, 1.3f);

			mApp->AddPvzpParticle(mX + 31, mY + 64, aRenderPosition, ParticleEffect::PARTICLE_PLANTING_POOL);
			mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
		}

		if (mStateCountdown == 0)
		{
			Die();

			Zombie* aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
			if (aZombie)
			{
				aZombie->DieWithLoot();
			}
		}
	}
}

void Plant::SpikeweedAttack()
{
	PVZP_ASSERT(IsSpiky());

	if (mState != PlantState::STATE_SPIKEWEED_ATTACKING)
	{
		PlayBodyReanim("anim_attack", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 18.0f);
		mApp->PlaySample(SOUND_THROW);

		mState = PlantState::STATE_SPIKEWEED_ATTACKING;
		mStateCountdown = 100;
	}
}

void Plant::UpdateSpikeweed()
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);


	// [PVZ-MOD] 钢地刺：扎到铁制防具时吸收铁皮强化自身
	if (ModConfig::SPIKEROCK_ARMOR_DRAIN > 0 && mSeedType == SeedType::SEED_SPIKEROCK)
	{
		mModDrainTimer--;
		if (mModDrainTimer <= 0)
		{
			mModDrainTimer = 50;
			bool aHitMetal = false;
			for (Zombie* aZombie : mBoard->mZombies)
			{
				if (aZombie->mDead || aZombie->IsDeadOrDying())
					continue;
				if (aZombie->mRow != mRow)
					continue;
				if (aZombie->mPosX < mX - 20.0f || aZombie->mPosX > mX + 40.0f)
					continue;
				if (aZombie->mHelmType == HelmType::HELMTYPE_PAIL
					|| aZombie->mHelmType == HelmType::HELMTYPE_FOOTBALL
					|| aZombie->mHelmType == HelmType::HELMTYPE_DIGGER
					|| aZombie->mZombieType == ZombieType::ZOMBIE_DOOR)
				{
					aHitMetal = true;
					break;
				}
			}
			if (aHitMetal)
			{
				int aBefore = mPlantHealth;
				int aMaxBefore = mPlantMaxHealth;
				if (mPlantHealth < mPlantMaxHealth)
				{
					mPlantHealth += ModConfig::SPIKEROCK_DRAIN_HEAL;
					if (mPlantHealth > mPlantMaxHealth)
						mPlantHealth = mPlantMaxHealth;
				}
				else if (mPlantMaxHealth < ModConfig::SPIKEROCK_DRAIN_MAX_HEALTH)
				{
					mPlantMaxHealth += ModConfig::SPIKEROCK_DRAIN_HEAL;
					if (mPlantMaxHealth > ModConfig::SPIKEROCK_DRAIN_MAX_HEALTH)
						mPlantMaxHealth = ModConfig::SPIKEROCK_DRAIN_MAX_HEALTH;
					mPlantHealth = mPlantMaxHealth;
				}
				if (aBefore != mPlantHealth || aMaxBefore != mPlantMaxHealth)
					std::fprintf(stderr, "[PVZ-MOD] spikerock drained metal armor: hp %d -> %d / %d\n",
						aBefore, mPlantHealth, mPlantMaxHealth);
			}
		}
	}
	if (mState == PlantState::STATE_SPIKEWEED_ATTACKING)
	{
		if (mStateCountdown == 0)
		{
			mState = PlantState::STATE_NOTREADY;
		}
		else if (mSeedType == SeedType::SEED_SPIKEROCK)
		{
			if (mStateCountdown == 70 || mStateCountdown == 32)
			{
				DoRowAreaDamage(20, 33U);

			}
		}
		else if (mStateCountdown == 75)
		{
			DoRowAreaDamage(20, 33U);
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			PlayIdleAnim(RandRangeFloat(12.0f, 15.0f));
		}
	}
	else
	{
		// [PVZ-MOD] 地刺/钢地刺的攻击触发表：原版靠 FindTargetZombie(WEAPON_PRIMARY)，
		// 但地刺的 PlantDefinition 没有武器定义，导致 GetDamageRangeFlags 为 0、永远找不到目标（僵尸直接走过去）。
		bool aHasTarget = false;
		for (Zombie* aZombie : mBoard->mZombies)
		{
			if (aZombie->mDead || aZombie->IsDeadOrDying())
				continue;
			if (aZombie->mRow != mRow)
				continue;
			if (aZombie->mPosX < mX - 20.0f || aZombie->mPosX > mX + 40.0f)
				continue;
			aHasTarget = true;
			break;
		}
		if (aHasTarget)
			SpikeweedAttack();
	}
}

void Plant::UpdateScaredyShroom()
{
	if (mShootingCounter > 0)
		return;

	bool aHasZombieNearby = false;

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		Rect aZombieRect = aZombie->GetZombieRect();
		int aDiffY = (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS) ? 0 : (aZombie->mRow - mRow);
		if (!aZombie->mMindControlled && !aZombie->IsDeadOrDying() && aDiffY <= 1 && aDiffY >= -1 && GetCircleRectOverlap(mX, mY + 20.0f, 120, aZombieRect))
		{
			aHasZombieNearby = true;
			break;
		}
	}

	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (mState == PlantState::STATE_READY)
	{
		if (aHasZombieNearby)
		{
			mState = PlantState::STATE_SCAREDYSHROOM_LOWERING;
			PlayBodyReanim("anim_scared", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 10.0f);
		}
	}
	else if (mState == PlantState::STATE_SCAREDYSHROOM_LOWERING)
	{
		if (aBodyReanim->mLoopCount > 0)
		{
			mState = PlantState::STATE_SCAREDYSHROOM_SCARED;
			PlayBodyReanim("anim_scaredidle", ReanimLoopType::REANIM_LOOP, 10, 0.0f);
		}
	}
	else if (mState == PlantState::STATE_SCAREDYSHROOM_SCARED)
	{
		if (!aHasZombieNearby)
		{
			mState = PlantState::STATE_SCAREDYSHROOM_RAISING;

			float aAnimRate = RandRangeFloat(7.0f, 12.0f);
			PlayBodyReanim("anim_grow", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, aAnimRate);
		}
	}
	else if (mState == PlantState::STATE_SCAREDYSHROOM_RAISING)
	{
		if (aBodyReanim->mLoopCount > 0)
		{
			mState = PlantState::STATE_READY;

			float aAnimRate = RandRangeFloat(10.0f, 15.0f);
			PlayIdleAnim(aAnimRate);
		}
	}

	// [PVZ-MOD] 胆小菇完整恐惧形态：缩起时停止射击并持续掉阳光，站起来后恢复射击
	if (ModConfig::SCAREDY_FEAR_FORM > 0 && IsOnBoard())
	{
		const bool aDucking = (mState == PlantState::STATE_SCAREDYSHROOM_LOWERING ||
			mState == PlantState::STATE_SCAREDYSHROOM_SCARED);
		if (aDucking != mModFearDucking)
		{
			mModFearDucking = aDucking;
			mModFearSunTimer = 0;
			if (aDucking)
			{
				std::fprintf(stderr, "[PVZ-MOD] scaredy-shroom ducked: zombie is near, stops shooting\n");
				if (ModConfig::SCAREDY_FEAR_SUN_INTERVAL > 0)
				{
					mBoard->ModDropSunCoins(mX, mY, 25);
					std::fprintf(stderr, "[PVZ-MOD] scaredy-shroom is scared: dropped 25 sun\n");
				}
			}
			else
			{
				std::fprintf(stderr, "[PVZ-MOD] scaredy-shroom stood up: back to firing\n");
			}
		}
		if (aDucking && ModConfig::SCAREDY_FEAR_SUN_INTERVAL > 0)
		{
			if (++mModFearSunTimer >= ModConfig::SCAREDY_FEAR_SUN_INTERVAL)
			{
				mModFearSunTimer = 0;
				mBoard->ModDropSunCoins(mX, mY, 25);
				std::fprintf(stderr, "[PVZ-MOD] scaredy-shroom is scared: dropped 25 sun\n");
			}
		}
	}

	if (mState != PlantState::STATE_READY)
	{
		mLaunchCounter = mLaunchRate;
	}
}

void Plant::UpdateTorchwood()
{
	Rect aAttackRect = GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);

	for (Projectile* aProjectile : mBoard->mProjectiles)
	{
		if (aProjectile->mDead)
			continue;
		if ((aProjectile->mRow == mRow) &&
			(aProjectile->mProjectileType == ProjectileType::PROJECTILE_PEA || aProjectile->mProjectileType == ProjectileType::PROJECTILE_SNOWPEA))
		{
			Rect aProjectileRect = aProjectile->GetProjectileRect();
			if (GetRectOverlap(aAttackRect, aProjectileRect) >= 10)
			{
				if (aProjectile->mProjectileType == ProjectileType::PROJECTILE_PEA)
				{
					aProjectile->ConvertToFireball(mPlantCol);
				}
				else if (aProjectile->mProjectileType == ProjectileType::PROJECTILE_SNOWPEA)
				{
					aProjectile->ConvertToPea(mPlantCol);
				}
			}
		}
	}
}

void Plant::DoSquashDamage()
{
	int aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
	Rect aAttackRect = GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if ((aZombie->mRow == mRow || aZombie->mZombieType == ZombieType::ZOMBIE_BOSS) && aZombie->EffectedByDamage(aDamageRangeFlags))
		{
			Rect aZombieRect = aZombie->GetZombieRect();
			if (GetRectOverlap(aAttackRect, aZombieRect) > (aZombie->mZombieType == ZombieType::ZOMBIE_FOOTBALL ? -20 : 0))
			{
				aZombie->TakeDamage(1800, 18U);
			}
		}
	}
}

Zombie* Plant::FindSquashTarget()
{
	int aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
	Rect aAttackRect = GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);

	int aClosestRange = 0;
	Zombie* aClosestZombie = nullptr;

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if ((aZombie->mRow == mRow || aZombie->mZombieType == ZombieType::ZOMBIE_BOSS) &&
			aZombie->mHasHead && !aZombie->IsTangleKelpTarget() && aZombie->EffectedByDamage(aDamageRangeFlags))
		{
			Rect aZombieRect = aZombie->GetZombieRect();

			if ((
					aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT && aZombieRect.mX < mX + 20
				) || (
					aZombie->mZombiePhase != ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT &&
					aZombie->mZombiePhase != ZombiePhase::PHASE_POLEVAULTER_IN_VAULT &&
					aZombie->mZombiePhase != ZombiePhase::PHASE_SNORKEL_INTO_POOL &&
					aZombie->mZombiePhase != ZombiePhase::PHASE_DOLPHIN_INTO_POOL &&
					aZombie->mZombiePhase != ZombiePhase::PHASE_DOLPHIN_RIDING &&
					aZombie->mZombiePhase != ZombiePhase::PHASE_DOLPHIN_IN_JUMP &&
					!aZombie->IsBobsledTeamWithSled()
				))
			{
				int aRange = -GetRectOverlap(aAttackRect, aZombieRect);
				if (aRange <= (aZombie->mIsEating ? 110 : 70))
				{
					int aPlantX = aAttackRect.mX;
					if (aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_POST_VAULT || aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT ||
						aZombie->mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL || aZombie->mZombieType == ZombieType::ZOMBIE_IMP ||
						aZombie->mZombieType == ZombieType::ZOMBIE_FOOTBALL || mApp->IsScaryPotterLevel())
					{
						aPlantX = aAttackRect.mX - 60;
					}

					if (aZombie->IsWalkingBackwards() || aZombieRect.mX + aZombieRect.mWidth >= aPlantX)
					{
						if (mBoard->ZombieGetID(aZombie) == mTargetZombieID)
							return aZombie;

						if (aClosestZombie == nullptr || aRange < aClosestRange)
						{
							aClosestZombie = aZombie;
							aClosestRange = aRange;
						}
					}
				}
			}
		}
	}

	return aClosestZombie;
}

void Plant::UpdateSquash()
{
	// [PVZ-MOD] batch 10：放置一段时间没有攻击僵尸 -> 原地掉一张不花阳光的窝瓜卡（砸罐子式可用卡）
	if (ModConfig::SQUASH_IDLE_CARD > 0 && mState == PlantState::STATE_NOTREADY)
	{
		if (FindSquashTarget() == nullptr)
		{
			mModIdleTimer++;
			if (mModIdleTimer >= ModConfig::SQUASH_IDLE_FRAMES)
			{
				Coin* aCard = mBoard->AddCoin(mX, mY, CoinType::COIN_USABLE_SEED_PACKET, COIN_MOTION_FROM_PLANT);
				if (aCard != nullptr)
				{
					aCard->mUsableSeedType = SeedType::SEED_SQUASH;
				}
				std::fprintf(stderr,
					"[PVZ-MOD] squash idled %d frames: dropped a free squash card at (%d, %d)\n",
					ModConfig::SQUASH_IDLE_FRAMES, mX, mY);
				Die();
				return;
			}
		}
		else
		{
			mModIdleTimer = 0;
		}
	}

	[[maybe_unused]] Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);  // unused in Release mode
	PVZP_ASSERT(aBodyReanim);

	if (mState == PlantState::STATE_NOTREADY)
	{
		Zombie* aZombie = FindSquashTarget();
		if (aZombie)
		{
			mTargetZombieID = mBoard->ZombieGetID(aZombie);
			mTargetX = aZombie->ZombieTargetLeadX(0.0f) - mWidth / 2;
			mState = PlantState::STATE_SQUASH_LOOK;
			mStateCountdown = 80;
			PlayBodyReanim(mTargetX < mX ? "anim_lookleft" : "anim_lookright", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 24.0f);
			mApp->PlayFoley(FoleyType::FOLEY_SQUASH_HMM);
		}
	}
	else if (mState == PlantState::STATE_SQUASH_LOOK)
	{
		if (mStateCountdown <= 0)
		{
			PlayBodyReanim("anim_jumpup", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
			mState = PlantState::STATE_SQUASH_PRE_LAUNCH;
			mStateCountdown = 45;
		}
	}
	else if (mState == PlantState::STATE_SQUASH_PRE_LAUNCH)
	{
		if (mStateCountdown <= 0)
		{
			Zombie* aZombie = FindSquashTarget();
			if (aZombie)
			{
				mTargetX = aZombie->ZombieTargetLeadX(30.0f) - mWidth / 2;
			}

			mState = PlantState::STATE_SQUASH_RISING;
			mStateCountdown = 50;
			mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
		}
	}
	else
	{
		int aTargetCol = mBoard->PixelToGridXKeepOnBoard(mTargetX, mY);
		int aDestY = mBoard->GridToPixelY(aTargetCol, mRow) + 8;

		if (mState == PlantState::STATE_SQUASH_RISING)
		{
			mX = PvzpAnimateCurve(50, 20, mStateCountdown, mBoard->GridToPixelX(mPlantCol, mStartRow), mTargetX, PvzpCurves::CURVE_EASE_IN_OUT);
			mY = PvzpAnimateCurve(50, 20, mStateCountdown, mBoard->GridToPixelY(mPlantCol, mStartRow), aDestY - 120, PvzpCurves::CURVE_EASE_IN_OUT);

			if (mStateCountdown == 0)
			{
				PlayBodyReanim("anim_jumpdown", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 60.0f);
				mState = PlantState::STATE_SQUASH_FALLING;
				mStateCountdown = 10;
			}
		}
		else if (mState == PlantState::STATE_SQUASH_FALLING)
		{
			mY = PvzpAnimateCurve(10, 0, mStateCountdown, aDestY - 120, aDestY, PvzpCurves::CURVE_LINEAR);

			if (mStateCountdown == 5)
			{
				DoSquashDamage();
			}

			if (mStateCountdown == 0)
			{
				if (mBoard->IsPoolSquare(aTargetCol, mRow))
				{
					mApp->AddReanimation(mX - 11, mY + 20, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
					mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
					mApp->PlaySample(SOUND_ZOMBIESPLASH);

					mBoard->ModReturnSquashCard();
					Die();
				}
				else
				{
					mState = PlantState::STATE_SQUASH_DONE_FALLING;
					mStateCountdown = 100;

					mBoard->ShakeBoard(1, 4);
					mApp->PlayFoley(FoleyType::FOLEY_THUMP);
					float aOffsetY = mBoard->StageHasRoof() ? 69.0f : 80.0f;
					mApp->AddPvzpParticle(mX + 40, mY + aOffsetY, mRenderOrder + 4, ParticleEffect::PARTICLE_DUST_SQUASH);
				}
			}
		}
		else if (mState == PlantState::STATE_SQUASH_DONE_FALLING)
		{
			if (mStateCountdown == 0)
			{
				mBoard->ModReturnSquashCard();
				Die();
			}
		}
	}
}

void Plant::UpdateDoomShroom()
{
	if (mIsAsleep || mState == PlantState::STATE_DOINGSPECIAL)
		return;

	mState = PlantState::STATE_DOINGSPECIAL;
	mDoSpecialCountdown = 100;

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	PVZP_ASSERT(aBodyReanim);

	aBodyReanim->SetFramesForLayer("anim_explode");
	aBodyReanim->mAnimRate = 23.0f;
	aBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
	aBodyReanim->SetShakeOverride("DoomShroom_head1", 1.0f);
	aBodyReanim->SetShakeOverride("DoomShroom_head2", 2.0f);
	aBodyReanim->SetShakeOverride("DoomShroom_head3", 2.0f);
	mApp->PlayFoley(FoleyType::FOLEY_REVERSE_EXPLOSION);
}

void Plant::UpdateIceShroom()
{
	if (!mIsAsleep && mState != PlantState::STATE_DOINGSPECIAL)
	{
		mState = PlantState::STATE_DOINGSPECIAL;
		mDoSpecialCountdown = 100;
	}
}

void Plant::UpdateBlover()
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (aBodyReanim->mLoopCount > 0 && aBodyReanim->mLoopType != ReanimLoopType::REANIM_LOOP)
	{
		aBodyReanim->SetFramesForLayer("anim_loop");
		aBodyReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
	}
}

void Plant::UpdateFlowerPot()
{
	if (mState == PlantState::STATE_FLOWERPOT_INVULNERABLE && mStateCountdown == 0)
		mState = PlantState::STATE_NOTREADY;
}

void Plant::UpdateLilypad()
{
	if (mState == PlantState::STATE_LILYPAD_INVULNERABLE && mStateCountdown == 0)
		mState = PlantState::STATE_NOTREADY;

	// [PVZ-MOD] 改版：僵尸碰到睡莲立刻同归于尽
	if (ModConfig::LILYPAD_SUICIDE > 0 && IsOnBoard() && !mDead)
	{
		for (Zombie* aZombie : mBoard->mZombies)
		{
			if (aZombie == nullptr || aZombie->mDead || aZombie->IsDeadOrDying())
				continue;
			if (aZombie->mRow != mRow)
				continue;
			if (std::abs(aZombie->mPosX - mX) > ModConfig::LILYPAD_SUICIDE_RANGE)
				continue;

			std::fprintf(stderr, "[PVZ-MOD] lily pad suicide: zombie (row %d) stepped on the pad, both die\n", mRow);
			if (ModConfig::LILYPAD_KELP_ANIM > 0)
			{
				// [PVZ-MOD] 套用缠绕水草的击杀动画：把僵尸拖入水下 + 水花 + 水花粒子 + 落水音效
				aZombie->DragUnder();
				aZombie->PoolSplash(false);

				int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
				Reanimation* aSplashReanim = mApp->AddReanimation(mX - 23, mY + 7, aRenderPosition, ReanimationType::REANIM_SPLASH);
				aSplashReanim->OverrideScale(1.3f, 1.3f);
				mApp->AddPvzpParticle(mX + 31, mY + 64, aRenderPosition, ParticleEffect::PARTICLE_PLANTING_POOL);
				mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);

				aZombie->DieWithLoot();
			}
			else
			{
				aZombie->PoolSplash(false);
				aZombie->TakeDamage(1800, 0U);
			}
			Die();
			return;
		}
	}
}

void Plant::UpdateCoffeeBean()
{
	if (mState == PlantState::STATE_DOINGSPECIAL)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->mLoopCount > 0)
		{
			Die();
		}
	}
}

void Plant::UpdateUmbrella()
{
	if (mState == PlantState::STATE_UMBRELLA_TRIGGERED)
	{
		if (mStateCountdown == 0)
		{
			mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow + 1, 0);
			mState = PlantState::STATE_UMBRELLA_REFLECTING;
		}
	}
	else if (mState == PlantState::STATE_UMBRELLA_REFLECTING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->mLoopCount > 0)
		{
			PlayIdleAnim(0.0f);
			mState = PlantState::STATE_NOTREADY;
			mRenderOrder = CalcRenderOrder();
		}
	}
}

void Plant::InitModCobVisuals()
{
	// [PVZ-MOD] 合并迫击炮：玉米炮只保留车架，基底植物作为「头部」拼在上面。
	if (!mModMerged || !mModCobMortar || mModMergedBase == SeedType::SEED_NONE ||
		mModCobHeadReanimID != ReanimationID::REANIMATIONID_NULL)
	{
		return;
	}

	ReanimationType aBaseReanimType = GetPlantDefinition(mModMergedBase).mReanimationType;
	if (aBaseReanimType == ReanimationType::REANIM_NONE)
		return;

	Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder + 4, aBaseReanimType);
	// 头部由 Plant::Draw 手动绘制；标记为附件，避免 Board 再把它在 (0,0) 画一遍。
	aHeadReanim->mIsAttachment = true;
	aHeadReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
	aHeadReanim->mAnimRate = 12.0f;
	aHeadReanim->OverrideScale(0.75f, 0.75f);
	bool aIsPult = mModMergedBase == SeedType::SEED_CABBAGEPULT ||
		mModMergedBase == SeedType::SEED_KERNELPULT ||
		mModMergedBase == SeedType::SEED_MELONPULT ||
		mModMergedBase == SeedType::SEED_WINTERMELON;
	bool aIsPea = mModMergedBase == SeedType::SEED_PEASHOOTER ||
		mModMergedBase == SeedType::SEED_SNOWPEA ||
		mModMergedBase == SeedType::SEED_REPEATER ||
		mModMergedBase == SeedType::SEED_LEFTPEATER ||
		mModMergedBase == SeedType::SEED_GATLINGPEA;
	aHeadReanim->SetPosition(aIsPult ? -5.0f : 0.0f, -26.0f);
	if (aIsPea && aHeadReanim->TrackExists("anim_head_idle"))
		aHeadReanim->SetFramesForLayer("anim_head_idle");
	else if (aHeadReanim->TrackExists("anim_idle"))
		aHeadReanim->SetFramesForLayer("anim_idle");
	else if (aHeadReanim->TrackExists("anim_head_idle"))
		aHeadReanim->SetFramesForLayer("anim_head_idle");
	mModCobHeadReanimID = mApp->ReanimationGetID(aHeadReanim);

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim)
	{
		// 只留木头车架和轮子，隐藏炮身/玉米/引信/表情。
		aBodyReanim->AssignRenderGroupToPrefix("CobCannon_husk", RENDER_GROUP_HIDDEN);
		aBodyReanim->AssignRenderGroupToPrefix("CobCannon_Cob", RENDER_GROUP_HIDDEN);
		aBodyReanim->AssignRenderGroupToPrefix("CobCannon_cob", RENDER_GROUP_HIDDEN);
		aBodyReanim->AssignRenderGroupToPrefix("CobCannon_fuse", RENDER_GROUP_HIDDEN);
		aBodyReanim->AssignRenderGroupToPrefix("CobCannon_blink", RENDER_GROUP_HIDDEN);
		aBodyReanim->AssignRenderGroupToPrefix("anim_face", RENDER_GROUP_HIDDEN);
		aBodyReanim->mAnimRate = 0.0f;
		aBodyReanim->OverrideScale(0.66f, 0.48f);
		aBodyReanim->SetPosition(-8.0f, 53.0f);
	}

	std::fprintf(stderr, "[PVZ-MOD] cob mortar composite art: base %d reanim %d\n",
		(int)mModMergedBase, (int)aBaseReanimType);
}

void Plant::UpdateModCobVisuals()
{
	if (mModCobHeadReanimID == ReanimationID::REANIMATIONID_NULL)
		return;

	Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mModCobHeadReanimID);
	if (aHeadReanim == nullptr)
		return;

	// 头部是 attachment，EffectSystem 不会自动 Update；这里手动推进动画。
	aHeadReanim->Update();

	bool aIsPea = mModMergedBase == SeedType::SEED_PEASHOOTER ||
		mModMergedBase == SeedType::SEED_SNOWPEA ||
		mModMergedBase == SeedType::SEED_REPEATER ||
		mModMergedBase == SeedType::SEED_LEFTPEATER ||
		mModMergedBase == SeedType::SEED_GATLINGPEA;
	const char* aWantedLayer;
	if (mState == PlantState::STATE_COBCANNON_FIRING)
		aWantedLayer = aIsPea ? "anim_head_shooting" : "anim_shooting";
	else
		aWantedLayer = aIsPea ? "anim_head_idle" : "anim_idle";
	if (!aHeadReanim->TrackExists(aWantedLayer))
	{
		if (mState == PlantState::STATE_COBCANNON_FIRING)
			return;
		aWantedLayer = "anim_head_idle";
	}
	if (!aHeadReanim->TrackExists(aWantedLayer))
		return;

	if (!aHeadReanim->IsAnimPlaying(aWantedLayer))
	{
		aHeadReanim->SetFramesForLayer(aWantedLayer);
		aHeadReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
	}
}

void Plant::UpdateCobCannon()
{
	UpdateModCobVisuals();

	if (mState == PlantState::STATE_COBCANNON_ARMING)
	{
		if (mStateCountdown == 0)
		{
			mState = PlantState::STATE_COBCANNON_LOADING;
			PlayBodyReanim("anim_charge", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
			// 单格迫击炮的装填动画在部分基底/低帧率下可能不增加 mLoopCount，
			// 用固定 90 帧兜底，避免一直卡在 LOADING。
			if (mModCobMortar)
				mStateCountdown = 90;
		}
	}
	else if (mState == PlantState::STATE_COBCANNON_LOADING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->ShouldTriggerTimedEvent(0.5f))
		{
			mApp->PlayFoley(FoleyType::FOLEY_SHOOP);
		}
		if (aBodyReanim->mLoopCount > 0 || (mModCobMortar && mStateCountdown == 0))
		{
			mState = PlantState::STATE_COBCANNON_READY;
			PlayIdleAnim(12.0f);
		}
	}
	else if (mState == PlantState::STATE_COBCANNON_READY)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		ReanimatorTrackInstance* aCobTrack = aBodyReanim->GetTrackInstanceByName("CobCannon_cob");
		aCobTrack->mTrackColor = GetFlashingColor(mBoard->mMainCounter, 75);

		// [PVZ-MOD] 单格迫击炮：就绪后全屏自动索敌，发射后走原来的装填/开火状态机
		if (ModConfig::COBCANNON_MORTAR_AUTO_FIRE > 0 && mModCobMortar)
		{
			Zombie* aTargets[4] = {nullptr, nullptr, nullptr, nullptr};
			int aTargetCount = 0;
			// 正在啃这座炮的僵尸优先，避免它去锁定更左边、但不在啃自己的目标
			PlantID aMyID = (PlantID)mBoard->mPlants.DataArrayGetID(this);
			for (Zombie* aZombie : mBoard->mZombies)
			{
				if (aTargetCount >= 4)
					break;
				if (!aZombie->mDead && aZombie->mIsEating && aZombie->mTargetPlantID == aMyID)
					aTargets[aTargetCount++] = aZombie;
			}
			// 其余目标按全屏最靠左依次补满，最多 4 个
			while (aTargetCount < 4)
			{
				Zombie* aBest = nullptr;
				for (Zombie* aZombie : mBoard->mZombies)
				{
					if (aZombie->mDead || !aZombie->mHasHead || aZombie->mPosX < 0.0f)
						continue;
					bool aAlready = false;
					for (int i = 0; i < aTargetCount; i++)
						aAlready = aAlready || aTargets[i] == aZombie;
					if (aAlready)
						continue;
					if (aBest == nullptr || aZombie->mPosX < aBest->mPosX)
						aBest = aZombie;
				}
				if (aBest == nullptr)
					break;
				aTargets[aTargetCount++] = aBest;
			}
			if (aTargetCount > 0)
			{
				// 榴弹从开火到落地约 2 秒，僵尸向左走约 46px；载荷爆心 = 目标点 - 7，
				// 要让它落到落地时的躯干中心（僵尸 x - 46 + 57 = x + 11），所以行走目标取 +34；
				// 正在啃炮的僵尸是静止的，爆心对到躯干中心（僵尸 x + 57），取 +64。
				for (int i = 0; i < aTargetCount; i++)
				{
					int aTargetX = static_cast<int>(aTargets[i]->mPosX) + (aTargets[i]->mIsEating ? 64 : 34);
					mModCobSalvoX[i] = std::max(LAWN_XMIN,
						std::min(aTargetX, LAWN_XMIN + MAX_GRID_SIZE_X * 80 - 1));
					mModCobSalvoRow[i] = aTargets[i]->mRow;
				}
				mModCobSalvoCount = aTargetCount;
				int aTargetY = mBoard->GridToPixelY(0, aTargets[0]->mRow) + 40;
				CobCannonFire(mModCobSalvoX[0], aTargetY);
				std::fprintf(stderr,
					"[PVZ-MOD] cob cannon mortar auto-fired at zombie row %d x %.0f -> target (%d,%d), salvo %d target(s)\n",
					aTargets[0]->mRow, aTargets[0]->mPosX, mModCobSalvoX[0], aTargetY, aTargetCount);
			}
		}
	}
	else if (mState == PlantState::STATE_COBCANNON_FIRING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->ShouldTriggerTimedEvent(0.48f))
		{
			mApp->PlayFoley(FoleyType::FOLEY_COB_LAUNCH);
		}
	}
}

void Plant::UpdateCactus()
{
	if (mShootingCounter > 0)
		return;

	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (mState == PlantState::STATE_CACTUS_RISING)
	{
		if (aBodyReanim->mLoopCount > 0)
		{
			mState = PlantState::STATE_CACTUS_HIGH;
			PlayBodyReanim("anim_idlehigh", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
			if (mApp->IsIZombieLevel())
			{
				aBodyReanim->mAnimRate = 0;
			}

			mLaunchCounter = 1;
		}
	}
	else if (mState == PlantState::STATE_CACTUS_HIGH)
	{
		if (FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY) == nullptr)
		{
			mState = PlantState::STATE_CACTUS_LOWERING;
			PlayBodyReanim("anim_lower", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, aBodyReanim->mDefinition->mFPS);
		}
	}
	else if (mState == PlantState::STATE_CACTUS_LOWERING)
	{
		if (aBodyReanim->mLoopCount > 0)
		{
			mState = PlantState::STATE_CACTUS_LOW;
			PlayIdleAnim(0.0f);
		}
	}
	else if (FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY))
	{
		mState = PlantState::STATE_CACTUS_RISING;
		PlayBodyReanim("anim_rise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, aBodyReanim->mDefinition->mFPS);
		mApp->PlayFoley(FoleyType::FOLEY_PLANTGROW);
	}
}

void Plant::UpdateChomper()
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (mState == PlantState::STATE_READY)
	{
		if (FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY) != nullptr)
		{
			PlayBodyReanim("anim_bite", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
			mState = PlantState::STATE_CHOMPER_BITING;
			mStateCountdown = 70;
		}
	}
	else if (mState == PlantState::STATE_CHOMPER_BITING)
	{
		if (mStateCountdown == 0)
		{
			mApp->PlayFoley(FoleyType::FOLEY_BIGCHOMP);

			Zombie* aZombie = FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY);
			// [PVZ-MOD] 记录被吃僵尸的防具：有防具 -> 进入消化；无防具（含报纸僵尸）-> 立即恢复
			bool aHadArmor = false;
			int aArmorHp = 0;
			int aArmorType = 0;
			if (aZombie != nullptr && aZombie->mHelmType != HelmType::HELMTYPE_NONE)
			{
				aHadArmor = true;
				aArmorHp = (aZombie->mHelmHealth > 0) ? aZombie->mHelmHealth : 3000;
				aArmorType = static_cast<int>(aZombie->mHelmType);
			}
			bool doBite = false;
			if (aZombie)
			{
				if (aZombie->mZombieType == ZombieType::ZOMBIE_GARGANTUAR || aZombie->mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR ||
					aZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
				{
					doBite = true;
				}
			}
			bool doMiss = false;
			if (aZombie == nullptr)
			{
				doMiss = true;
			}
			else if (!aZombie->IsImmobilizied())
			{
				if (aZombie->IsBouncingPogo() ||
					aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
				{
					doMiss = true;
				}
			}

			if (doBite)
			{
				mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
				aZombie->TakeDamage(40, 0U);
				mState = PlantState::STATE_CHOMPER_BITING_MISSED;
			}
			else if (doMiss)
			{
				mState = PlantState::STATE_CHOMPER_BITING_MISSED;
			}
			else
			{
				aZombie->DieWithLoot();
				if (aHadArmor)
				{
					mModArmorPool += aArmorHp;
					mModArmorTotal += aArmorHp;
					if (mModArmorEatenCount < 8)
					{
						mModArmorEatenTypes[mModArmorEatenCount] = aArmorType;
						++mModArmorEatenCount;
					}
					std::fprintf(stderr, "[PVZ-MOD] chomper bit an armored zombie: armor hp %d, pool %d, total %d/%d\n",
						aArmorHp, mModArmorPool, mModArmorTotal, ModConfig::CHOMPER_ARMOR_HP_LIMIT);
				}
				else
				{
					std::fprintf(stderr, "[PVZ-MOD] chomper bit an unarmored zombie: no digest time\n");
				}
				mState = PlantState::STATE_CHOMPER_BITING_GOT_ONE;
			}
		}
	}
	else if (mState == PlantState::STATE_CHOMPER_BITING_GOT_ONE)
	{
		if (aBodyReanim->mLoopCount > 0)
		{
			PlayBodyReanim("anim_chew", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
			if (mApp->IsIZombieLevel())
			{
				aBodyReanim->mAnimRate = 0;
			}

			// [PVZ-MOD] 累计防具血量达到阈值 -> 撑死，并在原地留下防具堆
			if (ModConfig::CHOMPER_ARMOR_HP_LIMIT > 0 && mModArmorTotal >= ModConfig::CHOMPER_ARMOR_HP_LIMIT)
			{
				int aCol = mPlantCol;
				int aRow = mRow;
				int aCount = mModArmorEatenCount;
				int32_t aTypes[8];
				for (int i = 0; i < 8; i++)
					aTypes[i] = mModArmorEatenTypes[i];
				std::fprintf(stderr, "[PVZ-MOD] chomper ate too much armor (%d hp): dies and leaves an armor pile at (%d, %d)\n",
					mModArmorTotal, aCol, aRow);
				Die();
				if (ModConfig::CHOMPER_ARMOR_PILE > 0)
				{
					Plant* aPile = mBoard->AddPlant(aCol, aRow, SeedType::SEED_POTATOMINE);
					if (aPile != nullptr)
					{
						aPile->mState = PlantState::STATE_NOTREADY;
						aPile->mStateCountdown = 0;
						aPile->mPlantHealth = ModConfig::CHOMPER_PILE_HP;
						aPile->mPlantMaxHealth = ModConfig::CHOMPER_PILE_HP;
						aPile->mModArmorPile = true;
						aPile->mModArmorEatenCount = aCount;
						for (int i = 0; i < 8; i++)
							aPile->mModArmorEatenTypes[i] = aTypes[i];
						std::fprintf(stderr, "[PVZ-MOD] armor pile created: %d armor(s), hp %d, tangle-kelp wrap on top\n",
							aCount, ModConfig::CHOMPER_PILE_HP);
					}
				}
				return;
			}

			if (mModArmorPool <= 0)
			{
				// 无防具：没有消化时间，直接回到待机
				PlayIdleAnim(aBodyReanim->mDefinition->mFPS);
				mState = PlantState::STATE_READY;
				return;
			}

			mState = PlantState::STATE_CHOMPER_DIGESTING;
			mStateCountdown = 4000;

			// [PVZ-MOD] 大嘴花每吞掉一只僵尸掉阳光
			if (ModConfig::CHOMPER_SUN_PER_KILL > 0)
			{
				mBoard->ModDropSunCoins(mX, mY, ModConfig::CHOMPER_SUN_PER_KILL);
			}
		}
	}
	else if (mState == PlantState::STATE_CHOMPER_DIGESTING)
	{
		// [PVZ-MOD] 消化防具：每帧扣防具血量，扣完才吞下
		if (mModArmorPool > 0)
		{
			int aRate = ModConfig::CHOMPER_ARMOR_DIGEST_RATE;
			if (SDL_getenv("PVZ_MOD_TEST_CHOMPER_FAST") != nullptr)
				aRate = 300;
			mModArmorPool -= aRate;
			if (mModArmorPool > 0)
				return;
			mModArmorPool = 0;
			std::fprintf(stderr, "[PVZ-MOD] chomper finished digesting the armor\n");
		}
		PlayBodyReanim("anim_swallow", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
		mState = PlantState::STATE_CHOMPER_SWALLOWING;
	}
	else if ((mState == PlantState::STATE_CHOMPER_SWALLOWING || mState == PlantState::STATE_CHOMPER_BITING_MISSED) && aBodyReanim->mLoopCount > 0)
	{
		PlayIdleAnim(aBodyReanim->mDefinition->mFPS);
		mState = PlantState::STATE_READY;
	}
}

void Plant::DrawArmorPile(Graphics* g)
{
	// [PVZ-MOD] 防具堆：防具按吃下顺序自下而上堆叠（与掉落防具同尺寸），最上面盖缠绕水草藤蔓
	// 注意：Plant::Draw 的 Graphics 已经平移到植物原点，这里用局部坐标绘制
	int aCount = mModArmorEatenCount;
	if (aCount > 8)
		aCount = 8;

	for (int i = 0; i < aCount; i++)
	{
		Image* aImage = (mModArmorEatenTypes[i] == static_cast<int>(HelmType::HELMTYPE_PAIL))
			? IMAGE_REANIM_ZOMBIE_BUCKET1
			: IMAGE_REANIM_ZOMBIE_CONE1;
		int aRowY = 46 - i * 24;
		if (aImage != nullptr)
			g->DrawImageF(aImage, 6.0f, (float)(aRowY - 30));
	}

	if (ModConfig::CHOMPER_PILE_KELP_IMAGE > 0)
	{
		static SharedImageRef sKelpWrapImage;
		static bool sKelpWrapTried = false;
		if (!sKelpWrapTried)
		{
			sKelpWrapTried = true;
			sKelpWrapImage = mApp->GetSharedImage("data/tanglekelp.png");
			if ((Sexy::Image*)sKelpWrapImage == nullptr)
				sKelpWrapImage = mApp->GetSharedImage("images/tanglekelp.png");
			std::fprintf(stderr, "[PVZ-MOD] armor pile kelp image = %p\n", (void*)(Sexy::Image*)sKelpWrapImage);
		}
		if ((Sexy::Image*)sKelpWrapImage != nullptr)
			PvzpDrawImageScaledF(g, sKelpWrapImage, -14.0f, 20.0f, 1.5f, 1.5f);
	}

	g->SetColor(Color(255, 255, 255, 255));
}

MagnetItem* Plant::GetFreeMagnetItem()
{
	if (mSeedType == SeedType::SEED_GOLD_MAGNET)
	{
		for (int i = 0; i < MAX_MAGNET_ITEMS; i++)
		{
			if (mMagnetItems[i].mItemType == MagnetItemType::MAGNET_ITEM_NONE)
			{
				return &mMagnetItems[i];
			}
		}

		return nullptr;
	}

	return &mMagnetItems[0];
}

void Plant::MagnetShroomAttactItem(Zombie* theZombie)
{
	mState = PlantState::STATE_MAGNETSHROOM_SUCKING;
	mStateCountdown = 1500;
	PlayBodyReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
	mApp->PlayFoley(FoleyType::FOLEY_MAGNETSHROOM);

	MagnetItem* aMagnetItem = GetFreeMagnetItem();
	if (theZombie->mHelmType == HelmType::HELMTYPE_PAIL)
	{
		int aDamageIndex = theZombie->GetHelmDamageIndex();

		theZombie->mHelmHealth = 0;
		theZombie->mHelmType = HelmType::HELMTYPE_NONE;
		theZombie->GetTrackPosition("anim_bucket", aMagnetItem->mPosX, aMagnetItem->mPosY);
		theZombie->ReanimShowPrefix("anim_bucket", RENDER_GROUP_HIDDEN);
		theZombie->ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);

		aMagnetItem->mPosX -= IMAGE_REANIM_ZOMBIE_BUCKET1->GetWidth() / 2;
		aMagnetItem->mPosY -= IMAGE_REANIM_ZOMBIE_BUCKET1->GetHeight() / 2;
		aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 25.0f;
		aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f) + 20.0f;
		aMagnetItem->mItemType = static_cast<MagnetItemType>(static_cast<int>(MagnetItemType::MAGNET_ITEM_PAIL_1) + aDamageIndex);
	}
	else if (theZombie->mHelmType == HelmType::HELMTYPE_FOOTBALL)
	{
		int aDamageIndex = theZombie->GetHelmDamageIndex();

		theZombie->mHelmHealth = 0;
		theZombie->mHelmType = HelmType::HELMTYPE_NONE;
		theZombie->GetTrackPosition("zombie_football_helmet", aMagnetItem->mPosX, aMagnetItem->mPosY);
		theZombie->ReanimShowPrefix("zombie_football_helmet", RENDER_GROUP_HIDDEN);
		theZombie->ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);

		aMagnetItem->mPosX += 37.0f;
		aMagnetItem->mPosY -= 60.0f;
		aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 20.0f;
		aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f) + 20.0f;
		aMagnetItem->mItemType = static_cast<MagnetItemType>(static_cast<int>(MagnetItemType::MAGNET_ITEM_FOOTBALL_HELMET_1) + aDamageIndex);
	}
	else if (theZombie->mShieldType == ShieldType::SHIELDTYPE_DOOR)
	{
		int aDamageIndex = theZombie->GetShieldDamageIndex();

		theZombie->DetachShield();
		theZombie->mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
		if (!theZombie->mIsEating)
		{
			PVZP_ASSERT(theZombie->mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL);
			theZombie->StartWalkAnim(0);
		}
		theZombie->GetTrackPosition("anim_screendoor", aMagnetItem->mPosX, aMagnetItem->mPosY);

		aMagnetItem->mPosX -= IMAGE_REANIM_ZOMBIE_SCREENDOOR1->GetWidth() / 2;
		aMagnetItem->mPosY -= IMAGE_REANIM_ZOMBIE_SCREENDOOR1->GetHeight() / 2;
		aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 30.0f;
		aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f);
		aMagnetItem->mItemType = static_cast<MagnetItemType>(static_cast<int>(MagnetItemType::MAGNET_ITEM_DOOR_1) + aDamageIndex);
	}
	else if (theZombie->mShieldType == ShieldType::SHIELDTYPE_LADDER)
	{
		int aDamageIndex = theZombie->GetShieldDamageIndex();

		theZombie->DetachShield();

		aMagnetItem->mPosX = theZombie->mPosX + 31.0f;
		aMagnetItem->mPosY = theZombie->mPosY + 20.0f;
		aMagnetItem->mPosX -= IMAGE_REANIM_ZOMBIE_LADDER_5->GetWidth() / 2;
		aMagnetItem->mPosY -= IMAGE_REANIM_ZOMBIE_LADDER_5->GetHeight() / 2;
		aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 30.0f;
		aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f);
		aMagnetItem->mItemType = static_cast<MagnetItemType>(static_cast<int>(MagnetItemType::MAGNET_ITEM_LADDER_1) + aDamageIndex);
	}
	else if (theZombie->mZombieType == ZombieType::ZOMBIE_POGO)
	{
		theZombie->PogoBreak(16U);
		// ZombieDrawPosition aDrawPos;
		// theZombie->GetDrawPos(aDrawPos);
		theZombie->GetTrackPosition("Zombie_pogo_stick", aMagnetItem->mPosX, aMagnetItem->mPosY);

		aMagnetItem->mPosX += 40.0f - IMAGE_REANIM_ZOMBIE_LADDER_5->GetWidth() / 2;
		aMagnetItem->mPosY += 84.0f - IMAGE_REANIM_ZOMBIE_LADDER_5->GetHeight() / 2;
		aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 30.0f;
		aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f);
		aMagnetItem->mItemType = theZombie->mHasArm ? MagnetItemType::MAGNET_ITEM_POGO_1 : MagnetItemType::MAGNET_ITEM_POGO_3;
	}
	else if (theZombie->mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING)
	{
		theZombie->StopZombieSound();
		theZombie->PickRandomSpeed();
		theZombie->mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
		theZombie->ReanimShowPrefix("Zombie_jackbox_box", RENDER_GROUP_HIDDEN);
		theZombie->ReanimShowPrefix("Zombie_jackbox_handle", RENDER_GROUP_HIDDEN);
		theZombie->GetTrackPosition("Zombie_jackbox_box", aMagnetItem->mPosX, aMagnetItem->mPosY);

		aMagnetItem->mPosX -= IMAGE_REANIM_ZOMBIE_JACKBOX_BOX->GetWidth() / 2;
		aMagnetItem->mPosY -= IMAGE_REANIM_ZOMBIE_JACKBOX_BOX->GetHeight() / 2;
		aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 20.0f;
		aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f) + 15.0f;
		aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_JACK_IN_THE_BOX;
	}
	else if (theZombie->mZombieType == ZombieType::ZOMBIE_DIGGER)
	{
		theZombie->DiggerLoseAxe();
		theZombie->GetTrackPosition("Zombie_digger_pickaxe", aMagnetItem->mPosX, aMagnetItem->mPosY);

		aMagnetItem->mPosX -= IMAGE_REANIM_ZOMBIE_DIGGER_PICKAXE->GetWidth() / 2;
		aMagnetItem->mPosY -= IMAGE_REANIM_ZOMBIE_DIGGER_PICKAXE->GetHeight() / 2;
		aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 45.0f;
		aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f) + 15.0f;
		aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_PICK_AXE;
	}
}

bool Plant::DrawMagnetItemsOnTop()
{
	if (mSeedType == SeedType::SEED_GOLD_MAGNET)
	{
		for (int i = 0; i < MAX_MAGNET_ITEMS; i++)
		{
			if (mMagnetItems[i].mItemType != MagnetItemType::MAGNET_ITEM_NONE)
			{
				return true;
			}
		}

		return false;
	}

	if (mSeedType == SeedType::SEED_MAGNETSHROOM)
	{
		for (int i = 0; i < MAX_MAGNET_ITEMS; i++)
		{
			MagnetItem* aMagnetItem = &mMagnetItems[i];
			if (aMagnetItem->mItemType != MagnetItemType::MAGNET_ITEM_NONE)
			{
				SexyVector2 aVectorToPlant(mX + aMagnetItem->mDestOffsetX - aMagnetItem->mPosX, mY + aMagnetItem->mDestOffsetY - aMagnetItem->mPosY);
				if (aVectorToPlant.Magnitude() > 20.0f)
				{
					return true;
				}
			}
		}

		return false;
	}

	return false;
}

void Plant::UpdateMagnetShroom()
{
	for (int i = 0; i < MAX_MAGNET_ITEMS; i++)
	{
		MagnetItem* aMagnetItem = &mMagnetItems[i];
		if (aMagnetItem->mItemType != MagnetItemType::MAGNET_ITEM_NONE)
		{
			SexyVector2 aVectorToPlant(mX + aMagnetItem->mDestOffsetX - aMagnetItem->mPosX, mY + aMagnetItem->mDestOffsetY - aMagnetItem->mPosY);
			if (aVectorToPlant.Magnitude() > 20.0f)
			{
				aMagnetItem->mPosX += aVectorToPlant.x * 0.05f;
				aMagnetItem->mPosY += aVectorToPlant.y * 0.05f;
			}
		}
	}

	if (mState == PlantState::STATE_MAGNETSHROOM_CHARGING)
	{
		if (mStateCountdown == 0)
		{
			// [PVZ-MOD] 消化完成：按吸到的铁质防具种类给金币
			if (ModConfig::MAGNET_DIGEST_COIN > 0)
			{
				MagnetItemType aItemType = mMagnetItems[0].mItemType;
				int aCoins = 0;
				const char* aItemName = nullptr;
				switch (aItemType)
				{
				case MagnetItemType::MAGNET_ITEM_PAIL_1:
				case MagnetItemType::MAGNET_ITEM_PAIL_2:
				case MagnetItemType::MAGNET_ITEM_PAIL_3:
					aCoins = ModConfig::MAGNET_COIN_SMALL; aItemName = "bucket"; break;
				case MagnetItemType::MAGNET_ITEM_FOOTBALL_HELMET_1:
				case MagnetItemType::MAGNET_ITEM_FOOTBALL_HELMET_2:
				case MagnetItemType::MAGNET_ITEM_FOOTBALL_HELMET_3:
					aCoins = ModConfig::MAGNET_COIN_SMALL; aItemName = "football helmet"; break;
				case MagnetItemType::MAGNET_ITEM_DOOR_1:
				case MagnetItemType::MAGNET_ITEM_DOOR_2:
				case MagnetItemType::MAGNET_ITEM_DOOR_3:
					aCoins = ModConfig::MAGNET_COIN_LARGE; aItemName = "screen door"; break;
				case MagnetItemType::MAGNET_ITEM_LADDER_1:
				case MagnetItemType::MAGNET_ITEM_LADDER_2:
				case MagnetItemType::MAGNET_ITEM_LADDER_3:
				case MagnetItemType::MAGNET_ITEM_LADDER_PLACED:
					aCoins = ModConfig::MAGNET_COIN_LARGE; aItemName = "ladder"; break;
				case MagnetItemType::MAGNET_ITEM_POGO_1:
				case MagnetItemType::MAGNET_ITEM_POGO_2:
				case MagnetItemType::MAGNET_ITEM_POGO_3:
					aCoins = ModConfig::MAGNET_COIN_SMALL; aItemName = "pogo stick"; break;
				case MagnetItemType::MAGNET_ITEM_JACK_IN_THE_BOX:
					aCoins = ModConfig::MAGNET_COIN_SMALL; aItemName = "jack-in-the-box"; break;
				case MagnetItemType::MAGNET_ITEM_PICK_AXE:
					aCoins = ModConfig::MAGNET_COIN_SMALL; aItemName = "pickaxe"; break;
				default:
					break;
				}
				if (aCoins > 0)
				{
					for (int i = 0; i < aCoins; i++)
					{
						mBoard->AddCoin(mX + 6 * i, mY, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_FROM_PLANT);
					}
					std::fprintf(stderr, "[PVZ-MOD] magnet-shroom digested %s -> %d gold coin(s)\n",
						aItemName != nullptr ? aItemName : "metal item", aCoins);
				}
			}

			mState = PlantState::STATE_READY;

			float aAnimRate = RandRangeFloat(10.0f, 15.0f);
			PlayBodyReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 30, aAnimRate);
			if (mApp->IsIZombieLevel())
			{
				Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
				aBodyReanim->mAnimRate = 0.0f;
			}

			mMagnetItems[0].mItemType = MagnetItemType::MAGNET_ITEM_NONE;
		}
	}
	else if (mState == PlantState::STATE_MAGNETSHROOM_SUCKING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
		if (aBodyReanim->mLoopCount > 0)
		{
			PlayBodyReanim("anim_nonactive_idle2", ReanimLoopType::REANIM_LOOP, 20, 2.0f);
			if (mApp->IsIZombieLevel())
			{
				aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
				aBodyReanim->mAnimRate = 0.0f;
			}

			mState = PlantState::STATE_MAGNETSHROOM_CHARGING;
		}
	}
	else
	{
		float aClosestDistance = 0.0f;
		Zombie* aClosestZombie = nullptr;

		for (Zombie* aZombie : mBoard->mZombies)
		{
			if (aZombie->mDead)
				continue;
			int aDiffY = aZombie->mRow - mRow;
			Rect aZombieRect = aZombie->GetZombieRect();

			if (aZombie->mMindControlled)
				continue;

			if (!aZombie->mHasHead)
				continue;

			if (aZombie->mZombieHeight != ZombieHeight::HEIGHT_ZOMBIE_NORMAL || aZombie->mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE)
				continue;

			if (aZombie->IsDeadOrDying())
				continue;

			if (aZombieRect.mX > BOARD_WIDTH || aDiffY > 2 || aDiffY < -2)
				continue;

			if (aZombie->mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
				aZombie->mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED ||
				aZombie->mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING ||
				aZombie->mZombieType == ZombieType::ZOMBIE_POGO)
			{
				if (!aZombie->mHasObject)
					continue;
			}
			else if (!(aZombie->mHelmType == HelmType::HELMTYPE_PAIL ||
				aZombie->mHelmType == HelmType::HELMTYPE_FOOTBALL ||
				aZombie->mShieldType == ShieldType::SHIELDTYPE_DOOR ||
				aZombie->mShieldType == ShieldType::SHIELDTYPE_LADDER ||
				aZombie->mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING))
				continue;

			int aRadius = aZombie->mIsEating ? 320 : 270;
			if (GetCircleRectOverlap(mX, mY + 20, aRadius, aZombieRect))
			{
				float aDistance = Distance2D(mX, mY, aZombieRect.mX, aZombieRect.mY);
				aDistance += abs(aDiffY) * 80.0f;

				if (aClosestZombie == nullptr || aDistance < aClosestDistance)
				{
					aClosestZombie = aZombie;
					aClosestDistance = aDistance;
				}
			}
		}

		if (aClosestZombie)
		{
			MagnetShroomAttactItem(aClosestZombie);
			return;
		}

		float aClosestLadderDist = 0.0f;
		GridItem* aClosestLadder = nullptr;

		for (GridItem* aGridItem : mBoard->mGridItems)
		{
			if (aGridItem->mDead)
				continue;
			if (aGridItem->mGridItemType == GridItemType::GRIDITEM_LADDER)
			{
				int aDiffX = abs(aGridItem->mGridX - mPlantCol);
				int aDiffY = abs(aGridItem->mGridY - mRow);
				int aSquareDistance = std::max(aDiffX, aDiffY);
				if (aSquareDistance <= 2)
				{
					float aDistance = aSquareDistance + aDiffY * 0.05f;
					if (aClosestLadder == nullptr || aDistance < aClosestLadderDist)
					{
						aClosestLadder = aGridItem;
						aClosestLadderDist = aDistance;
					}
				}
			}
		}

		if (aClosestLadder)
		{
			mState = PlantState::STATE_MAGNETSHROOM_SUCKING;
			mStateCountdown = 1500;
			PlayBodyReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
			mApp->PlayFoley(FoleyType::FOLEY_MAGNETSHROOM);

			aClosestLadder->GridItemDie();

			MagnetItem* aMagnetItem = GetFreeMagnetItem();
			aMagnetItem->mPosX = mBoard->GridToPixelX(aClosestLadder->mGridX, aClosestLadder->mGridY) + 40;
			aMagnetItem->mPosY = mBoard->GridToPixelY(aClosestLadder->mGridX, aClosestLadder->mGridY);
			aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 10.0f;
			aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f);
			aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_LADDER_PLACED;
		}
	}
}

Coin* Plant::FindGoldMagnetTarget()
{
	Coin* aClosestCoin = nullptr;
	float aClosestDistance = 0.0f;

	for (Coin* aCoin : mBoard->mCoins)
	{
		if (aCoin->mDead)
			continue;
		if (aCoin->IsMoney() && aCoin->mCoinMotion != CoinMotion::COIN_MOTION_FROM_PRESENT && !aCoin->mIsBeingCollected && aCoin->mCoinAge >= 50)
		{
			float aDistance = Distance2D(mX + mWidth / 2, mY + mHeight / 2, aCoin->mPosX + aCoin->mWidth / 2, aCoin->mPosY + aCoin->mHeight / 2);
			if (aClosestCoin == nullptr || aDistance < aClosestDistance)
			{
				aClosestCoin = aCoin;
				aClosestDistance = aDistance;
			}
		}
	}

	return aClosestCoin;
}

void Plant::GoldMagnetFindTargets()
{
	if (GetFreeMagnetItem() == nullptr)
	{
		PVZP_ASSERT(false);
		return;
	}

	for (;;)
	{
		MagnetItem* aMagnetItem = GetFreeMagnetItem();
		if (aMagnetItem == nullptr)
			break;

		Coin* aCoin = FindGoldMagnetTarget();
		if (aCoin == nullptr)
			break;

		aMagnetItem->mPosX = aCoin->mPosX + 15.0f;
		aMagnetItem->mPosY = aCoin->mPosY + 15.0f;
		aMagnetItem->mDestOffsetX = RandRangeFloat(20.0f, 40.0f);
		aMagnetItem->mDestOffsetY = RandRangeFloat(-20.0f, 0.0f) + 20.0f;

		switch (aCoin->mType)
		{
		case CoinType::COIN_SILVER:     aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_SILVER_COIN;   break;
		case CoinType::COIN_GOLD:       aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_GOLD_COIN;     break;
		case CoinType::COIN_DIAMOND:    aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_DIAMOND;       break;
		default:                        PVZP_ASSERT(false);                                                       return;
		}

		SpawnGoldMagnetProjectile(aCoin->mType, aCoin->mPosX + 15.0f, aCoin->mPosY + 15.0f);
		aCoin->Die();
	}
}

void Plant::SpawnGoldMagnetProjectile(CoinType theCoinType, float theX, float theY)
{
	ProjectileType aType = ProjectileType::PROJECTILE_COBBIG;
	if (theCoinType == CoinType::COIN_SILVER)
	{
		static const ProjectileType aSilver[4] = { ProjectileType::PROJECTILE_BUTTER, ProjectileType::PROJECTILE_MELON, ProjectileType::PROJECTILE_FIREBALL, ProjectileType::PROJECTILE_COBBIG };
		aType = aSilver[Sexy::Rand(4)];
	}
	else if (theCoinType == CoinType::COIN_GOLD)
	{
		static const ProjectileType aGold[3] = { ProjectileType::PROJECTILE_WINTERMELON, ProjectileType::PROJECTILE_FIREBALL, ProjectileType::PROJECTILE_COBBIG };
		aType = aGold[Sexy::Rand(3)];
	}

	Zombie* aTarget = nullptr;
	float aBest = 1.0e9f;
	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead || !aZombie->mHasHead)
			continue;
		float aDist = Distance2D(theX, theY, aZombie->mPosX + 40.0f, aZombie->mPosY + 80.0f);
		if (aDist < aBest)
		{
			aBest = aDist;
			aTarget = aZombie;
		}
	}
	if (aTarget == nullptr)
		return;

	int aRow = mBoard->PixelToGridYKeepOnBoard(static_cast<int>(theX), static_cast<int>(theY));
	Projectile* aProjectile = mBoard->AddProjectile(static_cast<int>(theX), static_cast<int>(theY), mRenderOrder + 5, aRow, aType);
	aProjectile->mMotionType = ProjectileMotion::MOTION_HOMING;
	aProjectile->mModRehome = true;
	aProjectile->mModHomingSpeed = ModConfig::THREEPEATER_HOMING_SPEED;
	aProjectile->mTargetZombieID = mBoard->ZombieGetID(aTarget);
	aProjectile->mDamageRangeFlags = 127;
	std::fprintf(stderr, "[PVZ-MOD] gold magnet dropped projectile %d at (%.0f,%.0f) homing zombie row %d\n", (int)aType, theX, theY, aTarget->mRow);
}

bool Plant::IsAGoldMagnetAboutToSuck()
{
	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (!aPlant->NotOnGround() && aPlant->mSeedType == SeedType::SEED_GOLD_MAGNET && aPlant->mState == PlantState::STATE_MAGNETSHROOM_SUCKING)
		{
			Reanimation* aBodyReanim = mApp->ReanimationGet(aPlant->mBodyReanimID);
			if (aBodyReanim->mAnimTime < 0.5f)
			{
				return true;
			}
		}
	}

	return false;
}

void Plant::UpdateGoldMagnetShroom()
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

	bool aIsSuckingCoin = false;
	for (int i = 0; i < MAX_MAGNET_ITEMS; i++)
	{
		MagnetItem* aMagnetItem = &mMagnetItems[i];
		if (aMagnetItem->mItemType != MagnetItemType::MAGNET_ITEM_NONE)
		{
			SexyVector2 aVectorToPlant(mX + aMagnetItem->mDestOffsetX - aMagnetItem->mPosX, mY + aMagnetItem->mDestOffsetY - aMagnetItem->mPosY);
			float aDistance = aVectorToPlant.Magnitude();
			if (aDistance < 20.0f)
			{
				CoinType aCoinType;
				switch (aMagnetItem->mItemType)
				{
				case MagnetItemType::MAGNET_ITEM_SILVER_COIN:   aCoinType = CoinType::COIN_SILVER;      break;
				case MagnetItemType::MAGNET_ITEM_GOLD_COIN:     aCoinType = CoinType::COIN_GOLD;        break;
				case MagnetItemType::MAGNET_ITEM_DIAMOND:       aCoinType = CoinType::COIN_DIAMOND;     break;
				default:                                        PVZP_ASSERT(false);                           return;
				}

				int aValue = Coin::GetCoinValue(aCoinType);
				mApp->mPlayerInfo->AddCoins(aValue);
				mBoard->mCoinsCollected += aValue;
				mApp->PlayFoley(FoleyType::FOLEY_COIN);

				aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_NONE;
			}
			else
			{
				float aSpeed = PvzpAnimateCurveFloatTime(30.0f, 0.0f, aDistance, 0.02f, 0.05f, PvzpCurves::CURVE_LINEAR);
				aMagnetItem->mPosX += aVectorToPlant.x * aSpeed;
				aMagnetItem->mPosY += aVectorToPlant.y * aSpeed;

				aIsSuckingCoin = true;
			}
		}
	}

	if (mState == PlantState::STATE_MAGNETSHROOM_CHARGING)
	{
		if (mStateCountdown == 0)
		{
			mState = PlantState::STATE_READY;
		}
	}
	else if (mState == PlantState::STATE_MAGNETSHROOM_SUCKING)
	{
		if (aBodyReanim->ShouldTriggerTimedEvent(0.4f))
		{
			mApp->PlayFoley(FoleyType::FOLEY_MAGNETSHROOM);
			GoldMagnetFindTargets();
		}

		if (aBodyReanim->mLoopCount > 0 && !aIsSuckingCoin)
		{
			PlayIdleAnim(14.0f);
			mState = PlantState::STATE_MAGNETSHROOM_CHARGING;
			mStateCountdown = RandRangeInt(200, 300);
		}
	}
	else if (!IsAGoldMagnetAboutToSuck() && Sexy::Rand(50) == 0 && FindGoldMagnetTarget())
	{
		mBoard->ShowCoinBank();
		mState = PlantState::STATE_MAGNETSHROOM_SUCKING;
		PlayBodyReanim("anim_attract", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
	}
}

void Plant::RemoveEffects()
{
	mApp->RemoveParticle(mParticleID);
	mApp->RemoveReanimation(mBodyReanimID);
	mApp->RemoveReanimation(mHeadReanimID);
	mApp->RemoveReanimation(mHeadReanimID2);
	mApp->RemoveReanimation(mHeadReanimID3);
	mApp->RemoveReanimation(mModCobHeadReanimID);
	mApp->RemoveReanimation(mLightReanimID);
	mApp->RemoveReanimation(mBlinkReanimID);
	mApp->RemoveReanimation(mSleepingReanimID);
}

void Plant::Squish()
{
	if (NotOnGround())
		return;

	if (!mIsAsleep)
	{
		if (mSeedType == SeedType::SEED_CHERRYBOMB || mSeedType == SeedType::SEED_JALAPENO ||
			mSeedType == SeedType::SEED_DOOMSHROOM || mSeedType == SeedType::SEED_ICESHROOM)
		{
			DoSpecial();
			return;
		}
		else if (mSeedType == SeedType::SEED_POTATOMINE && mState != PlantState::STATE_NOTREADY)
		{
			DoSpecial();
			return;
		}
	}

	if (mSeedType == SeedType::SEED_SQUASH && mState != PlantState::STATE_NOTREADY)
		return;

	mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mRow, 8);
	mSquished = true;
	mDisappearCountdown = 500;
	mApp->PlayFoley(FoleyType::FOLEY_SQUISH);
	RemoveEffects();

	GridItem* aLadder = mBoard->GetLadderAt(mPlantCol, mRow);
	if (aLadder)
	{
		aLadder->GridItemDie();
	}

	if (mApp->IsIZombieLevel())
	{
		mBoard->mChallenge->IZombiePlantDropRemainingSun(this);
	}
}

void Plant::UpdateBowling()
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim && aBodyReanim->TrackExists("_ground"))
	{
		float aSpeed = aBodyReanim->GetTrackVelocity("_ground");
		if (mSeedType == SeedType::SEED_GIANT_WALLNUT)
		{
			aSpeed *= 2;
		}

		mX -= aSpeed;
		if (mX > 800)
			Die();
	}

	if (mState == PlantState::STATE_BOWLING_UP)
	{
		mY -= 2;
	}
	else if (mState == PlantState::STATE_BOWLING_DOWN)
	{
		mY += 2;
	}
	int aDistToGrid = mBoard->GridToPixelY(0, mRow) - mY;
	if (aDistToGrid < -2 || aDistToGrid > 2)
		return;

	PlantState aNewState = mState;
	if (mState == PlantState::STATE_BOWLING_UP && mRow <= 0)
	{
		aNewState = PlantState::STATE_BOWLING_DOWN;
	}
	else if (mState == PlantState::STATE_BOWLING_DOWN && mRow >= 4)
	{
		aNewState = PlantState::STATE_BOWLING_UP;
	}

	Zombie* aZombie = FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY);
	if (aZombie)
	{
		int aPosX = mX + mWidth / 2;
		int aPosY = mY + mHeight / 2;

		if (mSeedType == SeedType::SEED_EXPLODE_O_NUT)
		{
			mApp->PlayFoley(FoleyType::FOLEY_CHERRYBOMB);
			mApp->PlaySample(SOUND_BOWLINGIMPACT2);

			int aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY) | 32U;
			mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, 90, 1, true, aDamageRangeFlags);
			mApp->AddPvzpParticle(aPosX, aPosY, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_POWIE);
			mBoard->ShakeBoard(3, -4);

			Die();

			return;
		}

		mApp->PlayFoley(FoleyType::FOLEY_BOWLINGIMPACT);
		mBoard->ShakeBoard(1, -2);

		if (mSeedType == SeedType::SEED_GIANT_WALLNUT)
		{
			aZombie->TakeDamage(1800, 0U);
		}
		else if (aZombie->mShieldType == ShieldType::SHIELDTYPE_DOOR && mState != PlantState::STATE_NOTREADY)
		{
			aZombie->TakeDamage(1800, 0U);
		}
		else if (aZombie->mShieldType != ShieldType::SHIELDTYPE_NONE)
		{
			aZombie->TakeShieldDamage(400, 0U);
		}
		else if (aZombie->mHelmType != HelmType::HELMTYPE_NONE)
		{
			if (aZombie->mHelmType == HelmType::HELMTYPE_PAIL)
			{
				mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
			}
			else if (aZombie->mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE)
			{
				mApp->PlayFoley(FoleyType::FOLEY_PLASTIC_HIT);
			}

			aZombie->TakeHelmDamage(900, 0U);
		}
		else
		{
			aZombie->TakeDamage(1800, 0U);
		}

		if ((!mApp->IsFirstTimeAdventureMode() || mApp->mPlayerInfo->GetLevel() > 10) && mSeedType == SeedType::SEED_WALLNUT)
		{
			mLaunchCounter++;
			if (mLaunchCounter == 2)
			{
				mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
				mBoard->AddCoin(aPosX, aPosY, CoinType::COIN_SILVER, CoinMotion::COIN_MOTION_COIN);
			}
			else if (mLaunchCounter == 3)
			{
				mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
				mBoard->AddCoin(aPosX - 5.0f, aPosY, CoinType::COIN_SILVER, CoinMotion::COIN_MOTION_COIN);
				mBoard->AddCoin(aPosX + 5.0f, aPosY, CoinType::COIN_SILVER, CoinMotion::COIN_MOTION_COIN);
			}
			else if (mLaunchCounter == 4)
			{
				mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
				mBoard->AddCoin(aPosX - 10.0f, aPosY, CoinType::COIN_SILVER, CoinMotion::COIN_MOTION_COIN);
				mBoard->AddCoin(aPosX, aPosY, CoinType::COIN_SILVER, CoinMotion::COIN_MOTION_COIN);
				mBoard->AddCoin(aPosX + 10.0f, aPosY, CoinType::COIN_SILVER, CoinMotion::COIN_MOTION_COIN);
			}
			else if (mLaunchCounter >= 5)
			{
				mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
				mBoard->AddCoin(aPosX, aPosY, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_COIN);
				ReportAchievement::GiveAchievement(mApp, RollSomeHeads, true);
			}
		}

		if (mSeedType != SeedType::SEED_GIANT_WALLNUT)
		{
			if (mRow == 4 || mState == PlantState::STATE_BOWLING_DOWN)
			{
				aNewState = PlantState::STATE_BOWLING_UP;
			}
			else if (mRow == 0 || mState == PlantState::STATE_BOWLING_UP)
			{
				aNewState = PlantState::STATE_BOWLING_DOWN;
			}
			else
			{
				aNewState = Sexy::Rand(2) ? PlantState::STATE_BOWLING_UP : PlantState::STATE_BOWLING_DOWN;
			}
		}
	}

	if (aNewState == PlantState::STATE_BOWLING_UP)
	{
		mRow--;
		mState = PlantState::STATE_BOWLING_UP;
		mRenderOrder = CalcRenderOrder();
	}
	else if (aNewState == PlantState::STATE_BOWLING_DOWN)
	{
		mState = PlantState::STATE_BOWLING_DOWN;
		mRenderOrder = CalcRenderOrder();
		mRow++;
	}
}

void Plant::UpdateAbilities()
{
	// [PVZ-MOD] sun-shroom planted on another plant gives sun immediately and disappears
	if (mSeedType == SeedType::SEED_SUNSHROOM && mModOverlapPlanted && ModConfig::SUNSHROOM_SUN_ON_PLANT > 0 &&
		mApp->mGameScene == GameScenes::SCENE_PLAYING && mApp->mGameMode != GameMode::GAMEMODE_INTRO)
	{
		mBoard->ModDropSunCoins(mX, mY, ModConfig::SUNSHROOM_SUN_ON_PLANT);
		std::fprintf(stderr, "[PVZ-MOD] sun-shroom stacked on another plant: gave %d sun and disappeared\n",
			ModConfig::SUNSHROOM_SUN_ON_PLANT);
		Die();
		return;
	}
	if (mSeedType == SeedType::SEED_SUNSHROOM && IsOnBoard() && mApp->mGameScene == GameScenes::SCENE_PLAYING)
	{
		if (++mModGrowTimer >= ModConfig::SUNSHROOM_GROW_FRAMES && !mModGrown)
		{
			mModGrown = true;
			std::fprintf(stderr, "[PVZ-MOD] sun-shroom grew up\n");
			// [PVZ-MOD] swap the sprite to the vanilla big form (anim_grow -> anim_bigidle)
			if (ModConfig::SUNSHROOM_VANILLA_GROW > 0 && mState == PlantState::STATE_SUNSHROOM_SMALL)
			{
				SetSleeping(false);   // [PVZ-MOD] day levels keep it asleep, which skips UpdateSunShroom
				mStateCountdown = 0;
			}
		}
		if (mModGrown && mModGrowTimer >= ModConfig::SUNSHROOM_GROW_FRAMES + 300)
		{
			for (int i = 0; i < ModConfig::SUNSHROOM_GROWN_SUN_COUNT; i++)
				mBoard->ModDropSunCoins(mX + 10 * i, mY, 50);
			std::fprintf(stderr, "[PVZ-MOD] grown sun-shroom gave %d big sun(s) and disappeared\n",
				ModConfig::SUNSHROOM_GROWN_SUN_COUNT);
			Die();
			return;
		}
	}
	// [PVZ-MOD] puff-shroom grows into a big burst shooter after a while
	if (mSeedType == SeedType::SEED_PUFFSHROOM && !mModGrown && IsOnBoard() &&
		mApp->mGameScene == GameScenes::SCENE_PLAYING)
	{
		if (++mModGrowTimer >= ModConfig::PUFFSHROOM_GROW_FRAMES)
		{
			mModGrown = true;
			std::fprintf(stderr, "[PVZ-MOD] puff-shroom grew up: burst = %d, visual scale -> %.2f\n",
				ModConfig::PUFFSHROOM_GROWN_BURST, ModConfig::PUFFSHROOM_GROWN_SCALE);
		}
	}
	// [PVZ-MOD] marigold: when planted, strip every dropped armor on the board and pay coins
	if (mSeedType == SeedType::SEED_MARIGOLD && ModConfig::MARIGOLD_STRIP_ARMOR > 0 &&
		!mModMarigoldDone && IsOnBoard() && mApp->mGameScene == GameScenes::SCENE_PLAYING)
	{
		mModMarigoldDone = true;
		int aTotalHealth = 0;
		int aConeCount = 0;
		int aBucketCount = 0;
		for (GridItem* aItem : mBoard->mGridItems)
		{
			if (aItem == nullptr)
				continue;
			if (aItem->mGridItemType == GridItemType::GRIDITEM_DROPPED_CONE)
				++aConeCount;
			else if (aItem->mGridItemType == GridItemType::GRIDITEM_DROPPED_BUCKET)
				++aBucketCount;
			else
				continue;
			aTotalHealth += aItem->mGridItemCounter;
			aItem->GridItemDie();
		}
		int aArmorCount = aConeCount + aBucketCount;
		// [PVZ-MOD] 血量折算 + 种类加权（铁桶比路障值钱）
		int aGold = aTotalHealth / 500 + aConeCount * 1 + aBucketCount * 2;
		if (aGold > 30)
			aGold = 30;
		for (int i = 0; i < aGold; i++)
			mBoard->AddCoin(mX + 6 * i, mY, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_FROM_PLANT);
		std::fprintf(stderr, "[PVZ-MOD] marigold stripped %d armor(s) (%d hp: cone %d, bucket %d) -> %d gold coin(s)\n",
			aArmorCount, aTotalHealth, aConeCount, aBucketCount, aGold);
	}
	// [PVZ-MOD] 磁力菇：吸铁质防具走原版机制（含铁桶/橄榄球头盔/铁门/梯子/夹子/镐/弹簧高跷），
	// 消化完成时在 UpdateMagnetShroom() 里给金币，这里不再另做旁路吸头盔。
	// [PVZ-MOD] 地刺 / 地刺王：对站在同一格上的地面防具持续造成伤害
	if ((mSeedType == SeedType::SEED_SPIKEWEED || mSeedType == SeedType::SEED_SPIKEROCK) &&
		ModConfig::SPIKEWEED_ARMOR_DAMAGE > 0 && IsOnBoard() && mApp->mGameScene == GameScenes::SCENE_PLAYING)
	{
		if (++mModRegenCounter >= 30)
		{
			mModRegenCounter = 0;
			GridItem* aArmor = mBoard->ModFindDroppedArmorAt(mRow, static_cast<float>(mX), 55.0f);
			if (aArmor != nullptr)
			{
				mBoard->ModDamageDroppedArmor(aArmor, ModConfig::SPIKEWEED_ARMOR_DAMAGE);
			}
		}
	}

	// [PVZ-MOD] 路灯花：种下时卸掉全屏僵尸的防具，并冻结它们
	if (mSeedType == SeedType::SEED_PLANTERN && !mModLanternDone && IsOnBoard() &&
		mApp->mGameScene == GameScenes::SCENE_PLAYING)
	{
		mModLanternDone = true;
		int aStripped = 0;
		for (Zombie* aZombie : mBoard->mZombies)
		{
			if (aZombie == nullptr || aZombie->mDead)
				continue;
			if (aZombie->mHelmType != HelmType::HELMTYPE_NONE)
			{
				mBoard->ModDropHelm(aZombie);
				aZombie->DropHelm(9U);
				++aStripped;
			}
			aZombie->HitIceTrap();
		}
		std::fprintf(stderr, "[PVZ-MOD] plantern stripped %d armor(s) and froze all zombies\n", aStripped);
	}

	if (!IsInPlay())
		return;

	if (mState == PlantState::STATE_DOINGSPECIAL || mSquished)
	{
		mDisappearCountdown--;
		if (mDisappearCountdown < 0)
		{
			Die();
			return;
		}
	}

	if (mWakeUpCounter > 0)
	{
		mWakeUpCounter--;
		if (mWakeUpCounter == 60)
		{
			mApp->PlayFoley(FoleyType::FOLEY_WAKEUP);
		}
		if (mWakeUpCounter == 0)
		{
			SetSleeping(false);
		}
	}

	if (mIsAsleep || mSquished || mOnBungeeState != PlantOnBungeeState::NOT_ON_BUNGEE)
		return;

	UpdateShooting();

	if (mStateCountdown > 0)
		mStateCountdown--;

	if (mApp->IsWallnutBowlingLevel())
	{
		UpdateBowling();
		return;
	}

	if (mSeedType == SeedType::SEED_SQUASH)                                                     UpdateSquash();
	else if (mSeedType == SeedType::SEED_DOOMSHROOM)                                            UpdateDoomShroom();
	else if (mSeedType == SeedType::SEED_ICESHROOM)                                             UpdateIceShroom();
	else if (mSeedType == SeedType::SEED_CHOMPER)                                               UpdateChomper();
	else if (mSeedType == SeedType::SEED_BLOVER)                                                UpdateBlover();
	else if (mSeedType == SeedType::SEED_FLOWERPOT)                                             UpdateFlowerPot();
	else if (mSeedType == SeedType::SEED_LILYPAD)                                               UpdateLilypad();
	else if (mSeedType == SeedType::SEED_IMITATER)                                              UpdateImitater();
	else if (mSeedType == SeedType::SEED_INSTANT_COFFEE)                                        UpdateCoffeeBean();
	else if (mSeedType == SeedType::SEED_UMBRELLA)                                              UpdateUmbrella();
	else if (mSeedType == SeedType::SEED_COBCANNON)                                             UpdateCobCannon();
	else if (mSeedType == SeedType::SEED_CACTUS)                                                UpdateCactus();
	else if (mSeedType == SeedType::SEED_MAGNETSHROOM)                                          UpdateMagnetShroom();
	else if (mSeedType == SeedType::SEED_GOLD_MAGNET)                                           UpdateGoldMagnetShroom();
	else if (mSeedType == SeedType::SEED_SUNSHROOM)                                             UpdateSunShroom();
	else if (MakesSun() || mSeedType == SeedType::SEED_MARIGOLD)                                UpdateProductionPlant();
	else if (mSeedType == SeedType::SEED_GRAVEBUSTER)                                           UpdateGraveBuster();
	else if (mSeedType == SeedType::SEED_TORCHWOOD)                                             UpdateTorchwood();
	else if (mSeedType == SeedType::SEED_POTATOMINE)                                            UpdatePotato();
	else if (mSeedType == SeedType::SEED_SPIKEWEED || mSeedType == SeedType::SEED_SPIKEROCK)    UpdateSpikeweed();
	else if (mSeedType == SeedType::SEED_TANGLEKELP)                                            UpdateTanglekelp();
	else if (mSeedType == SeedType::SEED_SCAREDYSHROOM)                                         UpdateScaredyShroom();

	if (mSubclass == PlantSubClass::SUBCLASS_SHOOTER)
	{
		UpdateShooter();
	}
	if (mDoSpecialCountdown > 0)
	{
		mDoSpecialCountdown--;
		if (mDoSpecialCountdown == 0)
		{
			DoSpecial();
		}
	}
}

bool Plant::IsPartOfUpgradableTo(SeedType theUpgradedType)
{
	if (theUpgradedType == SeedType::SEED_COBCANNON && mSeedType == SeedType::SEED_KERNELPULT)
	{
		return mBoard->IsValidCobCannonSpot(mPlantCol, mRow) || mBoard->IsValidCobCannonSpot(mPlantCol - 1, mRow);
	}

	return IsUpgradableTo(theUpgradedType);
}

bool Plant::IsUpgradableTo(SeedType theUpgradedType)
{
	// [PVZ-MOD] 双发射手可以把任意豌豆类射手当基底合并（基底消失，双发继承其弹型）。
	if (theUpgradedType == SeedType::SEED_REPEATER && ModConfig::REPEATER_PRECISE > 0)
	{
		if (mSeedType == SeedType::SEED_PEASHOOTER || mSeedType == SeedType::SEED_SNOWPEA ||
			mSeedType == SeedType::SEED_THREEPEATER || mSeedType == SeedType::SEED_SPLITPEA ||
			mSeedType == SeedType::SEED_LEFTPEATER)
		{
			return true;
		}
	}

	// [PVZ-MOD] 紫卡合并：把可合并的基底范围放宽到 部分蘑菇类 / 豌豆类 / 投手类
	if (ModConfig::PURPLE_CARD_MERGE > 0)
	{
		bool aBase = mSeedType == SeedType::SEED_PEASHOOTER || mSeedType == SeedType::SEED_SNOWPEA
			|| mSeedType == SeedType::SEED_REPEATER || mSeedType == SeedType::SEED_LEFTPEATER
			|| mSeedType == SeedType::SEED_THREEPEATER || mSeedType == SeedType::SEED_SPLITPEA
			|| mSeedType == SeedType::SEED_PUFFSHROOM || mSeedType == SeedType::SEED_FUMESHROOM
			|| mSeedType == SeedType::SEED_SCAREDYSHROOM || mSeedType == SeedType::SEED_SEASHROOM
			|| mSeedType == SeedType::SEED_CABBAGEPULT || mSeedType == SeedType::SEED_KERNELPULT
			|| mSeedType == SeedType::SEED_MELONPULT;
		bool aPurple = theUpgradedType == SeedType::SEED_GATLINGPEA
			|| theUpgradedType == SeedType::SEED_GLOOMSHROOM
			|| theUpgradedType == SeedType::SEED_CATTAIL
			|| theUpgradedType == SeedType::SEED_COBCANNON;
		if (aBase && aPurple)
			return true;   // IsUpgradableTo_PurpleBase
	}

	if (theUpgradedType == SeedType::SEED_GATLINGPEA && mSeedType == SeedType::SEED_REPEATER)
	{
		return true;
	}
	if (theUpgradedType == SeedType::SEED_WINTERMELON && mSeedType == SeedType::SEED_MELONPULT)
	{
		return true;
	}
	if (theUpgradedType == SeedType::SEED_TWINSUNFLOWER && mSeedType == SeedType::SEED_SUNFLOWER)
	{
		return true;
	}
	if (theUpgradedType == SeedType::SEED_SPIKEROCK && mSeedType == SeedType::SEED_SPIKEWEED)
	{
		return true;
	}
	if (theUpgradedType == SeedType::SEED_COBCANNON && mSeedType == SeedType::SEED_KERNELPULT)
	{
		return mBoard->IsValidCobCannonSpot(mPlantCol, mRow);
	}
	if (theUpgradedType == SeedType::SEED_GOLD_MAGNET && mSeedType == SeedType::SEED_MAGNETSHROOM)
	{
		return true;
	}
	if (theUpgradedType == SeedType::SEED_GLOOMSHROOM && mSeedType == SeedType::SEED_FUMESHROOM)
	{
		return true;
	}
	if (theUpgradedType == SeedType::SEED_CATTAIL && mSeedType == SeedType::SEED_LILYPAD)
	{
		Plant* aPlant = mBoard->GetTopPlantAt(mPlantCol, mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
		return aPlant == nullptr || aPlant->mSeedType != SeedType::SEED_CATTAIL;
	}
	return false;
}

void Plant::UpdateReanimColor()
{
	if (!IsOnBoard())
		return;

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	SeedType aSeedType = mBoard->GetSeedTypeInCursor();
	Color aColorOverride;

	bool isOnGlove = false;
	if (mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE)
	{
		Plant* aPlant = mBoard->mPlants.DataArrayTryToGet(static_cast<unsigned int>(mBoard->mCursorObject->mGlovePlantID));
		if (aPlant && aPlant->mPlantCol == mPlantCol && aPlant->mRow == mRow)
		{
			isOnGlove = true;
		}
	}

	if (isOnGlove)
	{
		aColorOverride = Color(128, 128, 128);
	}
	else if (IsPartOfUpgradableTo(aSeedType) && mBoard->CanPlantAt(mPlantCol, mRow, aSeedType) == PLANTING_OK)
	{
		aColorOverride = GetFlashingColor(mBoard->mMainCounter, 90);
	}
	else if (aSeedType == SeedType::SEED_COBCANNON && mSeedType == SeedType::SEED_KERNELPULT && mBoard->CanPlantAt(mPlantCol - 1, mRow, aSeedType) == PLANTING_OK)
	{
		aColorOverride = GetFlashingColor(mBoard->mMainCounter, 90);
	}
	else if (mSeedType == SeedType::SEED_EXPLODE_O_NUT)
	{
		aColorOverride = Color(255, 64, 64);
	}
	else
	{
		aColorOverride = Color(255, 255, 255);
	}

	aBodyReanim->mColorOverride = aColorOverride;

	if (mHighlighted)
	{
		aBodyReanim->mExtraAdditiveColor = Color(255, 255, 255, 196);
		aBodyReanim->mEnableExtraAdditiveDraw = true;
		if (mImitaterType == SeedType::SEED_IMITATER)
		{
			aBodyReanim->mExtraAdditiveColor = Color(255, 255, 255, 92);
		}
	}
	else if (mBeghouledFlashCountdown > 0)
	{
		int anAlpha = PvzpAnimateCurve(50, 0, mBeghouledFlashCountdown % 50, 1, 128, PvzpCurves::CURVE_BOUNCE);
		aBodyReanim->mExtraAdditiveColor = Color(255, 255, 255, anAlpha);
		aBodyReanim->mEnableExtraAdditiveDraw = true;
	}
	else if (mEatenFlashCountdown > 0)
	{
		int aGrayness = std::clamp(mEatenFlashCountdown * 3, 0, mImitaterType == SeedType::SEED_IMITATER ? 128 : 255);
		aBodyReanim->mExtraAdditiveColor = Color(aGrayness, aGrayness, aGrayness);
		aBodyReanim->mEnableExtraAdditiveDraw = true;
	}
	else
	{
		aBodyReanim->mEnableExtraAdditiveDraw = false;
	}

	if (mBeghouledFlashCountdown > 0)
	{
		int anAlpha = PvzpAnimateCurve(50, 0, mBeghouledFlashCountdown % 50, 1, 128, PvzpCurves::CURVE_BOUNCE);
		aBodyReanim->mExtraOverlayColor = Color(255, 255, 255, anAlpha);
		aBodyReanim->mEnableExtraOverlayDraw = true;
	}
	else
	{
		aBodyReanim->mEnableExtraOverlayDraw = false;
	}

	aBodyReanim->PropogateColorToAttachments();
}

bool Plant::IsOnBoard()
{
	if (!mIsOnBoard)
		return false;

	PVZP_ASSERT(mBoard);
	return true;
}

bool Plant::IsInPlay()
{
	return IsOnBoard() && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM;
}

void Plant::UpdateReanim()
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	UpdateReanimColor();

	float aOffsetX = mShakeOffsetX;
	float aOffsetY = PlantDrawHeightOffset(mBoard, this, mSeedType, mPlantCol, mRow);
	float aScaleX = 1.0f, aScaleY = 1.0f;
	if ((mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BIG_TIME) &&
		(mSeedType == SeedType::SEED_WALLNUT || mSeedType == SeedType::SEED_SUNFLOWER || mSeedType == SeedType::SEED_MARIGOLD))
	{
		aScaleX = 1.5f;
		aScaleY = 1.5f;
		aOffsetX -= 20.0f;
		aOffsetY -= 40.0f;
	}
	if (mSeedType == SeedType::SEED_GIANT_WALLNUT)
	{
		aScaleX = 2.0f;
		aScaleY = 2.0f;
		aOffsetX -= 76.0f;
		aOffsetY -= 64.0f;
	}
	if (mSeedType == SeedType::SEED_INSTANT_COFFEE)
	{
		aScaleX = 0.8f;
		aScaleY = 0.8f;
		aOffsetX += 12.0f;
		aOffsetY += 10.0f;
	}
	if (mSeedType == SeedType::SEED_POTATOMINE)
	{
		aScaleX = 0.8f;
		aScaleY = 0.8f;
		aOffsetX += 12.0f;
		aOffsetY += 12.0f;
	}
	if (mState == PlantState::STATE_GRAVEBUSTER_EATING)
	{
		aOffsetY += PvzpAnimateCurveFloat(400, 0, mStateCountdown, 0.0f, 30.0f, PvzpCurves::CURVE_LINEAR);
	}
	if (mWakeUpCounter > 0)
	{
		float aScaleFactor = PvzpAnimateCurveFloat(70, 0, mWakeUpCounter, 1.0f, 0.8f, PvzpCurves::CURVE_EASE_SIN_WAVE);
		aScaleY *= aScaleFactor;
		aOffsetY += 80.0f - 80.0f * aScaleFactor;
	}
	// [PVZ-MOD] puff-shroom grows up: vanilla has no big art, so scale the body reanim instead
	if (mSeedType == SeedType::SEED_PUFFSHROOM && mModGrown && ModConfig::PUFFSHROOM_GROWN_SCALE > 1.0f)
	{
		aScaleX *= ModConfig::PUFFSHROOM_GROWN_SCALE;
		aScaleY *= ModConfig::PUFFSHROOM_GROWN_SCALE;
	}

	aBodyReanim->Update();

	if (mSeedType == SeedType::SEED_LEFTPEATER)
	{
		aOffsetX += 80.0f * aScaleX;
		aScaleX *= -1.0f;
	}

	if (mPottedPlantIndex != -1)
	{
		PottedPlant* aPottedPlant = &mApp->mPlayerInfo->mPottedPlant[mPottedPlantIndex];

		if (aPottedPlant->mFacing == PottedPlant::FacingDirection::FACING_LEFT)
		{
			aOffsetX += 80.0f * aScaleX;
			aScaleX *= -1.0f;
		}

		float aOffsetXStart, aOffsetXEnd;
		float aOffsetYStart, aOffsetYEnd;
		float aScaleStart, aScaleEnd;
		if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL)
		{
			aOffsetXStart = 20.0f;
			aOffsetXEnd = 20.0f;
			aOffsetYStart = 40.0f;
			aOffsetYEnd = 40.0f;
			aScaleStart = 0.5f;
			aScaleEnd = 0.5f;
		}
		else if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM)
		{
			aOffsetXStart = 20.0f;
			aOffsetXEnd = 10.0f;
			aOffsetYStart = 40.0f;
			aOffsetYEnd = 20.0f;
			aScaleStart = 0.5f;
			aScaleEnd = 0.75f;
		}
		else
		{
			aOffsetXStart = 10.0f;
			aOffsetXEnd = 0.0f;
			aOffsetYStart = 20.0f;
			aOffsetYEnd = 0.0f;
			aScaleStart = 0.75f;
			aScaleEnd = 1.0f;
		}

		float aAnimatedOffsetX = PvzpAnimateCurveFloat(100, 0, mStateCountdown, aOffsetXStart, aOffsetXEnd, PvzpCurves::CURVE_LINEAR);
		float aAnimatedOffsetY = PvzpAnimateCurveFloat(100, 0, mStateCountdown, aOffsetYStart, aOffsetYEnd, PvzpCurves::CURVE_LINEAR);
		float aAnimatedScale = PvzpAnimateCurveFloat(100, 0, mStateCountdown, aScaleStart, aScaleEnd, PvzpCurves::CURVE_LINEAR);

		aOffsetX += aAnimatedOffsetX * aScaleX;
		aOffsetY += aAnimatedOffsetY * aScaleY;
		aScaleX *= aAnimatedScale;
		aScaleY *= aAnimatedScale;
		aOffsetX += mApp->mZenGarden->ZenPlantOffsetX(aPottedPlant);
		aOffsetY += mApp->mZenGarden->PlantPottedDrawHeightOffset(mSeedType, aScaleY);
	}

	aBodyReanim->SetPosition(aOffsetX, aOffsetY);
	aBodyReanim->OverrideScale(aScaleX, aScaleY);
}

void Plant::Update()
{
	bool doUpdate = false;
	if (IsOnBoard() && mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && mApp->IsWallnutBowlingLevel())
		doUpdate = true;
	else if (IsOnBoard() && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
		doUpdate = true;
	else if (IsOnBoard() && mBoard->mCutScene->ShouldRunUpsellBoard())
		doUpdate = true;
	else if (!IsOnBoard() || mApp->mGameScene == GameScenes::SCENE_PLAYING)
		doUpdate = true;

	if (doUpdate)
	{
		// [PVZ-MOD] 花盆：种在花盆上的植物持续回血
		if (ModConfig::FLOWERPOT_REGEN_PERIOD > 0 && ModConfig::FLOWERPOT_REGEN_AMOUNT > 0 &&
			mSeedType != SeedType::SEED_FLOWERPOT && mBoard != nullptr &&
			mBoard->GetFlowerPotAt(mPlantCol, mRow) != nullptr)
		{
			if (mPlantMaxHealth > mPlantHealth && mPlantHealth > 0 && mApp->mGameScene == GameScenes::SCENE_PLAYING)
			{
				if (++mModRegenCounter >= ModConfig::FLOWERPOT_REGEN_PERIOD)
				{
					mModRegenCounter = 0;
					mPlantHealth = std::min(mPlantMaxHealth, mPlantHealth + ModConfig::FLOWERPOT_REGEN_AMOUNT);
					if (mPlantHealth % 50 < ModConfig::FLOWERPOT_REGEN_AMOUNT)
					{
						std::fprintf(stderr, "[PVZ-MOD] flowerpot regen: plant health now %d/%d\n",
							mPlantHealth, mPlantMaxHealth);
					}
				}
			}
		}

		UpdateAbilities();
		Animate();

		if (mPlantHealth < 0)
			Die();

		UpdateReanim();
	}
}

bool Plant::NotOnGround()
{
	if (mSeedType == SeedType::SEED_SQUASH)
	{
		if (mState == PlantState::STATE_SQUASH_RISING || mState == PlantState::STATE_SQUASH_FALLING || mState == PlantState::STATE_SQUASH_DONE_FALLING)
			return true;
	}

	return mSquished || mOnBungeeState == PlantOnBungeeState::RISING_WITH_BUNGEE || mDead;
}

Reanimation* Plant::AttachBlinkAnim(Reanimation* theReanimBody)
{
	const PlantDefinition& aPlantDef = GetPlantDefinition(mSeedType);
	LawnApp* aApp = (LawnApp*)gSexyAppBase;
	Reanimation* aAnimToAttach = theReanimBody;
	const char* aTrackToPlay = "anim_blink";
	const char* aTrackToAttach = nullptr;

	if (mSeedType == SeedType::SEED_WALLNUT || mSeedType == SeedType::SEED_TALLNUT ||
		mSeedType == SeedType::SEED_EXPLODE_O_NUT || mSeedType == SeedType::SEED_GIANT_WALLNUT)
	{
		int aHit = Rand(10);
		if (aHit < 1 && theReanimBody->TrackExists("anim_blink_twitch"))
		{
			aTrackToPlay = "anim_blink_twitch";
		}
		else
		{
			aTrackToPlay = aHit < 7 ? "anim_blink_twice" : "anim_blink_thrice";
		}
	}
	else if (mSeedType == SeedType::SEED_THREEPEATER)
	{
		int aHit = Rand(3);
		if (aHit == 0)
		{
			aTrackToPlay = "anim_blink1";
			aTrackToAttach = "anim_face1";
			ReanimatorTrackInstance* aTrackInstance = theReanimBody->GetTrackInstanceByName("anim_head1");
			aAnimToAttach = FindReanimAttachment(aTrackInstance->mAttachmentID);
		}
		else if (aHit == 1)
		{
			aTrackToPlay = "anim_blink2";
			aTrackToAttach = "anim_face2";
			ReanimatorTrackInstance* aTrackInstance = theReanimBody->GetTrackInstanceByName("anim_head2");
			aAnimToAttach = FindReanimAttachment(aTrackInstance->mAttachmentID);
		}
		else
		{
			aTrackToPlay = "anim_blink3";
			aTrackToAttach = "anim_face3";
			ReanimatorTrackInstance* aTrackInstance = theReanimBody->GetTrackInstanceByName("anim_head3");
			aAnimToAttach = FindReanimAttachment(aTrackInstance->mAttachmentID);
		}
	}
	else if (mSeedType == SeedType::SEED_SPLITPEA)
	{
		if (Rand(2) == 0)
		{
			aTrackToPlay = "anim_blink";
			aTrackToAttach = "anim_face";
			aAnimToAttach = mApp->ReanimationTryToGet(mHeadReanimID);
		}
		else
		{
			aTrackToPlay = "anim_blink2";
			aTrackToAttach = "anim_face2";
			aAnimToAttach = mApp->ReanimationTryToGet(mHeadReanimID2);
		}
	}
	else if (mSeedType == SeedType::SEED_TWINSUNFLOWER)
	{
		if (Rand(2) == 0)
		{
			aTrackToPlay = "anim_blink";
			aTrackToAttach = "anim_face";
		}
		else
		{
			aTrackToPlay = "anim_blink2";
			aTrackToAttach = "anim_face2";
		}
	}
	else if (mSeedType == SeedType::SEED_PEASHOOTER || mSeedType == SeedType::SEED_SNOWPEA || mSeedType == SeedType::SEED_REPEATER || mSeedType == SeedType::SEED_LEFTPEATER || mSeedType == SeedType::SEED_GATLINGPEA)
	{
		if (theReanimBody->TrackExists("anim_stem"))
		{
			ReanimatorTrackInstance* aTrackInstance = theReanimBody->GetTrackInstanceByName("anim_stem");
			aAnimToAttach = FindReanimAttachment(aTrackInstance->mAttachmentID);
		}
		else if (theReanimBody->TrackExists("anim_idle"))
		{
			ReanimatorTrackInstance* aTrackInstance = theReanimBody->GetTrackInstanceByName("anim_idle");
			aAnimToAttach = FindReanimAttachment(aTrackInstance->mAttachmentID);
		}
	}

	if (aAnimToAttach == nullptr)
	{
		PvzpLogLn("Missing head anim");
		return nullptr;
	}

	if (!theReanimBody->TrackExists(aTrackToPlay))
		return nullptr;

	Reanimation* aBlinkReanim = aApp->mEffectSystem->mReanimationHolder->AllocReanimation(0.0f, 0.0f, 0, aPlantDef.mReanimationType);
	aBlinkReanim->SetFramesForLayer(aTrackToPlay);
	aBlinkReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD;
	aBlinkReanim->mAnimRate = 15.0f;
	aBlinkReanim->mColorOverride = theReanimBody->mColorOverride;

	if (aTrackToAttach && aAnimToAttach->TrackExists(aTrackToAttach))
	{
		aBlinkReanim->AttachToAnotherReanimation(aAnimToAttach, aTrackToAttach);
	}
	else if (aAnimToAttach->TrackExists("anim_face"))
	{
		aBlinkReanim->AttachToAnotherReanimation(aAnimToAttach, "anim_face");
	}
	else if (aAnimToAttach->TrackExists("anim_idle"))
	{
		aBlinkReanim->AttachToAnotherReanimation(aAnimToAttach, "anim_idle");
	}
	else
	{
		PvzpLogLn("Missing anim_idle for blink");
	}

	aBlinkReanim->mFilterEffect = theReanimBody->mFilterEffect;
	return aBlinkReanim;
}

void Plant::DoBlink()
{
	mBlinkCountdown = 400 + Rand(400);

	if (NotOnGround() || mShootingCounter != 0)
		return;

	if (mSeedType == SeedType::SEED_POTATOMINE && mState != PlantState::STATE_POTATO_ARMED)
		return;

	if (mState == PlantState::STATE_CACTUS_RISING || mState == PlantState::STATE_CACTUS_HIGH || mState == PlantState::STATE_CACTUS_LOWERING ||
		mState == PlantState::STATE_MAGNETSHROOM_SUCKING || mState == PlantState::STATE_MAGNETSHROOM_CHARGING)
		return;

	EndBlink();
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	if ((mSeedType == SeedType::SEED_TALLNUT && aBodyReanim->GetImageOverride("anim_idle") == IMAGE_REANIM_TALLNUT_CRACKED2) ||
		(mSeedType == SeedType::SEED_GARLIC && aBodyReanim->GetImageOverride("anim_face") == IMAGE_REANIM_GARLIC_BODY3))
		return;

	if (mSeedType == SeedType::SEED_WALLNUT || mSeedType == SeedType::SEED_TALLNUT ||
		mSeedType == SeedType::SEED_EXPLODE_O_NUT || mSeedType == SeedType::SEED_GIANT_WALLNUT)
	{
		mBlinkCountdown = 1000 + Rand(1000);
	}

	Reanimation* aBlinkReanim = AttachBlinkAnim(aBodyReanim);
	if (aBlinkReanim)
	{
		mBlinkReanimID = mApp->ReanimationGetID(aBlinkReanim);
	}
	aBodyReanim->AssignRenderGroupToPrefix("anim_eye", RENDER_GROUP_HIDDEN);
}

void Plant::EndBlink()
{
	if (mBlinkReanimID != ReanimationID::REANIMATIONID_NULL)
	{
		mApp->RemoveReanimation(mBlinkReanimID);
		mBlinkReanimID = ReanimationID::REANIMATIONID_NULL;

		Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
		if (aBodyReanim)
		{
			aBodyReanim->AssignRenderGroupToPrefix("anim_eye", RENDER_GROUP_NORMAL);
		}
	}
}

void Plant::UpdateBlink()
{
	if (mBlinkReanimID != ReanimationID::REANIMATIONID_NULL)
	{
		Reanimation* aBlinkReanim = mApp->ReanimationTryToGet(mBlinkReanimID);
		if (aBlinkReanim == nullptr || aBlinkReanim->mLoopCount > 0)
		{
			EndBlink();
		}
	}

	if (mIsAsleep)
		return;

	if (mBlinkCountdown > 0)
	{
		mBlinkCountdown--;
		if (mBlinkCountdown == 0)
		{
			DoBlink();
		}
	}
}

void Plant::AnimateNuts()
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	Image* aCracked1;
	Image* aCracked2;
	const char* aTrackToOverride;
	if (mSeedType == SeedType::SEED_WALLNUT)
	{
		aCracked1 = IMAGE_REANIM_WALLNUT_CRACKED1;
		aCracked2 = IMAGE_REANIM_WALLNUT_CRACKED2;
		aTrackToOverride = "anim_face";
	}
	else if (mSeedType == SeedType::SEED_TALLNUT)
	{
		aCracked1 = IMAGE_REANIM_TALLNUT_CRACKED1;
		aCracked2 = IMAGE_REANIM_TALLNUT_CRACKED2;
		aTrackToOverride = "anim_idle";
	}
	else return;

	int aPosX = mX + 40;
	int aPosY = mY + 10;
	if (mSeedType == SeedType::SEED_TALLNUT)
	{
		aPosY -= 32;
	}

	Image* aImageOverride = aBodyReanim->GetImageOverride(aTrackToOverride);
	if (mPlantHealth < mPlantMaxHealth / 3)
	{
		if (aImageOverride != aCracked2)
		{
			aBodyReanim->SetImageOverride(aTrackToOverride, aCracked2);
			mApp->AddPvzpParticle(aPosX, aPosY, mRenderOrder + 4, ParticleEffect::PARTICLE_WALLNUT_EAT_LARGE);
		}
	}
	else if (mPlantHealth < mPlantMaxHealth * 2 / 3)
	{
		if (aImageOverride != aCracked1)
		{
			aBodyReanim->SetImageOverride(aTrackToOverride, aCracked1);
			mApp->AddPvzpParticle(aPosX, aPosY, mRenderOrder + 4, ParticleEffect::PARTICLE_WALLNUT_EAT_LARGE);
		}
	}
	else
	{
		aBodyReanim->SetImageOverride(aTrackToOverride, nullptr);
	}

	if (IsInPlay() && !mApp->IsIZombieLevel())
	{
		if (mRecentlyEatenCountdown > 0)
		{
			aBodyReanim->mAnimRate = 0.1f;
			return;
		}

		if (aBodyReanim->mAnimRate < 1.0f && mOnBungeeState != PlantOnBungeeState::RISING_WITH_BUNGEE)
		{
			aBodyReanim->mAnimRate = RandRangeFloat(10.0f, 15.0f);
		}
	}
}

void Plant::AnimateGarlic()
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	Image* aImageOverride = aBodyReanim->GetImageOverride("anim_face");

	if (mPlantHealth < mPlantMaxHealth / 3)
	{
		if (aImageOverride != IMAGE_REANIM_GARLIC_BODY3)
		{
			aBodyReanim->SetImageOverride("anim_face", IMAGE_REANIM_GARLIC_BODY3);
			aBodyReanim->AssignRenderGroupToPrefix("Garlic_stem", RENDER_GROUP_HIDDEN);
		}
	}
	else if (mPlantHealth < mPlantMaxHealth * 2 / 3)
	{
		if (aImageOverride != IMAGE_REANIM_GARLIC_BODY2)
		{
			aBodyReanim->SetImageOverride("anim_face", IMAGE_REANIM_GARLIC_BODY2);
		}
	}
	else
	{
		aBodyReanim->SetImageOverride("anim_face", nullptr);
	}
}

void Plant::AnimatePumpkin()
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	Image* aImageOverride = aBodyReanim->GetImageOverride("Pumpkin_front");

	if (mPlantHealth < mPlantMaxHealth / 3)
	{
		if (aImageOverride != IMAGE_REANIM_PUMPKIN_DAMAGE3)
			aBodyReanim->SetImageOverride("Pumpkin_front", IMAGE_REANIM_PUMPKIN_DAMAGE3);
	}
	else if (mPlantHealth < mPlantMaxHealth * 2 / 3)
	{
		if (aImageOverride != IMAGE_REANIM_PUMPKIN_DAMAGE1)
			aBodyReanim->SetImageOverride("Pumpkin_front", IMAGE_REANIM_PUMPKIN_DAMAGE1);
	}
	else
	{
		aBodyReanim->SetImageOverride("Pumpkin_front", nullptr);
	}
}

void Plant::UpdateShooting()
{
	if (NotOnGround() || mShootingCounter == 0)
		return;

	mShootingCounter--;

	if (mSeedType == SeedType::SEED_FUMESHROOM && mShootingCounter == 15)
	{
		int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
		AddAttachedParticle(mX + 85, mY + 31, aRenderPosition, ParticleEffect::PARTICLE_FUMECLOUD);
	}

	if (mSeedType == SeedType::SEED_GLOOMSHROOM)
	{
		// [PVZ-MOD] merged gloom-shroom no longer does the 3x3 area damage, so don't draw the AoE cloud either
		if (!mModMerged && (mShootingCounter == 136 || mShootingCounter == 108 || mShootingCounter == 80 || mShootingCounter == 52))
		{
			int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
			AddAttachedParticle(mX + 40, mY + 40, aRenderPosition, ParticleEffect::PARTICLE_GLOOMCLOUD);
		}
		if (mShootingCounter == 126 || mShootingCounter == 98 || mShootingCounter == 70 || mShootingCounter == 42)
		{
			// [PVZ-MOD] merged gloom-shroom inheriting a pult still needs a target for the lobbed shot
			Zombie* aGloomTarget = nullptr;
			if (mModMerged && (mModMergedBase == SeedType::SEED_CABBAGEPULT ||
				mModMergedBase == SeedType::SEED_KERNELPULT || mModMergedBase == SeedType::SEED_MELONPULT))
			{
				aGloomTarget = FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY);
			}
			Fire(aGloomTarget, mRow, PlantWeapon::WEAPON_PRIMARY);
		}
	}
	else if (mSeedType == SeedType::SEED_GATLINGPEA)
	{
		if (mShootingCounter == 18 || mShootingCounter == 35 || mShootingCounter == 51 || mShootingCounter == 68)
		{
			Fire(nullptr, mRow, PlantWeapon::WEAPON_PRIMARY);
		}
	}
	else if (mSeedType == SeedType::SEED_CATTAIL)
	{
		if (mShootingCounter == 19)
		{
			Zombie* aZombie = FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY);
			std::fprintf(stderr, "[PVZ-MOD] cattail shooting counter 19 target=%p\n", (void*)aZombie);
			if (aZombie)
			{
				Fire(aZombie, mRow, PlantWeapon::WEAPON_PRIMARY);
			}
		}
	}
	else if (mShootingCounter == 1)
	{
		if (mSeedType == SeedType::SEED_THREEPEATER)
		{
			int rowAbove = mRow - 1;
			int rowBelow = mRow + 1;
			Reanimation* aHeadReanim2 = mApp->ReanimationGet(mHeadReanimID2);
			Reanimation* aHeadReanim3 = mApp->ReanimationGet(mHeadReanimID3);
			Reanimation* aHeadReanim1 = mApp->ReanimationGet(mHeadReanimID);

			if (aHeadReanim1->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD)
			{
				Fire(nullptr, rowBelow, PlantWeapon::WEAPON_PRIMARY);
			}
			if (aHeadReanim2->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD)
			{
				Fire(nullptr, mRow, PlantWeapon::WEAPON_PRIMARY);
			}
			if (aHeadReanim3->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD)
			{
				Fire(nullptr, rowAbove, PlantWeapon::WEAPON_PRIMARY);
			}
		}
		else if (mSeedType == SeedType::SEED_SPLITPEA)
		{
			Reanimation* aHeadBackReanim = mApp->ReanimationTryToGet(mHeadReanimID2);
			Reanimation* aHeadFrontReanim = mApp->ReanimationTryToGet(mHeadReanimID);
			if (aHeadFrontReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && mLaunchCounter > 25)
			{
				Fire(nullptr, mRow, PlantWeapon::WEAPON_PRIMARY);
			}
			if (aHeadBackReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD)
			{
				Fire(nullptr, mRow, PlantWeapon::WEAPON_SECONDARY);
			}
		}
		else if (mState == PlantState::STATE_CACTUS_LOW)
		{
			Fire(nullptr, mRow, PlantWeapon::WEAPON_SECONDARY);
		}
		else if (mSeedType == SeedType::SEED_CABBAGEPULT || mSeedType == SeedType::SEED_KERNELPULT || mSeedType == SeedType::SEED_MELONPULT || mSeedType == SeedType::SEED_WINTERMELON || (mModMerged && (mModMergedBase == SeedType::SEED_CABBAGEPULT || mModMergedBase == SeedType::SEED_KERNELPULT || mModMergedBase == SeedType::SEED_MELONPULT)))
		{
			PlantWeapon aPlantWeapon = PlantWeapon::WEAPON_PRIMARY;
			if (mState == PlantState::STATE_KERNELPULT_BUTTER)
			{
				Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
				aBodyReanim->AssignRenderGroupToPrefix("Cornpult_butter", RENDER_GROUP_HIDDEN);
				aBodyReanim->AssignRenderGroupToPrefix("Cornpult_kernal", RENDER_GROUP_NORMAL);
				mState = PlantState::STATE_NOTREADY;
				aPlantWeapon = PlantWeapon::WEAPON_SECONDARY;
			}

			Zombie* aZombie = FindTargetZombie(mRow, aPlantWeapon);
			Fire(aZombie, mRow, aPlantWeapon);
		}
		else
		{
			Fire(nullptr, mRow, PlantWeapon::WEAPON_PRIMARY);
		}

		return;
	}

	if (mShootingCounter != 0)
		return;

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mHeadReanimID);
	if (mSeedType == SeedType::SEED_THREEPEATER)
	{
		Reanimation* aHeadReanim2 = mApp->ReanimationGet(mHeadReanimID2);
		Reanimation* aHeadReanim3 = mApp->ReanimationGet(mHeadReanimID3);

		if (aHeadReanim2->mLoopCount > 0)
		{
			if (aHeadReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD)
			{
				aHeadReanim->StartBlend(20);
				aHeadReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
				aHeadReanim->SetFramesForLayer("anim_head_idle1");
				aHeadReanim->mAnimRate = aBodyReanim->mAnimRate;
				aHeadReanim->mAnimTime = aBodyReanim->mAnimTime;
			}

			aHeadReanim2->StartBlend(20);
			aHeadReanim2->mLoopType = ReanimLoopType::REANIM_LOOP;
			aHeadReanim2->SetFramesForLayer("anim_head_idle2");
			aHeadReanim2->mAnimRate = aBodyReanim->mAnimRate;
			aHeadReanim2->mAnimTime = aBodyReanim->mAnimTime;

			if (aHeadReanim3->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD)
			{
				aHeadReanim3->StartBlend(20);
				aHeadReanim3->mLoopType = ReanimLoopType::REANIM_LOOP;
				aHeadReanim3->SetFramesForLayer("anim_head_idle3");
				aHeadReanim3->mAnimRate = aBodyReanim->mAnimRate;
				aHeadReanim3->mAnimTime = aBodyReanim->mAnimTime;
			}

			return;
		}
	}
	else if (mSeedType == SeedType::SEED_SPLITPEA)
	{
		Reanimation* aHeadReanim2 = mApp->ReanimationGet(mHeadReanimID2);

		if (aHeadReanim->mLoopCount > 0)
		{
			aHeadReanim->StartBlend(20);
			aHeadReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
			aHeadReanim->SetFramesForLayer("anim_head_idle");
			aHeadReanim->mAnimRate = aBodyReanim->mAnimRate;
			aHeadReanim->mAnimTime = aBodyReanim->mAnimTime;
		}

		if (aHeadReanim2->mLoopCount > 0)
		{
			aHeadReanim2->StartBlend(20);
			aHeadReanim2->mLoopType = ReanimLoopType::REANIM_LOOP;
			aHeadReanim2->SetFramesForLayer("anim_splitpea_idle");
			aHeadReanim2->mAnimRate = aBodyReanim->mAnimRate;
			aHeadReanim2->mAnimTime = aBodyReanim->mAnimTime;
		}

		return;
	}
	else if (mState == PlantState::STATE_CACTUS_HIGH)
	{
		if (aBodyReanim->mLoopCount > 0)
		{
			PlayBodyReanim("anim_idlehigh", ReanimLoopType::REANIM_LOOP, 20, 0.0f);

			aBodyReanim->mAnimRate = aBodyReanim->mDefinition->mFPS;
			if (mApp->IsIZombieLevel())
			{
				aBodyReanim->mAnimRate = 0.0f;
			}

			return;
		}
	}
	else if (aHeadReanim)
	{
		if (aHeadReanim->mLoopCount > 0)
		{
			aHeadReanim->StartBlend(20);
			aHeadReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
			aHeadReanim->SetFramesForLayer("anim_head_idle");
			aHeadReanim->mAnimRate = aBodyReanim->mAnimRate;
			aHeadReanim->mAnimTime = aBodyReanim->mAnimTime;
			return;
		}
	}
	else if (mSeedType == SeedType::SEED_COBCANNON)
	{
		if (aBodyReanim->mLoopCount > 0)
		{
			mState = PlantState::STATE_COBCANNON_ARMING;
			// 单格迫击炮射速接近投手：206 开火 + 40 装填 + 90 动画 ≈ 3.36 秒；
			// 双格加农炮保留原版 3000 帧。
			mStateCountdown = mModCobMortar ? ModConfig::COBCANNON_MORTAR_RELOAD : 3000;
			PlayBodyReanim("anim_unarmed_idle", ReanimLoopType::REANIM_LOOP, 20, aBodyReanim->mDefinition->mFPS);
			return;
		}
	}
	else if (aBodyReanim && aBodyReanim->mLoopCount > 0)
	{
		PlayIdleAnim(aBodyReanim->mDefinition->mFPS);
		return;
	}

	mShootingCounter = 1;
}

void Plant::Animate()
{
	if ((mSeedType == SeedType::SEED_CHERRYBOMB || mSeedType == SeedType::SEED_JALAPENO) && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		mShakeOffsetX = RandRangeFloat(-1.0f, 1.0f);
		mShakeOffsetY = RandRangeFloat(-1.0f, 1.0f);
	}

	if (mRecentlyEatenCountdown > 0)
	{
		mRecentlyEatenCountdown--;
	}
	if (mEatenFlashCountdown > 0)
	{
		mEatenFlashCountdown--;
	}
	if (mBeghouledFlashCountdown > 0)
	{
		mBeghouledFlashCountdown--;
	}

	if (mSquished)
	{
		mFrame = 0;
		return;
	}

	if (mSeedType == SeedType::SEED_WALLNUT || mSeedType == SeedType::SEED_TALLNUT)
	{
		AnimateNuts();
	}
	else if (mSeedType == SeedType::SEED_GARLIC)
	{
		AnimateGarlic();
	}
	else if (mSeedType == SeedType::SEED_PUMPKINSHELL)
	{
		AnimatePumpkin();
	}

	UpdateBlink();

	if (mAnimPing)
	{
		if (mAnimCounter < mFrameLength * mNumFrames - 1)
		{
			mAnimCounter++;
		}
		else
		{
			mAnimPing = false;
			mAnimCounter -= mFrameLength;
		}
	}
	else if (mAnimCounter > 0)
	{
		mAnimCounter--;
	}
	else
	{
		mAnimPing = true;
		mAnimCounter += mFrameLength;
	}
	mFrame = mAnimCounter / mFrameLength;
}

float PlantFlowerPotHeightOffset(SeedType theSeedType, float theFlowerPotScale)
{
	float aHeightOffset = -5.0f * theFlowerPotScale;
	float aScaleOffsetFix = 0.0f;

	switch (theSeedType)
	{
	case SeedType::SEED_CHOMPER:
	case SeedType::SEED_PLANTERN:
		aHeightOffset -= 5.0f;
		break;
	case SeedType::SEED_SCAREDYSHROOM:
		aHeightOffset += 5.0f;
		aScaleOffsetFix -= 8.0f;
		break;
	case SeedType::SEED_SUNSHROOM:
	case SeedType::SEED_PUFFSHROOM:
		aScaleOffsetFix -= 4.0f;
		break;
	case SeedType::SEED_HYPNOSHROOM:
	case SeedType::SEED_MAGNETSHROOM:
	case SeedType::SEED_PEASHOOTER:
	case SeedType::SEED_REPEATER:
	case SeedType::SEED_LEFTPEATER:
	case SeedType::SEED_SNOWPEA:
	case SeedType::SEED_THREEPEATER:
	case SeedType::SEED_SUNFLOWER:
	case SeedType::SEED_MARIGOLD:
	case SeedType::SEED_CABBAGEPULT:
	case SeedType::SEED_MELONPULT:
	case SeedType::SEED_TANGLEKELP:
	case SeedType::SEED_BLOVER:
	case SeedType::SEED_SPIKEWEED:
		aScaleOffsetFix -= 8.0f;
		break;
	case SeedType::SEED_SEASHROOM:
	case SeedType::SEED_POTATOMINE:
		aScaleOffsetFix -= 4.0f;
		break;
	case SeedType::SEED_LILYPAD:
		aScaleOffsetFix -= 16.0f;
		break;
	case SeedType::SEED_INSTANT_COFFEE:
		aScaleOffsetFix -= 20.0f;
		break;
	default:
		break;
	}

	return aHeightOffset + (theFlowerPotScale * aScaleOffsetFix - aScaleOffsetFix);
}

float PlantDrawHeightOffset(Board* theBoard, Plant* thePlant, SeedType theSeedType, int theCol, int theRow)
{
	float aHeightOffset = 0.0f;
	Plant* aFlowerPot = theBoard ? theBoard->GetFlowerPotAt(theCol, theRow) : nullptr;

	bool doFloating = false;
	if (Plant::IsFlying(theSeedType))
	{
		doFloating = false;
	}
	else if (theBoard == nullptr)
	{
		if (Plant::IsAquatic(theSeedType))
		{
			doFloating = true;
		}
	}
	else if (theBoard->IsPoolSquare(theCol, theRow))
	{
		doFloating = true;
	}
	else if (thePlant != nullptr && theBoard->mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
	{
		doFloating = true;
	}

	if (doFloating)
	{
		uint32_t aCounter = theBoard ? theBoard->mMainCounter : gLawnApp->mAppCounter;

		float aPos = theRow * PI + theCol * 0.25f * PI;
		float aTime = static_cast<float>(aCounter % 200) * (2.0f * PI / 200.0f);
		float aFloatingHeight = sin(aPos + aTime) * 2.0f;
		aHeightOffset += aFloatingHeight;
	}

	if (theBoard && (thePlant == nullptr || !thePlant->mSquished))
	{
		Plant* aPot = aFlowerPot;
		if (aPot && !aPot->mSquished && theSeedType != SeedType::SEED_FLOWERPOT)
		{
			aHeightOffset += PlantFlowerPotHeightOffset(theSeedType, 1.0f);
		}
	}

	if (theSeedType == SeedType::SEED_FLOWERPOT)
	{
		aHeightOffset += 26.0f;
	}
	else if (theSeedType == SeedType::SEED_LILYPAD)
	{
		aHeightOffset += 25.0f;
	}
	else if (theSeedType == SeedType::SEED_STARFRUIT)
	{
		aHeightOffset += 10.0f;
	}
	else if (theSeedType == SeedType::SEED_TANGLEKELP)
	{
		aHeightOffset += 24.0f;
	}
	else if (theSeedType == SeedType::SEED_SEASHROOM)
	{
		aHeightOffset += 28.0f;
	}
	else if (theSeedType == SeedType::SEED_INSTANT_COFFEE)
	{
		aHeightOffset -= 20.0f;
	}
	//else if (Plant::IsFlying(theSeedType))
	//{
	//    aHeightOffset -= 30.0f;
	//}
	else if (theSeedType == SeedType::SEED_CACTUS)
	{
		return aHeightOffset;
	}
	else if (theSeedType == SeedType::SEED_PUMPKINSHELL)
	{
		aHeightOffset += 15.0f;
	}
	else if (theSeedType == SeedType::SEED_PUFFSHROOM)
	{
		aHeightOffset += 5.0f;
	}
	else if (theSeedType == SeedType::SEED_SCAREDYSHROOM)
	{
		aHeightOffset -= 14.0f;
	}
	else if (theSeedType == SeedType::SEED_GRAVEBUSTER)
	{
		aHeightOffset -= 40.0f;
	}
	else if (theSeedType == SeedType::SEED_SPIKEWEED || theSeedType == SeedType::SEED_SPIKEROCK)
	{
		int aBottomRow = 4;
		if (theBoard && theBoard->StageHas6Rows())
		{
			aBottomRow = 5;
		}

		if (theSeedType == SeedType::SEED_SPIKEROCK)
		{
			aHeightOffset += 6.0f;
		}

		if (aFlowerPot && gLawnApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
		{
			aHeightOffset += 5.0f;
		}
		else if (theBoard && theBoard->StageHasRoof())
		{
			aHeightOffset += 15.0f;
		}
		else if (theBoard && theBoard->IsPoolSquare(theCol, theRow))
		{
			aHeightOffset += 0.0f;
		}
		else if (theRow == aBottomRow && theCol >= 7 && theBoard->StageHas6Rows())
		{
			aHeightOffset += 1.0f;
		}
		else if (theRow == aBottomRow && theCol < 7)
		{
			aHeightOffset += 12.0f;
		}
		else
		{
			aHeightOffset += 15.0f;
		}
	}

	return aHeightOffset;
}

void Plant::GetPeaHeadOffset(int& theOffsetX, int& theOffsetY)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

	int aTrackIndex = 0;
	if (aBodyReanim->TrackExists("anim_stem"))
	{
		aTrackIndex = aBodyReanim->FindTrackIndex("anim_stem");
	}
	else if(aBodyReanim->TrackExists("anim_idle"))
	{
		aTrackIndex = aBodyReanim->FindTrackIndex("anim_idle");
	}

	ReanimatorTransform aTransform;
	aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
	theOffsetX = aTransform.mTransX;
	theOffsetY = aTransform.mTransY;
}

void Plant::DrawMagnetItems(Graphics* g)
{
	float aOffsetX = 0.0f;
	float aOffsetY = PlantDrawHeightOffset(mBoard, this, mSeedType, mPlantCol, mRow);

	for (int i = 0; i < MAX_MAGNET_ITEMS; i++)
	{
		MagnetItem* aMagnetItem = &mMagnetItems[i];
		if (aMagnetItem->mItemType != MagnetItemType::MAGNET_ITEM_NONE)
		{
			int aCelRow = 0, aCelCol = 0;
			Image* aImage = nullptr;
			float aScale = 0.8f;

			if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_PAIL_1)
			{
				aImage = IMAGE_REANIM_ZOMBIE_BUCKET1;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_PAIL_2)
			{
				aImage = IMAGE_REANIM_ZOMBIE_BUCKET2;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_PAIL_3)
			{
				aImage = IMAGE_REANIM_ZOMBIE_BUCKET3;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_FOOTBALL_HELMET_1)
			{
				aImage = IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_FOOTBALL_HELMET_2)
			{
				aImage = IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET2;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_FOOTBALL_HELMET_3)
			{
				aImage = IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET3;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_DOOR_1)
			{
				aImage = IMAGE_REANIM_ZOMBIE_SCREENDOOR1;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_DOOR_2)
			{
				aImage = IMAGE_REANIM_ZOMBIE_SCREENDOOR2;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_DOOR_3)
			{
				aImage = IMAGE_REANIM_ZOMBIE_SCREENDOOR3;
			}
			else if (aMagnetItem->mItemType >= MagnetItemType::MAGNET_ITEM_POGO_1 && aMagnetItem->mItemType <= MagnetItemType::MAGNET_ITEM_POGO_3)
			{
				aCelCol = static_cast<int>(aMagnetItem->mItemType) - static_cast<int>(MagnetItemType::MAGNET_ITEM_POGO_1);
				aImage = IMAGE_ZOMBIEPOGO;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_LADDER_1)
			{
				aImage = IMAGE_REANIM_ZOMBIE_LADDER_1;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_LADDER_2)
			{
				aImage = IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE1;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_LADDER_3)
			{
				aImage = IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE2;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_LADDER_PLACED)
			{
				aImage = IMAGE_REANIM_ZOMBIE_LADDER_5;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_JACK_IN_THE_BOX)
			{
				aImage = IMAGE_REANIM_ZOMBIE_JACKBOX_BOX;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_PICK_AXE)
			{
				aImage = IMAGE_REANIM_ZOMBIE_DIGGER_PICKAXE;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_SILVER_COIN)
			{
				aScale = 1.0f;
				aImage = IMAGE_REANIM_COIN_SILVER_DOLLAR;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_GOLD_COIN)
			{
				aScale = 1.0f;
				aImage = IMAGE_REANIM_COIN_GOLD_DOLLAR;
			}
			else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_DIAMOND)
			{
				aScale = 1.0f;
				aImage = IMAGE_REANIM_DIAMOND;
			}
			else
			{
				PVZP_ASSERT(false);
			}

			if (aScale == 1.0f)
			{
				g->DrawImageCel(aImage, aMagnetItem->mPosX - mX + aOffsetX, aMagnetItem->mPosY - mY + aOffsetY, aCelCol, aCelRow);
			}
			else
			{
				PvzpDrawImageCelScaledF(g, aImage, aMagnetItem->mPosX - mX + aOffsetX, aMagnetItem->mPosY - mY + aOffsetY, aCelCol, aCelRow, aScale, aScale);
			}
		}
	}
}

Image* Plant::GetImage(SeedType theSeedType)
{
	Image** aImages = GetPlantDefinition(theSeedType).mPlantImage;
	return aImages ? aImages[0] : nullptr;
}

void Plant::DrawShadow(Sexy::Graphics* g, float theOffsetX, float theOffsetY)
{
	if (mSeedType == SeedType::SEED_LILYPAD || mSeedType == SeedType::SEED_STARFRUIT || mSeedType == SeedType::SEED_TANGLEKELP ||
		mSeedType == SeedType::SEED_SEASHROOM || mSeedType == SeedType::SEED_COBCANNON || mSeedType == SeedType::SEED_SPIKEWEED ||
		mSeedType == SeedType::SEED_SPIKEROCK || mSeedType == SeedType::SEED_GRAVEBUSTER || mSeedType == SeedType::SEED_CATTAIL ||
		mOnBungeeState == PlantOnBungeeState::RISING_WITH_BUNGEE)
		return;

	if (IsOnBoard() && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mApp->mZenGarden->mGardenType == GardenType::GARDEN_MAIN)
		return;

	int aShadowType = 0;
	float aShadowOffsetX = -3.0f;
	float aShadowOffsetY = 51.0f;
	float aScale = 1.0f;
	if (mBoard && mBoard->StageIsNight())
	{
		aShadowType = 1;
	}

	if (mSeedType == SeedType::SEED_SQUASH)
	{
		if (mBoard)
		{
			aShadowOffsetY += mBoard->GridToPixelY(mPlantCol, mRow) - mY;
		}
		aShadowOffsetY += 5.0f;
	}
	else if (mSeedType == SeedType::SEED_PUFFSHROOM)
	{
		aScale = 0.5f;
		aShadowOffsetY = 42.0f;
	}
	else if (mSeedType == SeedType::SEED_SUNSHROOM)
	{
		aShadowOffsetY = 42.0f;
		if (mState == PlantState::STATE_SUNSHROOM_SMALL)
		{
			aScale = 0.5f;
		}
		else if (mState == PlantState::STATE_SUNSHROOM_GROWING)
		{
			Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
			aScale = 0.5f + 0.5f * aBodyReanim->mAnimTime;
		}
	}
	else if (mSeedType == SeedType::SEED_UMBRELLA)
	{
		aScale = 0.5f;
		aShadowOffsetX = -7.0f;
		aShadowOffsetY = 52.0f;
	}
	else if (mSeedType == SeedType::SEED_FUMESHROOM || mSeedType == SeedType::SEED_GLOOMSHROOM)
	{
		aScale = 1.3f;
		aShadowOffsetY = 47.0f;
	}
	else if (mSeedType == SeedType::SEED_CABBAGEPULT || mSeedType == SeedType::SEED_MELONPULT || mSeedType == SeedType::SEED_WINTERMELON)
	{
		aShadowOffsetY = 47.0f;
	}
	else if (mSeedType == SeedType::SEED_KERNELPULT)
	{
		aShadowOffsetX = 0.0f;
		aShadowOffsetY = 47.0f;
	}
	else if (mSeedType == SeedType::SEED_SCAREDYSHROOM)
	{
		aShadowOffsetX = -9.0f;
		aShadowOffsetY = 55.0f;
	}
	else if (mSeedType == SeedType::SEED_CHOMPER)
	{
		aShadowOffsetX = -21.0f;
		aShadowOffsetY = 57.0f;
	}
	else if (mSeedType == SeedType::SEED_FLOWERPOT)
	{
		aShadowOffsetX = -4.0f;
		aShadowOffsetY = 46.0f;
	}
	else if (mSeedType == SeedType::SEED_TALLNUT)
	{
		aShadowOffsetY = 54.0f;
		aScale = 1.3f;
	}
	else if (mSeedType == SeedType::SEED_PUMPKINSHELL)
	{
		aShadowOffsetY = 46.0f;
		aScale = 1.4f;
	}
	else if (mSeedType == SeedType::SEED_CACTUS)
	{
		aShadowOffsetX = -8.0f;
		aShadowOffsetY = 50.0f;
	}
	else if (mSeedType == SeedType::SEED_PLANTERN)
	{
		aShadowOffsetY = 57.0f;
	}
	else if (mSeedType == SeedType::SEED_INSTANT_COFFEE)
	{
		aShadowOffsetY = 71.0f;
	}
	else if (mSeedType == SeedType::SEED_GIANT_WALLNUT)
	{
		aShadowOffsetX = -33.0f;
		aShadowOffsetY = 56.0f;
		aScale = 1.7f;
	}

	if (Plant::IsFlying(mSeedType))
	{
		aShadowOffsetY += 10.0f;
		if (mBoard && (mBoard->GetTopPlantAt(mPlantCol, mRow, TOPPLANT_ONLY_NORMAL_POSITION) || mBoard->GetTopPlantAt(mPlantCol, mRow, TOPPLANT_ONLY_PUMPKIN)))
			return;
	}

	if (aShadowType == 0)
	{
		PvzpDrawImageCelCenterScaledF(g, IMAGE_PLANTSHADOW, theOffsetX + aShadowOffsetX, theOffsetY + aShadowOffsetY, 0, aScale, aScale);
	}
	else
	{
		PvzpDrawImageCelCenterScaledF(g, IMAGE_PLANTSHADOW2, theOffsetX + aShadowOffsetX, theOffsetY + aShadowOffsetY, 0, aScale, aScale);
	}
}

void Plant::Draw(Graphics* g)
{

	float aOffsetX = 0.0f;
	float aOffsetY = PlantDrawHeightOffset(mBoard, this, mSeedType, mPlantCol, mRow);
	if (Plant::IsFlying(mSeedType) && mSquished)
	{
		aOffsetY += 30.0f;
	}

	if (mModArmorPile)
	{
		DrawArmorPile(g);
		return;
	}

	int aImageIndex = mFrame;
	Image* aPlantImage = Plant::GetImage(mSeedType);

	if (mSquished)
	{
		if (mSeedType == SeedType::SEED_FLOWERPOT)
		{
			aOffsetY -= 15.0f;
		}
		if (mSeedType == SeedType::SEED_INSTANT_COFFEE)
		{
			aOffsetY -= 20.0f;
		}

		g->SetScale(1.0f, 0.25f, 0.0f, 0.0f);
		DrawSeedType(g, mSeedType, mImitaterType, DrawVariation::VARIATION_NORMAL, aOffsetX, 60.0f + aOffsetY);
		g->SetScale(1.0f, 1.0f, 0.0f, 0.0f);
	}
	else
	{
		bool aDrawPumpkinBack = false;
		Plant* aPumpkin = nullptr;

		if (IsOnBoard())
		{
			aPumpkin = mBoard->GetPumpkinAt(mPlantCol, mRow);
			if (aPumpkin)
			{
				Plant* aPlantInPumpkin = mBoard->GetTopPlantAt(mPlantCol, mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
				if (aPlantInPumpkin)
				{
					if (aPlantInPumpkin->mRenderOrder > aPumpkin->mRenderOrder || aPlantInPumpkin->mOnBungeeState == GETTING_GRABBED_BY_BUNGEE)
					{
						aPlantInPumpkin = nullptr;
					}
				}

				if (aPlantInPumpkin == this)
				{
					aDrawPumpkinBack = true;
				}
				if (aPlantInPumpkin == nullptr && mSeedType == SeedType::SEED_PUMPKINSHELL)
				{
					aDrawPumpkinBack = true;
				}
			}
			else if (mSeedType == SeedType::SEED_PUMPKINSHELL)
			{
				aDrawPumpkinBack = true;
				aPumpkin = this;
			}
		}
		else if (mSeedType == SeedType::SEED_PUMPKINSHELL)
		{
			aDrawPumpkinBack = true;
			aPumpkin = this;
		}

		DrawShadow(g, aOffsetX, aOffsetY);

		if (Plant::IsFlying(mSeedType))
		{
			uint32_t aCounter = IsOnBoard() ? mBoard->mMainCounter : mApp->mAppCounter;

			float aTime = static_cast<float>(fmod((mRow * 97.0 + mPlantCol * 61.0 + static_cast<double>(aCounter)) * 0.03, 2.0 * PI));
			float aWave = sin(aTime) * 2.0f;
			aOffsetY += aWave;
		}

		if (aDrawPumpkinBack)
		{
			Reanimation* aPumpkinReanim = mApp->ReanimationGet(aPumpkin->mBodyReanimID);
			Graphics aPumpkinGraphics(*g);
			aPumpkinGraphics.mTransX += aPumpkin->mX - mX;
			aPumpkinGraphics.mTransY += aPumpkin->mY - mY;
			aPumpkinReanim->DrawRenderGroup(&aPumpkinGraphics, 1);
		}

		aOffsetX += mShakeOffsetX;
		aOffsetY += mShakeOffsetY;
		if (IsInPlay() && mApp->IsIZombieLevel())
		{
			mBoard->mChallenge->IZombieDrawPlant(g, this);
		}
		else if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
		{
			Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
			if (aBodyReanim)
			{
				if (!mApp->Is3DAccelerated() && mSeedType == SeedType::SEED_FLOWERPOT && IsOnBoard() &&
					aBodyReanim->mAnimRate == 0.0f && aBodyReanim->IsAnimPlaying("anim_idle"))
				{
					mApp->mReanimatorCache->DrawCachedPlant(g, aOffsetX, aOffsetY, mSeedType, DrawVariation::VARIATION_NORMAL);
				}
				else if (mModCobMortar && mModMerged &&
					mModCobHeadReanimID != ReanimationID::REANIMATIONID_NULL)
				{
					// [PVZ-MOD] 合并迫击炮拼接：后层车架、基底头部、前层车架。
					aBodyReanim->OverrideScale(0.66f, 0.48f);
					aBodyReanim->SetPosition(-8.0f, 53.0f);
					// 后层车架：只画后轮和上面那根木头（log2 的 y 更小）。
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_log1", RENDER_GROUP_HIDDEN);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_log2", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_backwheels", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_backwheels2", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_outerwheels", RENDER_GROUP_HIDDEN);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_outerwheels2", RENDER_GROUP_HIDDEN);
					aBodyReanim->Draw(g);
					Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mModCobHeadReanimID);
					if (aHeadReanim)
					{
						bool aIsPultBase = mModMergedBase == SeedType::SEED_CABBAGEPULT ||
							mModMergedBase == SeedType::SEED_KERNELPULT ||
							mModMergedBase == SeedType::SEED_MELONPULT ||
							mModMergedBase == SeedType::SEED_WINTERMELON;
						aHeadReanim->OverrideScale(1.30f, 1.30f);
						aHeadReanim->SetPosition(aIsPultBase ? -5.0f : -20.0f, aIsPultBase ? -22.0f : 10.0f);
						aHeadReanim->Draw(g);
					}
					// 前层车架：只画下面那根木头（log1）和外轮，挡在头部前面。
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_log1", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_log2", RENDER_GROUP_HIDDEN);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_backwheels", RENDER_GROUP_HIDDEN);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_backwheels2", RENDER_GROUP_HIDDEN);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_outerwheels", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_outerwheels2", RENDER_GROUP_NORMAL);
					aBodyReanim->Draw(g);
					// 恢复两组车架，避免影响下一帧/其他绘制路径。
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_log1", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_log2", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_backwheels", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_backwheels2", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_outerwheels", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_outerwheels2", RENDER_GROUP_NORMAL);
				}
				else
				{
					aBodyReanim->Draw(g);
				}
			}
		}
		else
		{
			SeedType aSeedType = SeedType::SEED_NONE;
			if (mBoard)
			{
				aSeedType = mBoard->GetSeedTypeInCursor();
			}

			if (IsPartOfUpgradableTo(aSeedType) && mBoard->CanPlantAt(mPlantCol, mRow, aSeedType) == PlantingReason::PLANTING_OK)
			{
				g->SetColorizeImages(true);
				g->SetColor(GetFlashingColor(mBoard->mMainCounter, 90));
			}
			else if (aSeedType == SeedType::SEED_COBCANNON && mBoard->CanPlantAt(mPlantCol - 1, mRow, aSeedType) == PlantingReason::PLANTING_OK)
			{
				g->SetColorizeImages(true);
				g->SetColor(GetFlashingColor(mBoard->mMainCounter, 90));
			}
			else if (mBoard && mBoard->mTutorialState == TutorialState::TUTORIAL_SHOVEL_DIG)
			{
				g->SetColorizeImages(true);
				g->SetColor(GetFlashingColor(mBoard->mMainCounter, 90));
			}

			PvzpDrawImageCelF(g, aPlantImage, aOffsetX, aOffsetY, aImageIndex, 0);
			g->SetColorizeImages(false);
			if (mHighlighted)
			{
				g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
				g->SetColorizeImages(true);
				g->SetColor(Color(255, 255, 255, 196));
				PvzpDrawImageCelF(g, aPlantImage, aOffsetX, aOffsetY, aImageIndex, 0);
				g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
				g->SetColorizeImages(false);
			}
			else if (mEatenFlashCountdown > 0)
			{
				g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
				g->SetColorizeImages(true);
				g->SetColor(Color(255, 255, 255, std::clamp(mEatenFlashCountdown * 3, 0, 255)));
				PvzpDrawImageCelF(g, aPlantImage, aOffsetX, aOffsetY, aImageIndex, 0);
				g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
				g->SetColorizeImages(false);
			}
		}

		if (mSeedType == SeedType::SEED_MAGNETSHROOM && !DrawMagnetItemsOnTop())
		{
			DrawMagnetItems(g);
		}
	}
}

void Plant::DrawSeedType(Graphics* g, SeedType theSeedType, SeedType theImitaterType, DrawVariation theDrawVariation, float thePosX, float thePosY)
{
	Graphics aSeedG(*g);
	int aCelRow = 0;
	int aCelCol = 2;
	float aOffsetX = 0.0f;
	float aOffsetY = 0.0f;
	SeedType aSeedType = theSeedType;
	DrawVariation aDrawVariation = theDrawVariation;

	if (theSeedType == SeedType::SEED_IMITATER && theImitaterType != SeedType::SEED_NONE)
	{
		aSeedType = theImitaterType;
		aDrawVariation = DrawVariation::VARIATION_IMITATER;
		if (theImitaterType == SeedType::SEED_HYPNOSHROOM || theImitaterType == SeedType::SEED_SQUASH || theImitaterType == SeedType::SEED_POTATOMINE ||
			theImitaterType == SeedType::SEED_GARLIC || theImitaterType == SeedType::SEED_LILYPAD)
			aDrawVariation = DrawVariation::VARIATION_IMITATER_LESS;
	}
	else if (theDrawVariation == DrawVariation::VARIATION_NORMAL && theSeedType == SeedType::SEED_TANGLEKELP)
	{
		aDrawVariation = DrawVariation::VARIATION_AQUARIUM;
	}

	if (((LawnApp*)gSexyAppBase)->mGameMode == GameMode::GAMEMODE_CHALLENGE_BIG_TIME &&
		(aSeedType == SeedType::SEED_WALLNUT || aSeedType == SeedType::SEED_SUNFLOWER || aSeedType == SeedType::SEED_MARIGOLD))
	{
		aSeedG.mScaleX *= 1.5f;
		aSeedG.mScaleY *= 1.5f;
		aOffsetX = -20.0f;
		aOffsetY = -40.0f;
	}
	if (aSeedType == SeedType::SEED_LEFTPEATER)
	{
		aOffsetX += aSeedG.mScaleX * 80.0f;
		aSeedG.mScaleX *= -1.0f;
	}

	if (Challenge::IsZombieSeedType(aSeedType))
	{
		ZombieType aZombieType = Challenge::IZombieSeedTypeToZombieType(aSeedType);
		if (aZombieType == ZombieType::ZOMBIE_DANCER)
		{
			aSeedG.mScaleX *= 0.8f;
			aSeedG.mScaleY *= 0.8f;
			aOffsetX = 20.0f;
			aOffsetY = 42.0f;
		}
		gLawnApp->mReanimatorCache->DrawCachedZombie(&aSeedG, thePosX + aOffsetX, thePosY + aOffsetY, aZombieType);
	}
	else
	{
		const PlantDefinition& aPlantDef = GetPlantDefinition(aSeedType);

		if (aSeedType == SeedType::SEED_GIANT_WALLNUT)
		{
			aSeedG.mScaleX *= 1.4f;
			aSeedG.mScaleY *= 1.4f;
			PvzpDrawImageScaledF(&aSeedG, IMAGE_REANIM_WALLNUT_BODY, thePosX - 53.0f, thePosY - 56.0f, aSeedG.mScaleX, aSeedG.mScaleY);
		}
		else if (aPlantDef.mReanimationType != ReanimationType::REANIM_NONE)
		{
			gLawnApp->mReanimatorCache->DrawCachedPlant(&aSeedG, thePosX + aOffsetX, thePosY + aOffsetY, aSeedType, aDrawVariation);
		}
		else
		{
			if (aSeedType == SeedType::SEED_KERNELPULT)
			{
				aCelRow = 2;
			}
			else if (aSeedType == SeedType::SEED_TWINSUNFLOWER)
			{
				aCelRow = 1;
			}

			Image* aPlantImage = Plant::GetImage(aSeedType);
			if (aPlantImage->mNumCols <= 2)
			{
				aCelCol = aPlantImage->mNumCols - 1;
			}

			PvzpDrawImageCelScaledF(&aSeedG, aPlantImage, thePosX + aOffsetX, thePosY + aOffsetY, aCelCol, aCelRow, aSeedG.mScaleX, aSeedG.mScaleY);
		}
	}
}

void Plant::MouseDown(int x, int y, int theClickCount)
{
	if (theClickCount < 0)
	{
		// [PVZ-MOD] 右键玉米炮：单格迫击炮 <-> 双格加农炮
		if (mSeedType == SeedType::SEED_COBCANNON && ModConfig::PURPLE_CARD_COB_FORM_SWITCH > 0)
		{
			if (mModCobMortar)
			{
				if (mPlantCol + 1 >= MAX_GRID_SIZE_X)
				{
					std::fprintf(stderr, "[PVZ-MOD] cob cannon cannot expand: no cell at (%d,%d)\n",
						mPlantCol + 1, mRow);
					return;
				}
				PlantsOnLawn aRightPlants;
				mBoard->GetPlantsOnLawn(mPlantCol + 1, mRow, &aRightPlants);
				if (aRightPlants.mNormalPlant != nullptr || aRightPlants.mPumpkinPlant != nullptr ||
					aRightPlants.mFlyingPlant != nullptr)
				{
					std::fprintf(stderr, "[PVZ-MOD] cob cannon cannot expand: (%d,%d) is occupied\n",
						mPlantCol + 1, mRow);
					return;
				}
				mModCobMortar = false;
				Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
				if (aBodyReanim)
				{
					aBodyReanim->OverrideScale(1.0f, 1.0f);
					aBodyReanim->SetPosition(0.0f, 0.0f);
					aBodyReanim->mAnimRate = 12.0f;
					aBodyReanim->AssignRenderGroupToPrefix("CobCannon_husk", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToPrefix("CobCannon_Cob", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToPrefix("CobCannon_cob", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToPrefix("CobCannon_fuse", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToPrefix("CobCannon_blink", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToPrefix("anim_face", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_log1", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_log2", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_backwheels", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_backwheels2", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_outerwheels", RENDER_GROUP_NORMAL);
					aBodyReanim->AssignRenderGroupToTrack("CobCannon_outerwheels2", RENDER_GROUP_NORMAL);
				}
				if (mModCobHeadReanimID != ReanimationID::REANIMATIONID_NULL)
				{
					mApp->RemoveReanimation(mModCobHeadReanimID);
					mModCobHeadReanimID = ReanimationID::REANIMATIONID_NULL;
				}
				std::fprintf(stderr, "[PVZ-MOD] cob cannon expanded to double-cell cannon at (%d,%d)\n",
					mPlantCol, mRow);
			}
			else
			{
				mModCobMortar = true;
				InitModCobVisuals();
				// 首次预装填阶段切单格，同样享受较短的预装填（不碰开火后的 3000 帧装填）
				if (mState == PlantState::STATE_COBCANNON_ARMING && mStateCountdown > 0 &&
					mStateCountdown <= 500 && mStateCountdown > ModConfig::COBCANNON_MORTAR_ARM_TIME)
				{
					mStateCountdown = ModConfig::COBCANNON_MORTAR_ARM_TIME;
				}
				std::fprintf(stderr, "[PVZ-MOD] cob cannon shrunk to single-cell mortar at (%d,%d)\n",
					mPlantCol, mRow);
			}
			return;
		}
		// 改版：右键向日葵 -> 消耗阳光发射阳光弹（数值见 ModConfig.h）
		if (mSeedType == SeedType::SEED_SUNFLOWER && ModConfig::SUNFLOWER_SUNSHOT_COST > 0)
			mBoard->ModFireSunflowerSunShot(this);
		// [PVZ-MOD] right click a cabbage-pult -> pay sun and throw a big cabbage (plant dies)
		if (mSeedType == SeedType::SEED_CABBAGEPULT && ModConfig::CABBAGEPULT_BIG_COST > 0)
			mBoard->ModFireBigCabbage(this);
		// [PVZ-MOD] right click an armed potato mine -> pay sun and detonate it manually
		if (mSeedType == SeedType::SEED_POTATOMINE && ModConfig::POTATOMINE_MANUAL_COST > 0 &&
			mState == PlantState::STATE_POTATO_ARMED)
		{
			if (mBoard->mSunMoney < ModConfig::POTATOMINE_MANUAL_COST)
			{
				std::fprintf(stderr, "[PVZ-MOD] potato mine manual detonation refused: not enough sun (%d < %d)\n",
					mBoard->mSunMoney, ModConfig::POTATOMINE_MANUAL_COST);
			}
			else
			{
				mBoard->mSunMoney -= ModConfig::POTATOMINE_MANUAL_COST;
				std::fprintf(stderr, "[PVZ-MOD] potato mine manually detonated (-%d sun, left %d)\n",
					ModConfig::POTATOMINE_MANUAL_COST, mBoard->mSunMoney);
				DoSpecial();
			}
		}
		return;
	}

	if (mState == PlantState::STATE_COBCANNON_READY)
	{
		mBoard->ClearCursor();
		mBoard->mCursorObject->mType = SeedType::SEED_NONE;
		mBoard->mCursorObject->mCursorType = CursorType::CURSOR_TYPE_COBCANNON_TARGET;
		mBoard->mCursorObject->mSeedBankIndex = -1;
		mBoard->mCursorObject->mCoinID = CoinID::COINID_NULL;
		mBoard->mCursorObject->mCobCannonPlantID = (PlantID)mBoard->mPlants.DataArrayGetID(this);
		mBoard->mCobCannonCursorDelayCounter = 30;
		mBoard->mCobCannonMouseX = x;
		mBoard->mCobCannonMouseY = y;
	}
}

void Plant::IceZombies()
{
	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		aZombie->HitIceTrap();
	}

	// [PVZ-MOD] 冰菇：连同地上的防具一起冻结（延长可捡起延迟）
	int aFrozenArmor = 0;
	for (GridItem* aItem : mBoard->mGridItems)
	{
		if (aItem != nullptr && (aItem->mGridItemType == GridItemType::GRIDITEM_DROPPED_CONE ||
			aItem->mGridItemType == GridItemType::GRIDITEM_DROPPED_BUCKET))
		{
			aItem->mModPickupDelay = std::max(aItem->mModPickupDelay, 300);
			++aFrozenArmor;
		}
	}
	std::fprintf(stderr, "[PVZ-MOD] iceshroom froze %d dropped armor(s)\n", aFrozenArmor);

	mBoard->mIceTrapCounter = 300;
	PvzpParticleSystem* aPoolSparklyParticle = mApp->ParticleTryToGet(mBoard->mPoolSparklyParticleID);
	if (aPoolSparklyParticle)
	{
		aPoolSparklyParticle->mDontUpdate = false;
	}

	Zombie* aBossZombie = mBoard->GetBossZombie();
	if (aBossZombie)
	{
		aBossZombie->BossDestroyFireball();
	}
}

void Plant::BurnRow(int theRow)
{
	int aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if ((aZombie->mZombieType == ZombieType::ZOMBIE_BOSS || aZombie->mRow == theRow) && aZombie->EffectedByDamage(aDamageRangeFlags))
		{
			aZombie->RemoveColdEffects();
			aZombie->ApplyBurn();
		}
	}

	for (GridItem* aGridItem : mBoard->mGridItems)
	{
		if (aGridItem->mDead)
			continue;
		if (aGridItem->mGridY == theRow && aGridItem->mGridItemType == GridItemType::GRIDITEM_LADDER)
		{
			aGridItem->GridItemDie();
		}
	}

	Zombie* aBossZombie = mBoard->GetBossZombie();
	if (aBossZombie && aBossZombie->mFireballRow == theRow)
	{
		aBossZombie->BossDestroyIceballInRow();
	}
}

void Plant::BlowAwayFliers()
{
	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if (!aZombie->IsDeadOrDying())
		{
			// Blow away only flying balloons here; balloons mid-pop are excluded
			if (aZombie->mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING)
			{
				aZombie->mBlowingAway = true;
			}
		}
	}

	mApp->PlaySample(SOUND_BLOVER);
	mBoard->mFogBlownCountDown = 4000;
}

void Plant::KillAllPlantsNearDoom()
{
	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mRow == mRow && aPlant->mPlantCol == mPlantCol)
		{
			aPlant->Die();
		}
	}
}

void Plant::DoSpecial()
{
	int aPosX = mX + mWidth / 2;
	int aPosY = mY + mHeight / 2;
	int aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);

	switch (mSeedType)
	{
	case SeedType::SEED_BLOVER:
	{
		if (mState != PlantState::STATE_DOINGSPECIAL)
		{
			mState = PlantState::STATE_DOINGSPECIAL;
			BlowAwayFliers();
		}
		break;
	}
	case SeedType::SEED_CHERRYBOMB:
	{
		mApp->PlayFoley(FoleyType::FOLEY_CHERRYBOMB);
		mApp->PlayFoley(FoleyType::FOLEY_JUICY);

		if (mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, 115, 1, true, aDamageRangeFlags) >= 10)
			ReportAchievement::GiveAchievement(mApp, Explodonator, true);

		// [PVZ-MOD] 樱桃炸弹爆炸掉阳光
		if (ModConfig::CHERRYBOMB_SUN_ON_EXPLODE > 0)
		{
			mBoard->ModDropSunCoins(aPosX, aPosY, ModConfig::CHERRYBOMB_SUN_ON_EXPLODE);
		}

		// [PVZ-MOD] 樱桃炸弹炸飞 5x5 内的地面防具
		if (ModConfig::CHERRYBOMB_BLAST_ARMOR > 0)
		{
			int aBlasted = 0;
			for (GridItem* aItem : mBoard->mGridItems)
			{
				if (aItem == nullptr || aItem->mDead)
					continue;
				if (aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_CONE &&
					aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_BUCKET)
					continue;
				if (std::abs(aItem->mGridX - mPlantCol) > 2 || std::abs(aItem->mGridY - mRow) > 2)
					continue;
				aItem->mModKnockbackX += static_cast<float>(ModConfig::CHERRYBOMB_ARMOR_KNOCKBACK);
				++aBlasted;
			}
			if (aBlasted > 0)
				std::fprintf(stderr, "[PVZ-MOD] cherry bomb blasted %d armor(s)\n", aBlasted);
		}

		mApp->AddPvzpParticle(aPosX, aPosY, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_POWIE);
		mBoard->ShakeBoard(3, -4);

		Die();
		break;
	}
	case SeedType::SEED_DOOMSHROOM:
	{
		mApp->PlaySample(SOUND_DOOMSHROOM);

		mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, 250, 3, true, aDamageRangeFlags);
		KillAllPlantsNearDoom();

		mApp->AddPvzpParticle(aPosX, aPosY, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_DOOM);
		mBoard->AddACrater(mPlantCol, mRow)->mGridItemCounter = 18000;
		mBoard->ShakeBoard(3, -4);

		Die();
		break;
	}
	case SeedType::SEED_JALAPENO:
	{
		mApp->PlayFoley(FoleyType::FOLEY_JALAPENO_IGNITE);
		mApp->PlayFoley(FoleyType::FOLEY_JUICY);

		mBoard->DoFwoosh(mRow);
		mBoard->ShakeBoard(3, -4);

		// [PVZ-MOD] 火爆辣椒烧掉整列的地面防具
		if (ModConfig::JALAPENO_BURN_ARMOR_DAMAGE > 0)
		{
			int aBurned = 0;
			for (GridItem* aItem : mBoard->mGridItems)
			{
				if (aItem == nullptr || aItem->mDead)
					continue;
				if (aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_CONE &&
					aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_BUCKET)
					continue;
				if (aItem->mGridY != mRow)
					continue;
				mBoard->ModDamageDroppedArmor(aItem, ModConfig::JALAPENO_BURN_ARMOR_DAMAGE);
				++aBurned;
			}
			if (aBurned > 0)
				std::fprintf(stderr, "[PVZ-MOD] jalapeno burned %d armor(s) for %d damage\n",
					aBurned, ModConfig::JALAPENO_BURN_ARMOR_DAMAGE);
		}

		BurnRow(mRow);
		mBoard->mIceTimer[mRow] = 20;

		Die();
		break;
	}
	case SeedType::SEED_UMBRELLA:
	{
		if (mState != PlantState::STATE_UMBRELLA_TRIGGERED && mState != PlantState::STATE_UMBRELLA_REFLECTING)
		{
			mState = PlantState::STATE_UMBRELLA_TRIGGERED;
			mStateCountdown = 5;

			PlayBodyReanim("anim_block", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 22.0f);
		}

		break;
	}
	case SeedType::SEED_ICESHROOM:
	{
		mApp->PlayFoley(FoleyType::FOLEY_FROZEN);
		IceZombies();
		mApp->AddPvzpParticle(aPosX, aPosY, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_ICE_TRAP);

		Die();
		break;
	}
	case SeedType::SEED_POTATOMINE:
	{
		aPosX = mX + mWidth / 2 - 20;
		aPosY = mY + mHeight / 2;

		mApp->PlaySample(SOUND_POTATO_MINE);
		// [PVZ-MOD] 3x3 blast (original was a single cell)
		int aBlastRadius = ModConfig::POTATOMINE_BLAST_RADIUS > 0 ? ModConfig::POTATOMINE_BLAST_RADIUS : 60;
		int aBlastRowRange = ModConfig::POTATOMINE_BLAST_RADIUS > 0 ? 1 : 0;
		if (mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, aBlastRadius, aBlastRowRange, true, aDamageRangeFlags) >= 1)
			ReportAchievement::GiveAchievement(mApp, Spudow, true);

		// [PVZ-MOD] 土豆雷爆炸 3x3 内的地面防具（可摧毁防具）
		if (ModConfig::POTATOMINE_ARMOR_BLAST > 0)
		{
			int aBlasted = 0;
			for (GridItem* aItem : mBoard->mGridItems)
			{
				if (aItem == nullptr || aItem->mDead)
					continue;
				if (aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_CONE &&
					aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_BUCKET)
					continue;
				if (std::abs(aItem->mGridX - mPlantCol) > 1 || std::abs(aItem->mGridY - mRow) > 1)
					continue;
				mBoard->ModDamageDroppedArmor(aItem, ModConfig::POTATOMINE_ARMOR_DAMAGE);
				++aBlasted;
			}
			if (aBlasted > 0)
				std::fprintf(stderr, "[PVZ-MOD] potato mine blasted %d armor(s)\n", aBlasted);
		}

		// [PVZ-MOD] 土豆雷爆炸掉阳光
		if (ModConfig::POTATOMINE_SUN_ON_EXPLODE > 0)
		{
			mBoard->ModDropSunCoins(aPosX, aPosY, ModConfig::POTATOMINE_SUN_ON_EXPLODE);
		}

		int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
		mApp->AddPvzpParticle(aPosX + 20.0f, aPosY, aRenderPosition, ParticleEffect::PARTICLE_POTATO_MINE);
		mBoard->ShakeBoard(3, -4);

		Die();
		break;
	}
	case SeedType::SEED_INSTANT_COFFEE:
	{
		Plant* aPlant = mBoard->GetTopPlantAt(mPlantCol, mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
		if (aPlant && aPlant->mIsAsleep)
		{
			aPlant->mWakeUpCounter = 100;
			if (ModConfig::COFFEEBEAN_SPEEDUP_GROW > 0)
			{
				std::fprintf(stderr, "[PVZ-MOD] coffee bean woke the mushroom at (%d, %d)\n", mPlantCol, mRow);
			}
		}
		// [PVZ-MOD] 咖啡豆还能加快蘑菇生长：阳光菇 / 小喷菇直接跳过一段成长计时
		if (ModConfig::COFFEEBEAN_SPEEDUP_GROW > 0 && aPlant != nullptr && !aPlant->mModGrown &&
			(aPlant->mSeedType == SeedType::SEED_SUNSHROOM || aPlant->mSeedType == SeedType::SEED_PUFFSHROOM))
		{
			int aBefore = aPlant->mModGrowTimer;
			aPlant->mModGrowTimer += ModConfig::COFFEEBEAN_GROW_JUMP;
			std::fprintf(stderr, "[PVZ-MOD] coffee bean sped up mushroom growth at (%d, %d): %d -> %d\n",
				mPlantCol, mRow, aBefore, aPlant->mModGrowTimer);
		}

		mState = PlantState::STATE_DOINGSPECIAL;
		PlayBodyReanim("anim_crumble", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 22.0f);
		mApp->PlayFoley(FoleyType::FOLEY_COFFEE);

		break;
	}
	default:
		break;
	}
}

void Plant::ImitaterMorph()
{
	// [PVZ-MOD] 模仿者不再变成植物，而是掉一张该植物的 125 阳光复制卡
	SeedType aCopyType = mImitaterType;
	if (aCopyType != SeedType::SEED_NONE && ModConfig::IMITATER_COPY > 0)
	{
		Coin* aCard = mBoard->AddCoin(
			static_cast<int>(mX + 40.0f), static_cast<int>(mY + 40.0f),
			CoinType::COIN_USABLE_SEED_PACKET, CoinMotion::COIN_MOTION_FROM_PLANT);
		if (aCard != nullptr)
		{
			aCard->mUsableSeedType = aCopyType;
			aCard->mModCardKind = 4;
			aCard->mModCardCost = ModConfig::IMITATER_CARD_COST;
			aCard->mModUsableMerged = mModMerged;
			aCard->mModUsableMergedBase = mModMergedBase;
			aCard->mModUsableCobMortar = mModCobMortar;
		}
		std::fprintf(stderr, "[PVZ-MOD] imitater morph dropped copy card for seed %d (merged=%d base=%d mortar=%d)\n",
			(int)aCopyType, mModMerged ? 1 : 0, (int)mModMergedBase, mModCobMortar ? 1 : 0);
	}
	Die();
}

void Plant::UpdateImitater()
{
	if (mState != PlantState::STATE_IMITATER_MORPHING)
	{
		if (mStateCountdown == 0)
		{
			mState = PlantState::STATE_IMITATER_MORPHING;
			PlayBodyReanim("anim_explode", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 26.0f);
		}
	}
	else
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->ShouldTriggerTimedEvent(0.8f))
		{
			mApp->AddPvzpParticle(mX + 40, mY + 40, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_IMITATER_MORPH);
		}
		if (aBodyReanim->mLoopCount > 0)
		{
			ImitaterMorph();
		}
	}
}

void Plant::CobCannonFire(int theTargetX, int theTargetY)
{
	PVZP_ASSERT(mState == PlantState::STATE_COBCANNON_READY);

	mState = PlantState::STATE_COBCANNON_FIRING;
	mShootingCounter = 206;
	PlayBodyReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);

	mTargetX = theTargetX - 47.0f;
	mTargetY = theTargetY;

	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("CobCannon_Cob");
	aTrackInstance->mTrackColor = Color::White;
}

void Plant::FireGloomPuffs()
{
	// 8 个方向：0°,45°,...,315°，射程恰好一格（80px），超过即消失。
	// 八方向弹以植物车身中心为圆心；玉米炮/射手的 mX+40/mY-20 是嘴部位置，
	// 忧郁菇这里要向下移到身体中心，否则合并大喷菇时相对范围伤害云会偏右上方。
	const float aOriginX = mX + 40.0f;
	const float aOriginY = mY + 40.0f;
	for (int i = 0; i < ModConfig::GLOOMSHROOM_PUFF_DIRECTIONS; i++)
	{
		float aAngle = (2.0f * PI * i) / ModConfig::GLOOMSHROOM_PUFF_DIRECTIONS;
		float aDirX = std::cos(aAngle);
		float aDirY = std::sin(aAngle);
		Projectile* aPuff = mBoard->AddProjectile(static_cast<int>(aOriginX), static_cast<int>(aOriginY),
			mRenderOrder, mRow, ProjectileType::PROJECTILE_PUFF);
		aPuff->mMotionType = ProjectileMotion::MOTION_STAR;
		aPuff->mVelX = aDirX * ModConfig::GLOOMSHROOM_PUFF_SPEED;
		aPuff->mVelY = aDirY * ModConfig::GLOOMSHROOM_PUFF_SPEED;
		aPuff->mPosZ = 0.0f;
		aPuff->mVelZ = 0.0f;
		aPuff->mAccZ = 0.0f;
		aPuff->mProjectileAge = 1;
		aPuff->mModGloomPuff = true;
		aPuff->mModGloomPuffStartX = aOriginX;
		aPuff->mModGloomPuffStartY = aOriginY;
		aPuff->mModPrecise = true;
		aPuff->mDamageRangeFlags = 127;
	}
	std::fprintf(stderr, "[PVZ-MOD] gloomshroom fired 8 directional puffs\n");
}

void Plant::Fire(Zombie* theTargetZombie, int theRow, PlantWeapon thePlantWeapon)
{
	// [PVZ-MOD] gatling pea merged on fume-shroom inherits the fume attack (row area + armor damage)
	if (mSeedType == SeedType::SEED_GATLINGPEA && mModMerged && mModMergedBase == SeedType::SEED_FUMESHROOM)
	{
		int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
		for (int aPuff = 0; aPuff < 6; aPuff++)
			mApp->AddPvzpParticle(mX + 60 + aPuff * 60, mY + 31, aRenderPosition, ParticleEffect::PARTICLE_FUMECLOUD);
		DoRowAreaDamage(20, 2U);
		if (ModConfig::FUMESHROOM_ARMOR_DAMAGE > 0)
		{
			for (GridItem* aItem : mBoard->mGridItems)
			{
				if (aItem == nullptr || aItem->mGridY != mRow)
					continue;
				if (aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_CONE &&
					aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_BUCKET)
					continue;
				if (aItem->mPosX < mX + 20.0f || aItem->mPosX > mX + 300.0f)
					continue;
				mBoard->ModDamageDroppedArmor(aItem, ModConfig::FUMESHROOM_ARMOR_DAMAGE);
			}
		}
		mApp->PlayFoley(FoleyType::FOLEY_FUME);
		std::fprintf(stderr, "[PVZ-MOD] gatling fume inherited attack (row %d)\n", mRow);
		return;
	}
	if (mSeedType == SeedType::SEED_FUMESHROOM)
	{
		DoRowAreaDamage(20, 2U);
		// [PVZ-MOD] fume-shroom also damages dropped armor in its row (bucket gets knocked back)
		if (ModConfig::FUMESHROOM_ARMOR_DAMAGE > 0)
		{
			for (GridItem* aItem : mBoard->mGridItems)
			{
				if (aItem == nullptr || aItem->mGridY != mRow)
					continue;
				if (aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_CONE &&
					aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_BUCKET)
					continue;
				if (aItem->mPosX < mX + 20.0f || aItem->mPosX > mX + 300.0f)
					continue;
				mBoard->ModDamageDroppedArmor(aItem, ModConfig::FUMESHROOM_ARMOR_DAMAGE);
			}
		}
		mApp->PlayFoley(FoleyType::FOLEY_FUME);
		return;
	}
	// [PVZ-MOD] 忧郁菇：单独种植时只喷 8 方向短射程小喷菇弹；合并大喷菇时
	// 同时保留原版 3×3 范围伤害并喷 8 方向弹；合并其他基底时仍走继承子弹逻辑。
	bool aGloomMerged = ModConfig::PURPLE_CARD_MERGE > 0 && mSeedType == SeedType::SEED_GLOOMSHROOM &&
		mModMerged && mModMergedBase != SeedType::SEED_NONE;
	bool aGloomFumeBase = aGloomMerged && mModMergedBase == SeedType::SEED_FUMESHROOM;
	if (mSeedType == SeedType::SEED_GLOOMSHROOM && !mModMerged)
	{
		FireGloomPuffs();
		return;
	}
	if (mSeedType == SeedType::SEED_GLOOMSHROOM && aGloomFumeBase)
	{
		DoRowAreaDamage(20, 2U);
		FireGloomPuffs();
		return;
	}
	if (mSeedType == SeedType::SEED_STARFRUIT)
	{
		// [PVZ-MOD] 杨桃：每次攻击掉阳光（原版这里直接 StarFruitFire() 返回）
		if (ModConfig::STARFRUIT_SUN_PER_ATTACK > 0 && mApp->mGameMode != GameMode::GAMEMODE_INTRO)
		{
			std::fprintf(stderr, "[PVZ-MOD] starfruit attacked: dropping %d sun\n", ModConfig::STARFRUIT_SUN_PER_ATTACK);
			mBoard->ModDropSunCoins(mX, mY, ModConfig::STARFRUIT_SUN_PER_ATTACK);
		}
		StarFruitFire();
		return;
	}

	// 改版：射手类每攻击一次在自身位置掉阳光（可捡，与向日葵同款掉落）。
	// 片头动画板（GAMEMODE_INTRO）里的射手不参与掉落，避免过场动画冒出阳光。
	{
		int aSunPerAttack = 0;
		const char* aPlantLabel = nullptr;
		if (mSeedType == SeedType::SEED_PEASHOOTER)
		{
			aSunPerAttack = ModConfig::PEASHOOTER_SUN_PER_ATTACK;
			aPlantLabel = "peashooter";
		}
		if (aSunPerAttack > 0 && mApp->mGameMode != GameMode::GAMEMODE_INTRO)
		{
			int aSunCoins = aSunPerAttack / 25;
			if (aSunCoins < 1)
				aSunCoins = 1;
			for (int i = 0; i < aSunCoins; i++)
				mBoard->AddCoin(mX, mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
			std::fprintf(stderr, "[PVZ-MOD] %s attacked: spawned %d sun coin(s) (+%d sun when collected)\n",
				aPlantLabel, aSunCoins, aSunCoins * 25);
		}
	}

	// [PVZ-MOD] 机枪射手合并后：每次开火掉阳光币
	if (ModConfig::PURPLE_CARD_MERGE > 0 && ModConfig::GATLING_MERGE_COIN_PER_SHOT > 0
		&& mSeedType == SeedType::SEED_GATLINGPEA && mModMerged
		&& mModMergedBase == SeedType::SEED_PEASHOOTER)
	{
		for (int aCoin = 0; aCoin < ModConfig::GATLING_MERGE_COIN_PER_SHOT; aCoin++)
		{
			mBoard->AddCoin(mX + 10 - aCoin * 14, mY + 10, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
		}
	}
	ProjectileType aProjectileType;
	switch (mSeedType)
	{
	case SeedType::SEED_PEASHOOTER:
	case SeedType::SEED_REPEATER:
	case SeedType::SEED_THREEPEATER:
	case SeedType::SEED_SPLITPEA:
	case SeedType::SEED_GATLINGPEA:
	case SeedType::SEED_LEFTPEATER:
		aProjectileType = ProjectileType::PROJECTILE_PEA;
		break;
	case SeedType::SEED_SNOWPEA:
		aProjectileType = ProjectileType::PROJECTILE_SNOWPEA;
		break;
	case SeedType::SEED_PUFFSHROOM:
	case SeedType::SEED_SCAREDYSHROOM:
	case SeedType::SEED_SEASHROOM:
	case SeedType::SEED_GLOOMSHROOM:   // 合并后才会走到这里；未合并的忧郁菇仍走上面的范围伤害
		aProjectileType = ProjectileType::PROJECTILE_PUFF;
		break;
	case SeedType::SEED_CACTUS:
	case SeedType::SEED_CATTAIL:
		aProjectileType = ProjectileType::PROJECTILE_SPIKE;
		break;
	case SeedType::SEED_CABBAGEPULT:
		aProjectileType = ProjectileType::PROJECTILE_CABBAGE;
		break;
	case SeedType::SEED_KERNELPULT:
		aProjectileType = ProjectileType::PROJECTILE_KERNEL;
		break;
	case SeedType::SEED_MELONPULT:
		aProjectileType = ProjectileType::PROJECTILE_MELON;
		break;
	case SeedType::SEED_WINTERMELON:
		aProjectileType = ProjectileType::PROJECTILE_WINTERMELON;
		break;
	case SeedType::SEED_COBCANNON:
		aProjectileType = ProjectileType::PROJECTILE_COBBIG;
		break;
	default:
		PVZP_ASSERT(false);
		break;
	}
	if (mSeedType == SeedType::SEED_KERNELPULT && thePlantWeapon == PlantWeapon::WEAPON_SECONDARY)
	{
		aProjectileType = ProjectileType::PROJECTILE_BUTTER;
	}

	// [PVZ-MOD] 紫卡合并：机枪射手/忧郁菇/香蒲继承基底植物的子弹。
	// 玉米炮的加农炮形态不继承；但单格迫击炮形态会把炮弹落点炸成多个基底子弹。
	bool aMergedPult = false;
	bool aCobMortarPayload = false;
	bool aCobCannonPayload = false;
	int aCobPayloadCount = 0;

	if (ModConfig::PURPLE_CARD_MERGE > 0 && mSeedType == SeedType::SEED_COBCANNON
		&& mModMerged && mModMergedBase != SeedType::SEED_NONE)
	{
		int aBaseDamage = 20;
		if (mModMergedBase == SeedType::SEED_CABBAGEPULT)
			aBaseDamage = gProjectileDefinition[static_cast<int>(ProjectileType::PROJECTILE_CABBAGE)].mDamage;
		else if (mModMergedBase == SeedType::SEED_MELONPULT)
			aBaseDamage = gProjectileDefinition[static_cast<int>(ProjectileType::PROJECTILE_MELON)].mDamage;
		else if (mModMergedBase == SeedType::SEED_KERNELPULT)
			aBaseDamage = gProjectileDefinition[static_cast<int>(ProjectileType::PROJECTILE_BUTTER)].mDamage;
		int aCobDamage = gProjectileDefinition[static_cast<int>(ProjectileType::PROJECTILE_COBBIG)].mDamage;
		if (mModCobMortar)
		{
			aCobPayloadCount = std::max(1, (aCobDamage + aBaseDamage - 1) / aBaseDamage);
			aCobMortarPayload = true;
			std::fprintf(stderr, "[PVZ-MOD] cob mortar payload armed: base %d count %d (shell %d / base %d)\n",
				static_cast<int>(mModMergedBase), aCobPayloadCount, aCobDamage, aBaseDamage);
		}
		else
		{
			// [PVZ-MOD] 加农炮：原版玉米炮的即死爆炸 + 基底散射弹
			aCobPayloadCount = ModConfig::COBCANNON_CANNON_PAYLOAD_COUNT;
			aCobCannonPayload = true;
			std::fprintf(stderr, "[PVZ-MOD] cob cannon payload armed: base %d scatter %d (vanilla explosion)\n",
				static_cast<int>(mModMergedBase), aCobPayloadCount);
		}
	}
	if (ModConfig::PURPLE_CARD_MERGE > 0 && mSeedType != SeedType::SEED_COBCANNON &&
		mModMergedBase != SeedType::SEED_NONE)
	{
		ProjectileType aInherited = aProjectileType;
		switch (mModMergedBase)
		{
		case SeedType::SEED_PEASHOOTER:
		case SeedType::SEED_REPEATER:
		case SeedType::SEED_LEFTPEATER:
		case SeedType::SEED_THREEPEATER:
		case SeedType::SEED_SPLITPEA:      aInherited = ProjectileType::PROJECTILE_PEA; break;
		case SeedType::SEED_SNOWPEA:       aInherited = ProjectileType::PROJECTILE_SNOWPEA; break;
		case SeedType::SEED_PUFFSHROOM:
		case SeedType::SEED_SCAREDYSHROOM:
		case SeedType::SEED_SEASHROOM:     aInherited = ProjectileType::PROJECTILE_PUFF; break;
		case SeedType::SEED_FUMESHROOM:    aInherited = ProjectileType::PROJECTILE_PEA; break;
		case SeedType::SEED_CABBAGEPULT:   aInherited = ProjectileType::PROJECTILE_CABBAGE; aMergedPult = true; break;
		case SeedType::SEED_KERNELPULT:    aInherited = ProjectileType::PROJECTILE_KERNEL;  aMergedPult = true; break;
		case SeedType::SEED_MELONPULT:     aInherited = ProjectileType::PROJECTILE_MELON;   aMergedPult = true; break;
		default: break;
		}
		if (aInherited != aProjectileType)
		{
			aProjectileType = aInherited;
			std::fprintf(stderr, "[PVZ-MOD] merged plant fires inherited projectile %d (base %d)\n",
				(int)aProjectileType, (int)mModMergedBase);
		}
	}
	// [PVZ-MOD] gatling merged on kernel-pult also rolls butter, like a normal kernel-pult
	if (mSeedType == SeedType::SEED_GATLINGPEA && mModMerged && mModMergedBase == SeedType::SEED_KERNELPULT && Sexy::Rand(4) == 0)
	{
		aProjectileType = ProjectileType::PROJECTILE_BUTTER;
		std::fprintf(stderr, "[PVZ-MOD] gatling kernel-pult fired butter\n");
	}
	if (aGloomMerged)
	{
		std::fprintf(stderr, "[PVZ-MOD] merged gloom-shroom volley: projectile %d (base %d)\n",
			(int)aProjectileType, (int)mModMergedBase);
	}

	// [PVZ-MOD] 海蘑菇：每次攻击回血
	if (mSeedType == SeedType::SEED_SEASHROOM && ModConfig::SEASHROOM_HEAL_PER_SHOT > 0)
	{
		int aBefore = mPlantHealth;
		mPlantHealth = std::min(mPlantHealth + ModConfig::SEASHROOM_HEAL_PER_SHOT, mPlantMaxHealth);
		std::fprintf(stderr, "[PVZ-MOD] seashroom healed %d -> %d/%d\n", aBefore, mPlantHealth, mPlantMaxHealth);
	}
	mApp->PlayFoley(FoleyType::FOLEY_THROW);
	if (mSeedType == SeedType::SEED_SNOWPEA || mSeedType == SeedType::SEED_WINTERMELON)
	{
		mApp->PlayFoley(FoleyType::FOLEY_SNOW_PEA_SPARKLES);
	}
	else if (mSeedType == SeedType::SEED_PUFFSHROOM || mSeedType == SeedType::SEED_SCAREDYSHROOM || mSeedType == SeedType::SEED_SEASHROOM)
	{
		mApp->PlayFoley(FoleyType::FOLEY_PUFF);
	}

	int aOriginX = mX + 40;
	int aOriginY = mY - 20;
	if (mSeedType == SeedType::SEED_PUFFSHROOM)
	{
		aOriginX = mX + 40;
		aOriginY = mY + 40;
	}
	else if (mSeedType == SeedType::SEED_SEASHROOM)
	{
		aOriginX = mX + 45;
		aOriginY = mY + 63;
	}
	else if (mSeedType == SeedType::SEED_CABBAGEPULT)
	{
		aOriginX = mX + 5;
		aOriginY = mY - 12;
	}
	else if (mSeedType == SeedType::SEED_MELONPULT || mSeedType == SeedType::SEED_WINTERMELON)
	{
		aOriginX = mX + 25;
		aOriginY = mY - 46;
	}
	else if (mSeedType == SeedType::SEED_CATTAIL)
	{
		aOriginX = mX + 20;
		aOriginY = mY - 3;
	}
	else if (mSeedType == SeedType::SEED_KERNELPULT && thePlantWeapon == PlantWeapon::WEAPON_PRIMARY)
	{
		aOriginX = mX + 19;
		aOriginY = mY - 37;
	}
	else if (mSeedType == SeedType::SEED_KERNELPULT && thePlantWeapon == PlantWeapon::WEAPON_SECONDARY)
	{
		aOriginX = mX + 12;
		aOriginY = mY - 56;
	}
	else if (mSeedType == SeedType::SEED_PEASHOOTER || mSeedType == SeedType::SEED_SNOWPEA || mSeedType == SeedType::SEED_REPEATER)
	{
		int aOffsetX, aOffsetY;
		GetPeaHeadOffset(aOffsetX, aOffsetY);
		aOriginX = mX + aOffsetX + 24;
		aOriginY = mY + aOffsetY - 33;
	}
	else if (mSeedType == SeedType::SEED_LEFTPEATER)
	{
		int aOffsetX, aOffsetY;
		GetPeaHeadOffset(aOffsetX, aOffsetY);
		aOriginX = mX - aOffsetX + 27;
		aOriginY = mY + aOffsetY - 33;
	}
	else if (mSeedType == SeedType::SEED_GATLINGPEA)
	{
		int aOffsetX, aOffsetY;
		GetPeaHeadOffset(aOffsetX, aOffsetY);
		aOriginX = mX + aOffsetX + 34;
		aOriginY = mY + aOffsetY - 33;
	}
	else if (mSeedType == SeedType::SEED_SPLITPEA)
	{
		int aOffsetX, aOffsetY;
		GetPeaHeadOffset(aOffsetX, aOffsetY);
		aOriginY = mY + aOffsetY - 33;

		if (thePlantWeapon == PlantWeapon::WEAPON_SECONDARY)
		{
			aOriginX = mX + aOffsetX - 64;
		}
		else
		{
			aOriginX = mX + aOffsetX + 24;
		}
	}
	else if (mSeedType == SeedType::SEED_THREEPEATER)
	{
		// [PVZ-MOD] 三颗追踪豌豆从同一个位置射出，靠 homing 分别追不同行的僵尸。
		aOriginX = mX + 45;
		aOriginY = mY + 10;
	}
	else if (mSeedType == SeedType::SEED_SCAREDYSHROOM)
	{
		aOriginX = mX + 29;
		aOriginY = mY + 21;
	}
	else if (mSeedType == SeedType::SEED_CACTUS)
	{
		if (thePlantWeapon == PlantWeapon::WEAPON_PRIMARY)
		{
			aOriginX = mX + 93;
			aOriginY = mY - 50;
		}
		else
		{
			aOriginX = mX + 70;
			aOriginY = mY + 23;
		}
	}
	else if (mSeedType == SeedType::SEED_CATTAIL)
	{
		aOriginX = mX + 20;
		aOriginY = mY - 3;
	}
	else if (mSeedType == SeedType::SEED_COBCANNON)
	{
		aOriginX = mX - 44;
		aOriginY = mY - 184;
	}
	else
	{
		aOriginX = mX + 10;
		aOriginY = mY + 5;
	}
	if (mBoard->GetFlowerPotAt(mPlantCol, mRow))
	{
		aOriginY -= 5;
	}

	if (mSeedType == SeedType::SEED_SNOWPEA)
	{
		int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN_MOWER, mRow, 1);
		mApp->AddPvzpParticle(aOriginX + 8, aOriginY + 13, aRenderPosition, ParticleEffect::PARTICLE_SNOWPEA_PUFF);
	}
	else if (mSeedType == SeedType::SEED_PUFFSHROOM)
	{
		int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN_MOWER, mRow, 1);
		mApp->AddPvzpParticle(aOriginX + 18, aOriginY + 13, aRenderPosition, ParticleEffect::PARTICLE_PUFFSHROOM_MUZZLE);
	}
	else if (mSeedType == SeedType::SEED_SCAREDYSHROOM)
	{
		int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN_MOWER, mRow, 1);
		mApp->AddPvzpParticle(aOriginX + 27, aOriginY + 13, aRenderPosition, ParticleEffect::PARTICLE_PUFFSHROOM_MUZZLE);
	}

	Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder - 1, theRow, aProjectileType);
	if (aCobMortarPayload || aCobCannonPayload)
	{
		aProjectile->mModCobPayload = true;
		aProjectile->mModCobCannonPayload = aCobCannonPayload;
		aProjectile->mModPayloadBase = mModMergedBase;
		aProjectile->mModPayloadCount = aCobPayloadCount;
	}
	if (aCobCannonPayload)
	{
		// [PVZ-MOD] 加农炮炮弹外观保持玉米炮弹，不换成基底弹药；只有散射弹是基底弹。
		std::fprintf(stderr, "[PVZ-MOD] cob cannon shell (visual = corn cob, vanilla explosion)\n");
	}
	// [PVZ-MOD] stacked repeater: precise (body damage through helmets) / precise three-lane
	if (mSeedType == SeedType::SEED_REPEATER && ModConfig::REPEATER_PRECISE > 0)
	{
		aProjectile->mModPrecise = true;
		if (mModMerged && mModMergedBase == SeedType::SEED_THREEPEATER && ModConfig::REPEATER_THREE_BURST > 0)
		{
			// [PVZ-MOD] 三线基底：一次攻击连续射出 3 枚跟踪精确弹，不再向上下行散射。
			// 先移除上面按普通双发生成的那一颗，否则一次攻击会变成 4 颗。
			aProjectile->Die();
			int aFlags = GetDamageRangeFlags(thePlantWeapon);
			Zombie* aHomingTarget = FindHomingTarget(theRow, aFlags);
			for (int aShot = 0; aShot < ModConfig::REPEATER_THREE_BURST; aShot++)
			{
				Projectile* aBurst = mBoard->AddProjectile(aOriginX + aShot * 18.0f, aOriginY, mRenderOrder - 1, theRow, aProjectileType);
				aBurst->mDamageRangeFlags = aFlags;
				aBurst->mModPrecise = true;
				aBurst->mMotionType = ProjectileMotion::MOTION_HOMING;
				aBurst->mModRehome = true;
				aBurst->mModHomingSpeed = ModConfig::THREEPEATER_HOMING_SPEED;
				if (aHomingTarget != nullptr)
					aBurst->mTargetZombieID = mBoard->ZombieGetID(aHomingTarget);
				else
					aBurst->mVelX = 3.33f;  // 没有可追踪目标时至少向前飞，不能停在原地
			}
			std::fprintf(stderr, "[PVZ-MOD] merged repeater threepeater burst: 3 homing precise\n");
		}
		else if (mModMerged && mModMergedBase != SeedType::SEED_NONE)
		{
			// [PVZ-MOD] 合并到其他豌豆类基底：每次射击同时打出两颗精确弹。
			Projectile* aExtra = mBoard->AddProjectile(aOriginX + 12.0f, aOriginY, mRenderOrder - 1, theRow, aProjectileType);
			aExtra->mDamageRangeFlags = GetDamageRangeFlags(thePlantWeapon);
			aExtra->mModPrecise = true;
			std::fprintf(stderr, "[PVZ-MOD] merged repeater double precise shot (base %d)\n", (int)mModMergedBase);
		}
		if (mModStackedOnPeashooter)
		{
			std::fprintf(stderr, "[PVZ-MOD] precise repeater fired (peashooter stack)\n");
		}
		else if (mModStackedOnThreepeater)
		{
			std::fprintf(stderr, "[PVZ-MOD] precise three-lane repeater fired (row %d)\n", theRow);
			if (ModConfig::REPEATER_STACK_THREE_LANES > 0)
			{
				for (int aRowDelta = -1; aRowDelta <= 1; aRowDelta += 2)
				{
					int aTargetRow = mRow + aRowDelta;
					if (aTargetRow < 0 || aTargetRow >= MAX_GRID_SIZE_Y)
						continue;
					Projectile* aSide = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder - 1, aTargetRow, aProjectileType);
					aSide->mDamageRangeFlags = GetDamageRangeFlags(thePlantWeapon);
					aSide->mModPrecise = true;
				}
			}
		}
	}
	// [PVZ-MOD] cabbage-pult throw limit: after N throws the plant dies
	if (mSeedType == SeedType::SEED_CABBAGEPULT && ModConfig::CABBAGEPULT_THROW_LIMIT > 0)
	{
		++mModThrowCount;
		if (mModThrowCount >= ModConfig::CABBAGEPULT_THROW_LIMIT)
		{
			std::fprintf(stderr, "[PVZ-MOD] cabbage-pult reached throw limit (%d) and dies\n",
				ModConfig::CABBAGEPULT_THROW_LIMIT);
			Die();
		}
	}

	// [PVZ-MOD] grown puff-shroom fires a burst of extra spores
	if (mSeedType == SeedType::SEED_PUFFSHROOM && mModGrown && ModConfig::PUFFSHROOM_GROWN_BURST > 0)
	{
		for (int i = 0; i < ModConfig::PUFFSHROOM_GROWN_BURST; i++)
		{
			Projectile* aExtra = mBoard->AddProjectile(aOriginX, aOriginY - 20.0f * (i + 1), mRenderOrder - 1, theRow, aProjectileType);
			aExtra->mDamageRangeFlags = GetDamageRangeFlags(thePlantWeapon);
		}
	}

	aProjectile->mDamageRangeFlags = GetDamageRangeFlags(thePlantWeapon);

	// [PVZ-MOD] 机枪射手合并三线射手：每发都是可跨行追踪的精确弹。
	if (mSeedType == SeedType::SEED_GATLINGPEA && mModMerged &&
		mModMergedBase == SeedType::SEED_THREEPEATER && ModConfig::THREEPEATER_HOMING > 0)
	{
		aProjectile->mMotionType = ProjectileMotion::MOTION_HOMING;
		aProjectile->mModRehome = true;
		aProjectile->mModPrecise = true;
		aProjectile->mModHomingSpeed = ModConfig::THREEPEATER_HOMING_SPEED;
		Zombie* aHomingTarget = FindHomingTarget(mRow, aProjectile->mDamageRangeFlags);
		if (aHomingTarget != nullptr)
			aProjectile->mTargetZombieID = mBoard->ZombieGetID(aHomingTarget);
		else
			aProjectile->mVelX = 3.33f;
		std::fprintf(stderr, "[PVZ-MOD] gatling threepeater homing shot\n");
	}

	if (mSeedType == SeedType::SEED_CABBAGEPULT || mSeedType == SeedType::SEED_KERNELPULT ||
		mSeedType == SeedType::SEED_MELONPULT || mSeedType == SeedType::SEED_WINTERMELON || aMergedPult)
	{
		float aRangeX, aRangeY;
		if (theTargetZombie)
		{
			Rect aZombieRect = theTargetZombie->GetZombieRect();
			aRangeX = theTargetZombie->ZombieTargetLeadX(50.0f) - aOriginX - 30.0f;
			aRangeY = aZombieRect.mY - aOriginY;

			if (theTargetZombie->mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING)
			{
				aRangeX -= 60.0f;
			}
			if (theTargetZombie->mZombieType == ZombieType::ZOMBIE_POGO && theTargetZombie->mHasObject)
			{
				aRangeX -= 60.0f;
			}
			if (theTargetZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
			{
				aRangeX -= 40.0f;
			}
			if (theTargetZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
			{
				aRangeY = mBoard->GridToPixelY(8, mRow) - aOriginY;
			}
		}
		else
		{
			aRangeX = 700.0f - aOriginX;
			aRangeY = 0.0f;
		}
		if (aRangeX < 40.0f)
		{
			aRangeX = 40.0f;
		}

		aProjectile->mMotionType = ProjectileMotion::MOTION_LOBBED;
		aProjectile->mVelX = aRangeX / 120.0f;
		aProjectile->mVelY = 0.0f;
		aProjectile->mVelZ = aRangeY / 120.0f - 7.0f;
		aProjectile->mAccZ = 0.115f;
	}
	else if (mSeedType == SeedType::SEED_THREEPEATER)
	{
		// [PVZ-MOD] batch 8: three homing peas. They can turn up/down/left/right to chase
		// zombies, and prefer zombies without a helmet as targets.
		if (ModConfig::THREEPEATER_HOMING > 0)
		{
			aProjectile->mMotionType = ProjectileMotion::MOTION_HOMING;
			aProjectile->mModRehome = true;
			aProjectile->mModHomingSpeed = ModConfig::THREEPEATER_HOMING_SPEED;
			Zombie* aHomingTarget = FindHomingTarget(theRow, static_cast<int>(aProjectile->mDamageRangeFlags));
			if (aHomingTarget != nullptr)
			{
				aProjectile->mTargetZombieID = mBoard->ZombieGetID(aHomingTarget);
				std::fprintf(stderr, "[PVZ-MOD] homing pea targeted zombie (row %d, x %.0f, helm %d)\n",
					aHomingTarget->mRow, aHomingTarget->mPosX, static_cast<int>(aHomingTarget->mHelmType));
			}
			else
			{
				aProjectile->mVelX = 3.33f;
			}
		}
		else if (theRow < mRow)
		{
			aProjectile->mMotionType = ProjectileMotion::MOTION_THREEPEATER;
			aProjectile->mVelY = -3.0f;
			aProjectile->mShadowY += 80.0f;
		}
		else if (theRow > mRow)
		{
			aProjectile->mMotionType = ProjectileMotion::MOTION_THREEPEATER;
			aProjectile->mVelY = 3.0f;
			aProjectile->mShadowY -= 80.0f;
		}
	}
	else if (mSeedType == SeedType::SEED_PUFFSHROOM || mSeedType == SeedType::SEED_SEASHROOM)
	{
		aProjectile->mMotionType = ProjectileMotion::MOTION_PUFF;
	}
	else if (mSeedType == SeedType::SEED_SPLITPEA && thePlantWeapon == PlantWeapon::WEAPON_SECONDARY)
	{
		aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
	}
	else if (mSeedType == SeedType::SEED_LEFTPEATER)
	{
		aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
	}
	else if (mSeedType == SeedType::SEED_CATTAIL)
	{
		// [PVZ-MOD] cat tail: straight 360-degree infinite-pierce spike, no homing
		aProjectile->mMotionType = ProjectileMotion::MOTION_STAR;
		aProjectile->mModCattailSpike = true;
		aProjectile->mModPierceHitsLeft = 999999;
		aProjectile->mModFirstHitPrecise = false;
		aProjectile->mDamageRangeFlags = 127;
		float aDx = 200.0f;
		float aDy = 0.0f;
		if (theTargetZombie != nullptr)
		{
			Rect aZombieRect = theTargetZombie->GetZombieRect();
			aDx = aZombieRect.mX + aZombieRect.mWidth * 0.5f - aOriginX;
			aDy = aZombieRect.mY + aZombieRect.mHeight * 0.5f - aOriginY;
		}
		float aLen = std::sqrt(aDx * aDx + aDy * aDy);
		if (aLen < 1.0f)
		{
			aDx = 1.0f;
			aDy = 0.0f;
			aLen = 1.0f;
		}
		constexpr float aCattailSpeed = 3.4f;
		aProjectile->mVelX = aDx / aLen * aCattailSpeed;
		aProjectile->mVelY = aDy / aLen * aCattailSpeed;
		aProjectile->mShadowY = aOriginY;
		aProjectile->mRow = mBoard->PixelToGridYKeepOnBoard(aOriginX, aOriginY);
	}
	else if (mSeedType == SeedType::SEED_COBCANNON)
	{
		aProjectile->mVelX = 0.001f;
		aProjectile->mDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
		aProjectile->mMotionType = ProjectileMotion::MOTION_LOBBED;
		aProjectile->mVelY = 0.0f;
		aProjectile->mAccZ = 0.0f;
		aProjectile->mVelZ = -8.0f;
		aProjectile->mCobTargetX = mTargetX - 40;
		aProjectile->mCobTargetRow = mBoard->PixelToGridYKeepOnBoard(mTargetX, mTargetY);
	}
	// [PVZ-MOD] 单格迫击炮齐射：主炮弹已生成，其余目标各补一发载荷炮弹。
	if (aCobMortarPayload && mModCobSalvoCount > 1)
	{
		for (int i = 1; i < mModCobSalvoCount; i++)
		{
			Projectile* aSide = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder - 1,
				theRow, ProjectileType::PROJECTILE_COBBIG);
			aSide->mVelX = 0.001f;
			aSide->mDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
			aSide->mMotionType = ProjectileMotion::MOTION_LOBBED;
			aSide->mVelY = 0.0f;
			aSide->mAccZ = 0.0f;
			aSide->mVelZ = -8.0f;
			aSide->mCobTargetX = static_cast<float>(mModCobSalvoX[i] - 87);
			aSide->mCobTargetRow = mModCobSalvoRow[i];
			aSide->mModCobPayload = true;
			aSide->mModPayloadBase = mModMergedBase;
			aSide->mModPayloadCount = aCobPayloadCount;
			std::fprintf(stderr, "[PVZ-MOD] cob mortar salvo shell %d/%d -> target (%d,row %d)\n",
				i + 1, mModCobSalvoCount, mModCobSalvoX[i], mModCobSalvoRow[i]);
		}
	}
	mModCobSalvoCount = 0;
}

// [PVZ-MOD] batch 8: pick a target for one homing threepeater pea.
// Priority: zombie without a helmet first, then the same row, then the nearest one.
Zombie* Plant::FindHomingTarget(int theRow, int theDamageRangeFlags)
{
	float aBestScore = 1.0e9f;
	Zombie* aBest = nullptr;
	float aPlantX = static_cast<float>(mX);

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead || !aZombie->mHasHead)
		{
			continue;
		}
		if (!aZombie->EffectedByDamage(static_cast<unsigned int>(theDamageRangeFlags)))
		{
			continue;
		}
		if (aZombie->mPosX < aPlantX - 20.0f)
		{
			continue;
		}

		// 无甲优先（权重 4），其次优先本行（权重 1/行），最后取最近的。
		// 这样三颗豌豆会自然散开去打不同行的僵尸，而不是全部集火最近的一只。
		int aScore = 0;
		// [PVZ-MOD] 本行目标优先：有防具也要打，否则三颗弹会全部飞去别的无甲行，
		// 看起来就像“攻击范围内有防具时不发射”。
		if (mSeedType == SeedType::SEED_THREEPEATER && aZombie->mRow != theRow)
		{
			aScore += 100;
		}
		if (ModConfig::THREEPEATER_PREFER_NO_ARMOR > 0 && aZombie->mHelmType != HELMTYPE_NONE)
		{
			aScore += 4;
		}
		aScore += std::abs(aZombie->mRow - theRow);

		float aDist = aZombie->mPosX - aPlantX;
		if (aDist < 0.0f)
		{
			aDist = -aDist;
		}

		float aTotal = static_cast<float>(aScore) + aDist * 0.002f;
		if (aTotal < aBestScore)
		{
			aBestScore = aTotal;
			aBest = aZombie;
		}
	}

	return aBest;
}

Zombie* Plant::FindTargetZombie(int theRow, PlantWeapon thePlantWeapon)
{
	int aDamageRangeFlags = GetDamageRangeFlags(thePlantWeapon);
	Rect aAttackRect = GetPlantAttackRect(thePlantWeapon);
	int aHighestWeight = 0;
	Zombie* aBestZombie = nullptr;

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		int aRowDeviation = aZombie->mRow - theRow;
		if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
		{
			aRowDeviation = 0;
		}

		if (!aZombie->mHasHead || aZombie->IsTangleKelpTarget())
		{
			if (mSeedType == SeedType::SEED_POTATOMINE || mSeedType == SeedType::SEED_CHOMPER || mSeedType == SeedType::SEED_TANGLEKELP)
			{
				continue;
			}
		}

		bool needPortalCheck = false;
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT)
		{
			if (mSeedType == SeedType::SEED_PEASHOOTER || mSeedType == SeedType::SEED_CACTUS || mSeedType == SeedType::SEED_REPEATER)
			{
				needPortalCheck = true;
			}
		}

		if (mSeedType != SeedType::SEED_CATTAIL)
		{
			if (mSeedType == SeedType::SEED_GLOOMSHROOM)
			{
				if (aRowDeviation < -1 || aRowDeviation > 1)
				{
					continue;
				}
			}
			else if (needPortalCheck)
			{
				if (!mBoard->mChallenge->CanTargetZombieWithPortals(this, aZombie))
				{
					continue;
				}
			}
			else if (aRowDeviation)
			{
				continue;
			}
		}

		if (aZombie->EffectedByDamage(aDamageRangeFlags))
		{
			int aExtraRange = 0;

			if (mSeedType == SeedType::SEED_CHOMPER)
			{
				if (aZombie->mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING)
				{
					aAttackRect.mX += 20;
					aAttackRect.mWidth -= 20;
				}

				if (aZombie->mZombiePhase == ZombiePhase::PHASE_POGO_BOUNCING || (aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE && aZombie->mTargetCol == mPlantCol))
				{
					continue;
				}

				if (aZombie->mIsEating || mState == PlantState::STATE_CHOMPER_BITING)
				{
					aExtraRange = 60;
				}
			}

			if (mSeedType == SeedType::SEED_POTATOMINE)
			{
				if ((aZombie->mZombieType == ZombieType::ZOMBIE_POGO && aZombie->mHasObject) ||
					aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
				{
					continue;
				}

				if (aZombie->mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
				{
					aAttackRect.mX += 40;
					aAttackRect.mWidth -= 40;  // classic potato mine quirk; lets pole-vaulters set off the mine ("four pole-vaulters" trick)
				}

				if (aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE && aZombie->mTargetCol != mPlantCol)
				{
					continue;
				}

				if (aZombie->mIsEating)
				{
					aExtraRange = 30;
				}
			}

			if ((mSeedType == SeedType::SEED_EXPLODE_O_NUT && aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT) ||
				(mSeedType == SeedType::SEED_TANGLEKELP && !aZombie->mInPool))
			{
				continue;
			}

			Rect aZombieRect = aZombie->GetZombieRect();
			if (!needPortalCheck && GetRectOverlap(aAttackRect, aZombieRect) < -aExtraRange)
			{
				continue;
			}

			int aWeight = -aZombieRect.mX;
			if (mSeedType == SeedType::SEED_CATTAIL)
			{
				aWeight = -Distance2D(mX + 40.0f, mY + 40.0f, aZombieRect.mX + aZombieRect.mWidth / 2, aZombieRect.mY + aZombieRect.mHeight / 2);
				if (aZombie->IsFlying())
				{
					aWeight += 10000;
				}
			}

			if (aBestZombie == nullptr || aWeight > aHighestWeight)
			{
				aHighestWeight = aWeight;
				aBestZombie = aZombie;
			}
		}
	}

	return aBestZombie;
}

int Plant::DistanceToClosestZombie()
{
	int aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
	Rect aAttackRect = GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
	int aClosestDistance = 1000;

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if (aZombie->mRow == mRow && aZombie->EffectedByDamage(aDamageRangeFlags))
		{
			Rect aZombieRect = aZombie->GetZombieRect();
			int aDistance = -GetRectOverlap(aAttackRect, aZombieRect);
			if (aDistance < aClosestDistance)
			{
				aClosestDistance = std::max(aDistance, 0);
			}
		}
	}

	return aClosestDistance;
}

void Plant::Die()
{
	// [PVZ-MOD] 防具堆被啃掉/铲掉时，一并移除缠绕水草贴图
	if (mModArmorPile && mModPileKelpReanimID >= 0 && mApp != nullptr)
	{
		mApp->RemoveReanimation(static_cast<ReanimationID>(mModPileKelpReanimID));
		mModPileKelpReanimID = -1;
	}

	// [PVZ-MOD] scaredy-shroom drops sun when it dies
	if (mSeedType == SeedType::SEED_SCAREDYSHROOM && ModConfig::SCAREDY_SUN_ON_DEATH > 0 &&
		mApp->mGameMode != GameMode::GAMEMODE_INTRO && IsOnBoard())
	{
		mBoard->ModDropSunCoins(mX, mY, ModConfig::SCAREDY_SUN_ON_DEATH);
		std::fprintf(stderr, "[PVZ-MOD] scaredy-shroom dies: dropped %d sun\n", ModConfig::SCAREDY_SUN_ON_DEATH);
	}
	if (IsOnBoard() && mSeedType == SeedType::SEED_TANGLEKELP)
	{
		Zombie* aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
		if (aZombie)
		{
			aZombie->DieWithLoot();
		}
	}

	mDead = true;
	RemoveEffects();

	if (!Plant::IsFlying(mSeedType) && IsOnBoard())
	{
		GridItem* aLadder = mBoard->GetLadderAt(mPlantCol, mRow);
		if (aLadder)
		{
			aLadder->GridItemDie();
		}
	}

	if (IsOnBoard())
	{
		Plant* aTopPlant = mBoard->GetTopPlantAt(mPlantCol, mRow, PlantPriority::TOPPLANT_BUNGEE_ORDER);
		Plant* aFlowerPot = mBoard->GetFlowerPotAt(mPlantCol, mRow);
		if (aFlowerPot && aTopPlant == aFlowerPot)
		{
			Reanimation* aPotReanim = mApp->ReanimationGet(aFlowerPot->mBodyReanimID);
			aPotReanim->mAnimRate = RandRangeFloat(10.0f, 15.0f);
		}
	}
}

const PlantDefinition& GetPlantDefinition(SeedType theSeedType)
{
	PVZP_ASSERT(gPlantDefs[theSeedType].mSeedType == theSeedType);
	PVZP_ASSERT(theSeedType >= 0 && theSeedType < static_cast<int>(SeedType::NUM_SEED_TYPES));

	return gPlantDefs[theSeedType];
}

int Plant::GetCost(SeedType theSeedType, SeedType theImitaterType)
{
	if (gLawnApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || gLawnApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)
	{
		if (theSeedType == SeedType::SEED_REPEATER)
		{
			return 1000;
		}
		else if (theSeedType == SeedType::SEED_FUMESHROOM)
		{
			return 500;
		}
		else if (theSeedType == SeedType::SEED_TALLNUT)
		{
			return 250;
		}
		else if (theSeedType == SeedType::SEED_BEGHOULED_BUTTON_SHUFFLE)
		{
			return 100;
		}
		else if (theSeedType == SeedType::SEED_BEGHOULED_BUTTON_CRATER)
		{
			return 200;
		}
	}

	switch (theSeedType)
	{
	case SeedType::SEED_SLOT_MACHINE_SUN:           return 0;
	case SeedType::SEED_SLOT_MACHINE_DIAMOND:       return 0;
	case SeedType::SEED_ZOMBIQUARIUM_SNORKLE:       return 100;
	case SeedType::SEED_ZOMBIQUARIUM_TROPHY:        return 1000;
	case SeedType::SEED_ZOMBIE_NORMAL:              return 50;
	case SeedType::SEED_ZOMBIE_TRAFFIC_CONE:        return 75;
	case SeedType::SEED_ZOMBIE_POLEVAULTER:         return 75;
	case SeedType::SEED_ZOMBIE_PAIL:                return 125;
	case SeedType::SEED_ZOMBIE_LADDER:              return 150;
	case SeedType::SEED_ZOMBIE_DIGGER:              return 125;
	case SeedType::SEED_ZOMBIE_BUNGEE:              return 125;
	case SeedType::SEED_ZOMBIE_FOOTBALL:            return 175;
	case SeedType::SEED_ZOMBIE_BALLOON:             return 150;
	case SeedType::SEED_ZOMBIE_SCREEN_DOOR:         return 100;
	case SeedType::SEED_ZOMBONI:                    return 175;
	case SeedType::SEED_ZOMBIE_POGO:                return 200;
	case SeedType::SEED_ZOMBIE_DANCER:              return 350;
	case SeedType::SEED_ZOMBIE_GARGANTUAR:          return 300;
	case SeedType::SEED_ZOMBIE_IMP:                 return 50;
	default:
	{
		if (theSeedType == SeedType::SEED_IMITATER && theImitaterType != SeedType::SEED_NONE)
		{
			const PlantDefinition& aPlantDef = GetPlantDefinition(theImitaterType);
			return aPlantDef.mSeedCost;
		}
		else
		{
			const PlantDefinition& aPlantDef = GetPlantDefinition(theSeedType);
			return aPlantDef.mSeedCost;
		}
	}
	}
}

std::string Plant::GetNameString(SeedType theSeedType, SeedType theImitaterType)
{
	const PlantDefinition& aPlantDef = GetPlantDefinition(theSeedType);
	std::string aName = std::format("[{}]", aPlantDef.mPlantName);
	std::string aTranslatedName(PvzpStringTranslate(aName));

	if (theSeedType == SeedType::SEED_IMITATER && theImitaterType != SeedType::SEED_NONE)
	{
		const PlantDefinition& aImitaterDef = GetPlantDefinition(theImitaterType);
		std::string aImitaterName = std::format("[{}]", aImitaterDef.mPlantName);
		std::string aTranslatedImitaterName(PvzpStringTranslate(aImitaterName));
		return std::format("{} {}", aTranslatedName, aTranslatedImitaterName);
	}

	return aTranslatedName;
}

std::string Plant::GetToolTip(SeedType theSeedType)
{
	const PlantDefinition& aPlantDef = GetPlantDefinition(theSeedType);
	std::string aToolTip = std::format("[{}_TOOLTIP]", aPlantDef.mPlantName);
	return std::string(PvzpStringTranslate(aToolTip));
}

int Plant::GetRefreshTime(SeedType theSeedType, SeedType theImitaterType)
{
	if (Challenge::IsZombieSeedType(theSeedType))
	{
		return 0;
	}

	if (theSeedType == SeedType::SEED_IMITATER && theImitaterType != SeedType::SEED_NONE)
	{
		const PlantDefinition& aPlantDef = GetPlantDefinition(theImitaterType);
		return aPlantDef.mRefreshTime;
	}
	else
	{
		const PlantDefinition& aPlantDef = GetPlantDefinition(theSeedType);
		return aPlantDef.mRefreshTime;
	}
}

bool Plant::IsNocturnal(SeedType theSeedtype)
{
	return
		theSeedtype == SeedType::SEED_PUFFSHROOM ||
		theSeedtype == SeedType::SEED_SEASHROOM ||
		theSeedtype == SeedType::SEED_SUNSHROOM ||
		theSeedtype == SeedType::SEED_FUMESHROOM ||
		theSeedtype == SeedType::SEED_HYPNOSHROOM ||
		theSeedtype == SeedType::SEED_DOOMSHROOM ||
		theSeedtype == SeedType::SEED_ICESHROOM ||
		theSeedtype == SeedType::SEED_MAGNETSHROOM ||
		theSeedtype == SeedType::SEED_SCAREDYSHROOM ||
		theSeedtype == SeedType::SEED_GLOOMSHROOM;
}

bool Plant::IsFungus(SeedType theSeedtype)
{
	return
		theSeedtype == SeedType::SEED_PUFFSHROOM ||
		theSeedtype == SeedType::SEED_SUNSHROOM ||
		theSeedtype == SeedType::SEED_FUMESHROOM ||
		theSeedtype == SeedType::SEED_HYPNOSHROOM ||
		theSeedtype == SeedType::SEED_SCAREDYSHROOM ||
		theSeedtype == SeedType::SEED_ICESHROOM ||
		theSeedtype == SeedType::SEED_DOOMSHROOM ||
		theSeedtype == SeedType::SEED_SEASHROOM ||
		theSeedtype == SeedType::SEED_MAGNETSHROOM ||
		theSeedtype == SeedType::SEED_GLOOMSHROOM;
}

bool Plant::IsAquatic(SeedType theSeedType)
{
	return
		theSeedType == SeedType::SEED_LILYPAD ||
		theSeedType == SeedType::SEED_TANGLEKELP ||
		theSeedType == SeedType::SEED_SEASHROOM ||
		theSeedType == SeedType::SEED_CATTAIL;
}

bool Plant::IsFlying(SeedType theSeedtype)
{
	return theSeedtype == SeedType::SEED_INSTANT_COFFEE;
}

bool Plant::IsUpgrade(SeedType theSeedtype)
{
	return
		theSeedtype == SeedType::SEED_GATLINGPEA ||
		theSeedtype == SeedType::SEED_WINTERMELON ||
		theSeedtype == SeedType::SEED_TWINSUNFLOWER ||
		theSeedtype == SeedType::SEED_SPIKEROCK ||
		theSeedtype == SeedType::SEED_COBCANNON ||
		theSeedtype == SeedType::SEED_GOLD_MAGNET ||
		theSeedtype == SeedType::SEED_GLOOMSHROOM ||
		theSeedtype == SeedType::SEED_CATTAIL;
}

Rect Plant::GetPlantRect()
{
	Rect aRect;
	if (mSeedType == SeedType::SEED_TALLNUT)
	{
		aRect = Rect(mX + 10, mY, mWidth, mHeight);
	}
	else if (mSeedType == SeedType::SEED_PUMPKINSHELL)
	{
		aRect = Rect(mX, mY, mWidth - 20, mHeight);
	}
	else if (mSeedType == SeedType::SEED_COBCANNON)
	{
		aRect = Rect(mX, mY, 140, 80);
	}
	else
	{
		aRect = Rect(mX + 10, mY, mWidth - 20, mHeight);
	}

	return aRect;
}

Rect Plant::GetPlantAttackRect(PlantWeapon thePlantWeapon)
{
	Rect aRect;
	if (mApp->IsWallnutBowlingLevel())
	{
		aRect = Rect(mX, mY, mWidth - 20, mHeight);
	}
	else if (thePlantWeapon == PlantWeapon::WEAPON_SECONDARY && mSeedType == SeedType::SEED_SPLITPEA)
	{
		aRect = Rect(0, mY, mX + 16, mHeight);
	}
	else switch (mSeedType)
	{
	case SeedType::SEED_LEFTPEATER:     aRect = Rect(0,             mY,             mX,                 mHeight);               break;
	case SeedType::SEED_SQUASH:         aRect = Rect(mX + 20,       mY,             mWidth - 35,        mHeight);               break;
	case SeedType::SEED_CHOMPER:        aRect = Rect(mX + 80,       mY,             40,                 mHeight);               break;
	case SeedType::SEED_SPIKEWEED:
	case SeedType::SEED_SPIKEROCK:      aRect = Rect(mX + 20,       mY,             mWidth - 50,        mHeight);               break;
	case SeedType::SEED_POTATOMINE:     aRect = Rect(mX,            mY,             mWidth - 25,        mHeight);               break;
	case SeedType::SEED_TORCHWOOD:      aRect = Rect(mX + 50,       mY,             30,                 mHeight);               break;
	case SeedType::SEED_PUFFSHROOM:
	case SeedType::SEED_SEASHROOM:      aRect = Rect(mX + 60,       mY,             230,                mHeight);               break;
	case SeedType::SEED_FUMESHROOM:     aRect = Rect(mX + 60,       mY,             ModConfig::FUMESHROOM_FULL_ROW > 0 ? BOARD_WIDTH : 340, mHeight); break;
	case SeedType::SEED_GLOOMSHROOM:    aRect = Rect(mX - 80,       mY - 80,        240,                240);                   break;
	case SeedType::SEED_TANGLEKELP:     aRect = Rect(mX,            mY,             mWidth,             mHeight);               break;
	case SeedType::SEED_CATTAIL:        aRect = Rect(-BOARD_WIDTH,  -BOARD_HEIGHT,  BOARD_WIDTH * 2,    BOARD_HEIGHT * 2);      break;
	default:                            aRect = Rect(mX + 60,       mY,             BOARD_WIDTH,        mHeight);               break;
	}

	return aRect;
}

void Plant::PreloadPlantResources(SeedType theSeedType)
{
	const PlantDefinition& aPlantDef = GetPlantDefinition(theSeedType);
	if (aPlantDef.mReanimationType != ReanimationType::REANIM_NONE)
	{
		ReanimatorEnsureDefinitionLoaded(aPlantDef.mReanimationType, true);
	}

	if (theSeedType == SeedType::SEED_CHERRYBOMB)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED, true);
	}
	else if (theSeedType == SeedType::SEED_JALAPENO)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_JALAPENO_FIRE, true);
	}
	else if (theSeedType == SeedType::SEED_TORCHWOOD)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_FIRE_PEA, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_JALAPENO_FIRE, true);
	}
	else if (Plant::IsNocturnal(theSeedType))
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SLEEPING, true);
	}
}

void Plant::PlayIdleAnim(float theRate)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim)
	{
		PlayBodyReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, theRate);
		if (mApp->IsIZombieLevel())
		{
			aBodyReanim->mAnimRate = 0.0f;
		}
	}
}
