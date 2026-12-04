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

#include <time.h>
#include <algorithm>
#include <cstdlib>
#include <SDL3/SDL.h>
#include <format>
#include "ZenGarden.h"
#include "BoardInclude.h"
#include "LawnCommon.h"
#include "System/Music.h"
#include "System/SaveGame.h"
#include "Widget/LawnDialog.h"
#include "System/PlayerInfo.h"
#include "System/PoolEffect.h"
#include "System/TypingCheck.h"
#include "Widget/StoreScreen.h"
#include "Widget/AwardScreen.h"
#include "../PvzpLib/Trail.h"
#include "Widget/ChallengeScreen.h"
#include "../PvzpLib/PvzpDebug.h"
#include "../PvzpLib/PvzpFoley.h"
#include "Widget/SeedChooserScreen.h"
#include "../PvzpLib/Attachment.h"
#include "../PvzpLib/Reanimator.h"
#include "widget/Dialog.h"
#include "misc/MTRand.h"
#include "ModConfig.h"
#include "../PvzpLib/PvzpParticle.h"
#include "../PvzpLib/EffectSystem.h"
#include "../PvzpLib/PvzpStringFile.h"
#include "graphics/ImageFont.h"
#include "sound/SoundManager.h"
#include "widget/ButtonWidget.h"
#include "widget/WidgetManager.h"
#include "sound/SoundInstance.h"

//#define SEXY_PERF_ENABLED
#include "misc/PerfTimer.h"
#include "Widget/AchievementsScreen.h"

constexpr const int ZOMBIE_COUNTDOWN_FIRST_WAVE = 1800;
constexpr const int ZOMBIE_COUNTDOWN = 2500;
constexpr const int ZOMBIE_COUNTDOWN_RANGE = 600;
constexpr const int ZOMBIE_COUNTDOWN_BEFORE_FLAG = 4500;
constexpr const int ZOMBIE_COUNTDOWN_BEFORE_REPICK = 5499;
constexpr const int SUN_COUNTDOWN = 425;
constexpr const int SUN_COUNTDOWN_RANGE = 275;
constexpr const int SUN_COUNTDOWN_MAX = 950;
constexpr const int FOG_BLOW_RETURN_TIME = 2000;
constexpr const int FLAG_RAISE_TIME = 100;

bool gShownMoreSunTutorial = false;

Board::Board(LawnApp* theApp)
{

	mApp = theApp;

	mApp->mBoard = this;


	mZombies.DataArrayInitialize(1024U, "zombies");

	mPlants.DataArrayInitialize(1024U, "plants");

	mProjectiles.DataArrayInitialize(1024U, "projectiles");

	mCoins.DataArrayInitialize(1024U, "coins");

	mLawnMowers.DataArrayInitialize(32U, "lawnmowers");

	mGridItems.DataArrayInitialize(256U, "griditems");


	mApp->mEffectSystem->EffectSystemFreeAll();

	mBoardRandSeed = mApp->mAppRandSeed;

	if (mApp->IsSurvivalMode())

	{
	
	mBoardRandSeed = Rand();

	}

	mCoinBankFadeCount = 0;

	mLevel = 0;

	mCursorObject = std::make_unique<CursorObject>();

	mCursorPreview = std::make_unique<CursorPreview>();

	mSeedBank = std::make_unique<SeedBank>();

	mCutScene = std::make_unique<CutScene>();

	mSpecialGraveStoneX = -1;

	mSpecialGraveStoneY = -1;

	for (int i = 0; i < MAX_GRID_SIZE_X; i++)

	{
	
	for (int j = 0; j < MAX_GRID_SIZE_Y; j++)
	
	{
		
	mGridSquareType[i][j] = GridSquareType::GRIDSQUARE_GRASS;
		
	mGridCelLook[i][j] = Rand(20);
		
	mGridCelOffset[i][j][0] = Rand(10) - 5;
		
	mGridCelOffset[i][j][1] = Rand(10) - 5;
	
	}

	
	for (int k = 0; k < MAX_GRID_SIZE_Y + 1; k++)
	
	{
		
	mGridCelFog[i][k] = 0;
	
	}

	}

	mFogOffset = 0.0f;

	mSunCountDown = 0;

	mShakeCounter = 0;

	mShakeAmountX = 0;

	mShakeAmountY = 0;

	mPaused = false;

	mLevelAwardSpawned = false;

	mFlagRaiseCounter = 0;

	mIceTrapCounter = 0;

	mLevelComplete = false;

	mBoardFadeOutCounter = -1;

	mNextSurvivalStageCounter = 0;

	mScoreNextMowerCounter = 0;

	mProgressMeterWidth = 0;

	mPoolSparklyParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;

	mFogBlownCountDown = 0;

	mFwooshCountDown = 0;

	mTimeStopCounter = 0;

	mCobCannonCursorDelayCounter = 0;

	mCobCannonMouseX = 0;

	mCobCannonMouseY = 0;

	mDroppedFirstCoin = false;

	mBonusLawnMowersRemaining = 0;

	mEnableGraveStones = false;

	mHelpIndex = AdviceType::ADVICE_NONE;

	mEffectCounter = 0;

	mDrawCount = 0;

	mRiseFromGraveCounter = 0;

	mModAmbushCount = 0;

	mModPendingMergeBase = SeedType::SEED_NONE;

	mModAmbushReady = false;

	mFinalWaveSoundCounter = 0;

	mKilledYeti = false;

	mTriggeredLawnMowers = 0;

	mPlayTimeActiveLevel = 0;

	mPlayTimeInactiveLevel = 0;

	mMaxSunPlants = 0;

	mStartDrawTime = 0;

	mIntervalDrawTime = 0;

	mIntervalDrawCountStart = 0;

	mPreloadTime = 0;

	mGameID = mApp->GetNowTime();

	mMinFPS = 1000.0f;

	mGravesCleared = 0;

	mPlantsEaten = 0;

	mPlantsShoveled = 0;

	mPeaShooterUsed = false;

	mCatapultPlantsUsed = false;

	mMushroomAndCoffeeBeansOnly = true;

	mMushroomsUsed = false;

	mLevelCoinsCollected = 0;

	mGargantuarsKillsByCornCob = 0;

	mCoinsCollected = 0;

	mDiamondsCollected = 0;

	mPottedPlantsCollected = 0;

	mChocolateCollected = 0;

	for (int y = 0; y < MAX_GRID_SIZE_Y; y++)

	{
	
	for (int x = 0; x < 12; x++)
	
	{
		
	mFwooshID[y][x] = ReanimationID::REANIMATIONID_NULL;
	
	}

	}

	mPrevMouseX = -1;

	mPrevMouseY = -1;

	mFinalBossKilled = false;

	mMustacheMode = mApp->mMustacheMode;

	mSuperMowerMode = mApp->mSuperMowerMode;

	mFutureMode = mApp->mFutureMode;

	mPinataMode = mApp->mPinataMode;

	mDanceMode = mApp->mDanceMode;

	mDaisyMode = mApp->mDaisyMode;

	mSukhbirMode = mApp->mSukhbirMode;

	mShowShovel = false;

	mToolTip = std::make_unique<ToolTipWidget>();

	mAdvice = std::make_unique<MessageWidget>(mApp);

	mBackground = BackgroundType::BACKGROUND_1_DAY;

	mMainCounter = 0;

	mBoardUpdateCounter = 0;

	mTutorialState = TutorialState::TUTORIAL_OFF;

	mTutorialTimer = -1;

	mTutorialParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;

	mChallenge = std::make_unique<Challenge>();

	mClip = false;

	mDebugTextMode = DebugTextMode::DEBUG_TEXT_NONE;

	mMenuButton = std::make_unique<GameButton>(0);

	mMenuButton->mDrawStoneButton = true;

	mStoreButton = nullptr;

	mIgnoreMouseUp = false;


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)

	{
	
	mMenuButton->SetLabel("[MAIN_MENU_BUTTON]");
	
	mMenuButton->Resize(628, -10, 163, 46);

	
	mStoreButton = std::make_unique<GameButton>(1);
	
	mStoreButton->mButtonImage = IMAGE_ZENSHOPBUTTON;
	
	mStoreButton->mOverImage = IMAGE_ZENSHOPBUTTON_HIGHLIGHT;
	
	mStoreButton->mDownImage = IMAGE_ZENSHOPBUTTON_HIGHLIGHT;
	
	mStoreButton->mParentWidget = this;
	
	mStoreButton->Resize(678, 33, IMAGE_ZENSHOPBUTTON->mWidth, 40);

	}
	else

	{
	
	mMenuButton->SetLabel("[MENU_BUTTON]");
	
	mMenuButton->Resize(681, -10, 117, 46);

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)

	{
	
	mStoreButton = std::make_unique<GameButton>(1);
	
	mStoreButton->mDrawStoneButton = true;
	
	mStoreButton->mBtnNoDraw = true;
	
	mStoreButton->mDisabled = true;

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)

	{
	
	mMenuButton->SetLabel("[MAIN_MENU_BUTTON]");
	
	mMenuButton->Resize(628, -10, 163, 46);

	
	mStoreButton = std::make_unique<GameButton>(1);
	
	mStoreButton->mDrawStoneButton = true;
	
	mStoreButton->mBtnNoDraw = true;
	
	mStoreButton->SetLabel("[GET_FULL_VERSION_BUTTON]");

	}
}

Board::~Board() = default;

void BoardInitForPlayer()
{
	gShownMoreSunTutorial = false;
}

void Board::DisposeBoard()
{

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
	
	mApp->mZenGarden->LeaveGarden();

	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	
	mChallenge->TreeOfWisdomLeave();


	mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_RAIN);

	mApp->mZenGarden->mBoard = nullptr;

	mApp->CrazyDaveDie();

	mApp->mEffectSystem->EffectSystemFreeAll();
}

bool Board::AreEnemyZombiesOnScreen()
{

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (aZombie->mHasHead && !aZombie->IsDeadOrDying() && !aZombie->mMindControlled)
	
	{
		
	return true;
	
	}

	}

	return false;
}

int Board::CountZombiesOnScreen()
{

	int aCount = 0;

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (aZombie->mHasHead && !aZombie->IsDeadOrDying() && !aZombie->mMindControlled && aZombie->IsOnBoard())
	
	{
		
	aCount++;
	
	}

	}

	return aCount;
}

int Board::GetLiveGargantuarCount() {

	int aCount = 0;

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (aZombie->mHasHead && !aZombie->IsDeadOrDying() && aZombie->IsOnBoard() && (aZombie->mZombieType == ZombieType::ZOMBIE_GARGANTUAR || aZombie->mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR))
	
	{
		
	aCount++;
	
	}

	}

	return aCount;
}

int Board::CountUntriggerLawnMowers()
{

	int aCount = 0;

	for (LawnMower* aLawnMower : mLawnMowers)

	{
	
	if (aLawnMower->mDead)
			continue;
	
	if (aLawnMower->mMowerState != LawnMowerState::MOWER_TRIGGERED && aLawnMower->mMowerState != LawnMowerState::MOWER_SQUISHED)
	
	{
		
	aCount++;
	
	}

	}

	return aCount;
}

void Board::TryToSaveGame()
{
	std::string aFileName = GetSavedGameName(mApp->mGameMode, mApp->mPlayerInfo->mId);


	if (NeedSaveGame())

	{
	
	if (mBoardFadeOutCounter > 0)
	
	{
			CompleteEndLevelSequenceForSaving();
		
	return;
	
	}

		MkDir(GetAppDataPath("userdata"));
	
	mApp->mMusic->GameMusicPause(true);
		LawnSaveGame(this, aFileName);
	
	mApp->ClearUpdateBacklog();
		SurvivalSaveScore();

	}
}

bool Board::NeedSaveGame()
{

	return
	
	mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ICE &&
	
	mApp->mGameMode != GameMode::GAMEMODE_UPSELL &&
	
	mApp->mGameMode != GameMode::GAMEMODE_INTRO &&
	
	mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN &&
	
	mApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM &&
	
	mApp->mGameScene == GameScenes::SCENE_PLAYING;
}

void Board::SaveGame(const std::string& theFileName)
{
	LawnSaveGame(this, theFileName);
}

void Board::ResetFPSStats()
{

	int64_t aTickCount = SDL_GetTicks();

	mStartDrawTime = aTickCount;

	mIntervalDrawTime = aTickCount;

	mDrawCount = 1;

	mIntervalDrawCountStart = 1;
}

bool Board::LoadGame(const std::string& theFileName)
{

	if (!LawnLoadGame(this, theFileName))
	
	return false;

	LoadBackgroundImages();

	mApp->ClearUpdateBacklog();
	ResetFPSStats();
	UpdateLayers();

	return true;
}

GridItem* Board::GetGridItemAt(GridItemType theGridItemType, int theGridX, int theGridY)
{

	for (GridItem* aGridItem : mGridItems)

	{
	
	if (aGridItem->mDead)
			continue;
	
	if (aGridItem->mGridX == theGridX && aGridItem->mGridY == theGridY && aGridItem->mGridItemType == theGridItemType)
	
	{
		
	return aGridItem;
	
	}

	}

	return nullptr;
}

GridItem* Board::GetRake()
{

	for (GridItem* aGridItem : mGridItems)

	{
	
	if (aGridItem->mDead)
			continue;
	
	if (aGridItem->mGridItemType == GridItemType::GRIDITEM_RAKE)
	
	{
		
	return aGridItem;
	
	}

	}

	return nullptr;
}

GridItem* Board::GetCraterAt(int theGridX, int theGridY)
{

	return GetGridItemAt(GridItemType::GRIDITEM_CRATER, theGridX, theGridY);
}

GridItem* Board::GetGraveStoneAt(int theGridX, int theGridY)
{

	return GetGridItemAt(GridItemType::GRIDITEM_GRAVESTONE, theGridX, theGridY);
}

GridItem* Board::GetLadderAt(int theGridX, int theGridY)
{

	return GetGridItemAt(GridItemType::GRIDITEM_LADDER, theGridX, theGridY);
}

GridItem* Board::GetScaryPotAt(int theGridX, int theGridY)
{

	return GetGridItemAt(GridItemType::GRIDITEM_SCARY_POT, theGridX, theGridY);
}

GridItem* Board::GetZenToolAt(int theGridX, int theGridY)
{

	return GetGridItemAt(GridItemType::GRIDITEM_ZEN_TOOL, theGridX, theGridY);
}

bool Board::CanAddGraveStoneAt(int theGridX, int theGridY)
{

	if (mGridSquareType[theGridX][theGridY] != GridSquareType::GRIDSQUARE_GRASS && mGridSquareType[theGridX][theGridY] != GridSquareType::GRIDSQUARE_HIGH_GROUND)

	{
	
	return false;

	}


	for (GridItem* aGridItem : mGridItems)

	{
	
	if (aGridItem->mDead)
			continue;
	
	if (aGridItem->mGridX == theGridX && aGridItem->mGridY == theGridY)
	
	{
		
	if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE ||
			
	aGridItem->mGridItemType == GridItemType::GRIDITEM_CRATER ||
			
	aGridItem->mGridItemType == GridItemType::GRIDITEM_LADDER)
			
	return false;
	
	}

	}

	return true;
}

int Board::MakeRenderOrder(RenderLayer theRenderLayer, int theRow, int theLayerOffset)
{

	return theRow * static_cast<int>(RenderLayer::RENDER_LAYER_ROW_OFFSET) + theRenderLayer + theLayerOffset;
}

GridItem* Board::AddALadder(int theGridX, int theGridY)
{
	GridItem* aLadder = mGridItems.DataArrayAlloc();

	aLadder->mGridItemType = GridItemType::GRIDITEM_LADDER;

	aLadder->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, theGridY, 800);

	aLadder->mGridX = theGridX;

	aLadder->mGridY = theGridY;

	return aLadder;
}

GridItem* Board::AddACrater(int theGridX, int theGridY)
{
	GridItem* aCrater = mGridItems.DataArrayAlloc();

	aCrater->mGridItemType = GridItemType::GRIDITEM_CRATER;

	aCrater->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, theGridY, 1);

	aCrater->mGridX = theGridX;

	aCrater->mGridY = theGridY;

	return aCrater;
}

// [PVZ-MOD] 防具（路�?/ 铁桶）掉落到地面：生成地面物体，可被植物打掉，可被没戴防具的僵尸捡起
GridItem* Board::ModSpawnDroppedArmor(int theGridX, int theGridY, int theHealth, float thePixelOffsetX, GridItemType theArmorType)
{
	// [PVZ-MOD] 与 ModDropHelm 相同的容量保护：先清旧防具，满则放弃，避免 DataArray 越界写堆。
	GridItem* aArmor = mGridItems.DataArrayAlloc();

	aArmor->mGridItemType = theArmorType;

	aArmor->mGridItemState = GridItemState::GRIDITEM_STATE_NORMAL;

	aArmor->mGridX = theGridX;

	aArmor->mGridY = theGridY;

	aArmor->mGridItemCounter = theHealth;
	aArmor->mModMaxHealth = theHealth;

	aArmor->mModPickupDelay = 90;

	aArmor->mModKnockbackX = 0.0f;

	aArmor->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, theGridY, 600);

	aArmor->mPosX = static_cast<float>(GridToPixelX(theGridX, theGridY)) + 10.0f + thePixelOffsetX;

	aArmor->mPosY = static_cast<float>(GridToPixelY(theGridX, theGridY)) + 30.0f;

	return aArmor;
}

GridItem* Board::ModDropHelm(Zombie* theZombie)
{

	if (theZombie == nullptr)

	{
	
	return nullptr;

	}


	// [PVZ-MOD] 掉落防具是额外创建的 GridItem；DataArray 满了再分配会越界写堆。
	// 先清理一件旧的地面防具腾位，仍无空位就放弃这次掉落。
	if (mGridItems.mSize >= mGridItems.mMaxSize - 16U)
	{
		for (GridItem* aOld : mGridItems)
		{
			if (aOld->mGridItemType == GridItemType::GRIDITEM_DROPPED_CONE ||
				aOld->mGridItemType == GridItemType::GRIDITEM_DROPPED_BUCKET)
			{
				aOld->GridItemDie();
				break;
			}
		}
	}
	if (mGridItems.mSize >= mGridItems.mMaxSize)
	{
		std::fprintf(stderr, "[PVZ-MOD] dropped armor skipped: grid item array full (%u/%u)\n",
			mGridItems.mSize, mGridItems.mMaxSize);
		return nullptr;
	}

	std::fprintf(stderr, "[PVZ-MOD] grid items before drop: %u/%u\n", mGridItems.mSize, mGridItems.mMaxSize);

	const bool aIsBucket = theZombie->mHelmType == HelmType::HELMTYPE_PAIL;

	const int aHelmMax = aIsBucket ? ModConfig::BUCKET_HELM_MAX_HEALTH : ModConfig::CONE_HELM_MAX_HEALTH;

	const int aItemMax = aIsBucket ? ModConfig::BUCKET_DROPPED_MAX_HEALTH : ModConfig::CONE_DROPPED_MAX_HEALTH;

	const GridItemType aItemType = aIsBucket ? GridItemType::GRIDITEM_DROPPED_BUCKET : GridItemType::GRIDITEM_DROPPED_CONE;


	// [PVZ-MOD] 掉落位置：僵尸走路朝左，所�?身后"是它右侧；按僵尸当前位置往右偏一点落地�?
	const float aBehindOffset = 30.0f;

	float aDropPixelX = theZombie->mPosX + aBehindOffset;

	int aGridX = PixelToGridXKeepOnBoard(static_cast<int>(aDropPixelX), static_cast<int>(theZombie->mPosY));

	int aGridY = theZombie->mRow;


	// [PVZ-MOD] 地面防具的血量按"头盔当前剩余血�?等比折算，捡起来不会白赚血量�?
	int aHelmLeft = theZombie->mHelmHealth;

	int aItemHealth = aItemMax;

	if (aHelmMax > 0)

	{
	
	aItemHealth = static_cast<int>(std::lround(static_cast<double>(aHelmLeft) * aItemMax / aHelmMax));

	}

	if (aItemHealth < 1)

	{
	
	aItemHealth = 1;

	}

	GridItem* aArmor = ModSpawnDroppedArmor(aGridX, aGridY, aItemHealth,
	
	aDropPixelX - (GridToPixelX(aGridX, aGridY) + 10.0f), aItemType);

	if (aArmor != nullptr)

	{
		std::fprintf(stderr, "[PVZ-MOD] %s dropped behind zombie: helm %d/%d -> item %d/%d at grid x=%d\n",
		
	aIsBucket ? "bucket" : "cone", aHelmLeft, aHelmMax, aItemHealth, aItemMax, aGridX);

	}

	return aArmor;
}

static bool ModIsDroppedArmor(GridItem* theGridItem)
{

	return theGridItem->mGridItemType == GridItemType::GRIDITEM_DROPPED_CONE ||
		theGridItem->mGridItemType == GridItemType::GRIDITEM_DROPPED_BUCKET;
}

bool Board::ModHasDroppedArmorAhead(int theRow, float theX)
{

	for (GridItem* aGridItem : mGridItems)

	{
	
	if (aGridItem->mDead || !ModIsDroppedArmor(aGridItem))
	
	{
			continue;
	
	}
	
	if (aGridItem->mGridY != theRow)
	
	{
			continue;
	
	}
	
	if (aGridItem->mPosX > theX)
	
	{
		
	return true;
	
	}

	}

	return false;
}

GridItem* Board::ModFindDroppedArmorAt(int theRow, float theX, float theHalfWidth)
{

	for (GridItem* aGridItem : mGridItems)

	{
	
	if (aGridItem->mDead || !ModIsDroppedArmor(aGridItem))
	
	{
			continue;
	
	}
	
	if (aGridItem->mGridY != theRow)
	
	{
			continue;
	
	}
	
	if (theX + theHalfWidth >= aGridItem->mPosX && theX - theHalfWidth <= aGridItem->mPosX + 40.0f)
	
	{
		
	return aGridItem;
	
	}

	}

	return nullptr;
}

void Board::ModDamageDroppedArmor(GridItem* theArmor, int theDamage)
{

	if (theArmor == nullptr || theArmor->mDead)

	{
	
	return;

	}

	theArmor->mGridItemCounter -= theDamage;
	theArmor->mModHitFlash = 6;
	mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
	mApp->AddPvzpParticle(theArmor->mPosX + 22.0f, theArmor->mPosY - 8.0f,
		theArmor->mRenderOrder + 5, ParticleEffect::PARTICLE_PEA_SPLAT);


	// [PVZ-MOD] 铁桶被植物打中会被撞退一段距离；路障则原地不动�?
	if (theArmor->mGridItemType == GridItemType::GRIDITEM_DROPPED_BUCKET && ModConfig::BUCKET_DROPPED_KNOCKBACK > 0.0f)

	{
		theArmor->mModKnockbackX += ModConfig::BUCKET_DROPPED_KNOCKBACK;

	}
	std::fprintf(stderr, "[PVZ-MOD] dropped armor took %d damage (left %d, knockback %.1f)\n",
		theDamage, theArmor->mGridItemCounter, theArmor->mModKnockbackX);

	if (theArmor->mGridItemCounter <= 0)

	{
		theArmor->GridItemDie();
		std::fprintf(stderr, "[PVZ-MOD] dropped armor destroyed by plants\n");

	}
}

// [PVZ-MOD] 冰冻效果扩散到掉落防具：延长可捡起延迟，并刷新冰层外观
int Board::ModFreezeDroppedArmor(int theRow, float theX, float theHalfWidth, int theFrames)
{
	int aFrozen = 0;
	for (GridItem* aItem : mGridItems)
	{
		if (aItem == nullptr || aItem->mDead)
			continue;
		if (aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_CONE &&
			aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_BUCKET)
			continue;
		if (std::abs(aItem->mGridY - theRow) > 1)
			continue;
		if (std::abs(aItem->mPosX + 20.0f - theX) > theHalfWidth)
			continue;
		aItem->mModPickupDelay = std::max(aItem->mModPickupDelay, theFrames);
		++aFrozen;
	}
	if (aFrozen > 0)
		std::fprintf(stderr, "[PVZ-MOD] freeze spread to %d dropped armor(s) for %d frames\n", aFrozen, theFrames);
	return aFrozen;
}

// [PVZ-MOD] 在指定位置掉一堆阳光币（每�?25 阳光），供各植物改动复用
void Board::ModDropSunCoins(int theX, int theY, int theSunAmount)
{

	if (theSunAmount <= 0)

	{
	
	return;

	}

	int aCount = theSunAmount / 25;

	if (aCount < 1)

	{
	
	aCount = 1;

	}

	for (int i = 0; i < aCount; i++)

	{
	
	AddCoin(theX + 5 * i, theY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);

	}
	std::fprintf(stderr, "[PVZ-MOD] dropped %d sun coin(s) (+%d sun) at (%d,%d)\n", aCount, aCount * 25, theX, theY);
}

GridItem* Board::AddAGraveStone(int theGridX, int theGridY)
{
	GridItem* aGraveStone = mGridItems.DataArrayAlloc();

	aGraveStone->mGridItemType = GridItemType::GRIDITEM_GRAVESTONE;

	aGraveStone->mGridItemCounter = -Rand(50);

	aGraveStone->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, theGridY, 3);

	aGraveStone->mGridX = theGridX;

	aGraveStone->mGridY = theGridY;

	return aGraveStone;
}

// [PVZ-MOD] 回血地砖：铺在地面上，周期性给"该格植物"回血
GridItem* Board::AddHealTile(int theGridX, int theGridY)
{
	GridItem* aTile = mGridItems.DataArrayAlloc();

	aTile->mGridItemType = GridItemType::GRIDITEM_HEAL_TILE;

	aTile->mGridItemCounter = ModConfig::HEAL_TILE_LIFETIME;

	aTile->mGridItemState = GridItemState::GRIDITEM_STATE_NORMAL;

	aTile->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, theGridY, 2);

	aTile->mGridX = theGridX;

	aTile->mGridY = theGridY;

	aTile->mPosX = static_cast<float>(GridToPixelX(theGridX, theGridY));

	aTile->mPosY = static_cast<float>(GridToPixelY(theGridX, theGridY));

	return aTile;
}

void Board::AddGraveStones(int theGridX, int theCount, MTRand& theLevelRNG)
{
	PVZP_ASSERT(theCount <= MAX_GRID_SIZE_Y);


	// Clamp theCount to the number of squares that can hold a grave stone, otherwise the loop below would never terminate

	//GridItem* aGridItem = nullptr;

	//bool aAllowGraveStone[MAX_GRID_SIZE_Y] = { false };

	int aGridAllowGraveStonesCount = 0;

	for (int y = 0; y < MAX_GRID_SIZE_Y; y++)

	{
	
	if (CanAddGraveStoneAt(theGridX, y))
	
	{
		
	aGridAllowGraveStonesCount++;
	
	}

	}
	theCount = std::min(theCount, aGridAllowGraveStonesCount);


	int i = 0;

	while (i < theCount)

	{
	
	int aGridY = theLevelRNG.Next((unsigned long)MAX_GRID_SIZE_Y);
	
	//if (aAllowGraveStone[aGridY])
	
	//{
	
	//
	//aAllowGraveStone[aGridY] = false;
	
	//	GridItem* aGraveStone = AddAGraveStone(theGridX, aGridY);
	
	//	++i;
	
	//}
	
	// re-check each time instead of a cached allowance array, which could go stale if AddAGraveStone() changes
	
	if (CanAddGraveStoneAt(theGridX, aGridY))
	
	{
		
	AddAGraveStone(theGridX, aGridY);
			++i;
	
	}

	}
}

int Board::GetNumWavesPerFlag()
{

	return (mApp->IsFirstTimeAdventureMode() && mNumWaves < 10) ? mNumWaves : 10;
}

bool Board::IsFlagWave(int theWaveNumber)
{

	if (mApp->IsFirstTimeAdventureMode() && mLevel == 1)
	
	return false;


	int aWavesPerFlag = GetNumWavesPerFlag();

	return theWaveNumber % aWavesPerFlag == aWavesPerFlag - 1;
}

void ZombiePickerInitForWave(ZombiePicker* theZombiePicker)
{
	theZombiePicker->mZombieCount = 0;
	theZombiePicker->mZombiePoints = 0;
	memset(theZombiePicker->mZombieTypeCount, 0, sizeof(theZombiePicker->mZombieTypeCount));
}

void ZombiePickerInit(ZombiePicker* theZombiePicker)
{

	ZombiePickerInitForWave(theZombiePicker);
	memset(theZombiePicker->mAllWavesZombieTypeCount, 0, sizeof(theZombiePicker->mAllWavesZombieTypeCount));
}

void Board::PutZombieInWave(ZombieType theZombieType, int theWaveNumber, ZombiePicker* theZombiePicker)
{
	PVZP_ASSERT(theWaveNumber < MAX_ZOMBIE_WAVES && theZombiePicker->mZombieCount < MAX_ZOMBIES_IN_WAVE);

	mZombiesInWave[theWaveNumber][theZombiePicker->mZombieCount++] = theZombieType;

	if (theZombiePicker->mZombieCount < MAX_ZOMBIES_IN_WAVE)

	{
	
	mZombiesInWave[theWaveNumber][theZombiePicker->mZombieCount] = ZombieType::ZOMBIE_INVALID;

	}
	theZombiePicker->mZombiePoints -= GetZombieDefinition(theZombieType).mZombieValue;
	theZombiePicker->mZombieTypeCount[theZombieType]++;
	theZombiePicker->mAllWavesZombieTypeCount[theZombieType]++;
}

void Board::PutInMissingZombies(int theWaveNumber, ZombiePicker* theZombiePicker)
{

	for (ZombieType aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType = static_cast<ZombieType>(static_cast<int>(aZombieType) + 1))

	{
	
	if (theZombiePicker->mZombieTypeCount[aZombieType] <= 0 && aZombieType != ZombieType::ZOMBIE_YETI && CanZombieSpawnOnLevel(aZombieType, mLevel))
	
	{
			PutZombieInWave(aZombieType, theWaveNumber, theZombiePicker);
	
	}

	}
}

void Board::PickZombieWaves()
{

	// Set the total number of waves

	if (mApp->IsAdventureMode())

	{
	
	if (mApp->IsWhackAZombieLevel())
	
	{
		
	mNumWaves = 8;
	
	}
		else
	
	{
		
	mNumWaves = gZombieWaves[std::clamp(mLevel - 1, 0, NUM_LEVELS - 1)];
	if (mLevel == 60)
		mNumWaves = GetNumWavesPerSurvivalStage();
		
	if (!mApp->IsFirstTimeAdventureMode() && !mApp->IsMiniBossLevel())
		
	{
			
	mNumWaves = mNumWaves < 10 ? 20 : mNumWaves + 10;
		
	}
	
	}

	}
	else

	{
		GameMode aGameMode = mApp->mGameMode;
	
	if (mApp->IsSurvivalMode() || aGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
		
	mNumWaves = GetNumWavesPerSurvivalStage();
		else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || aGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM || mApp->IsSquirrelLevel())
		
	mNumWaves = 0;
		else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_WHACK_A_ZOMBIE)
		
	mNumWaves = 12;
		else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING || aGameMode == GameMode::GAMEMODE_CHALLENGE_AIR_RAID ||
				 aGameMode == GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER || aGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY ||
				 aGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT || aGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS ||
				 aGameMode == GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL)
		
	mNumWaves = 20;
		else if (mApp->IsStormyNightLevel() || mApp->IsLittleTroubleLevel() || mApp->IsBungeeBlitzLevel() ||
				 aGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN || mApp->IsShovelLevel() || aGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2 ||
				 aGameMode == GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2 || aGameMode == GameMode::GAMEMODE_CHALLENGE_POGO_PARTY)
		
	mNumWaves = 30;
		else
		
	mNumWaves = 40;

	}


	ZombiePicker aZombiePicker;

	ZombiePickerInit(&aZombiePicker);

	ZombieType aIntroZombieType = GetIntroducedZombieType();
	PVZP_ASSERT(mNumWaves <= MAX_ZOMBIE_WAVES);


	for (int aWave = 0; aWave < mNumWaves; aWave++)

	{
	
	ZombiePickerInitForWave(&aZombiePicker);
	
	mZombiesInWave[aWave][0] = ZombieType::ZOMBIE_INVALID;

	
	bool aIsFlagWave = IsFlagWave(aWave);
	
	bool aIsFinalWave = aWave == mNumWaves - 1;

	
	if (mApp->IsBungeeBlitzLevel() && aIsFlagWave)
	
	{
		
	for (int _i = 0; _i < 5; _i++)
				PutZombieInWave(ZombieType::ZOMBIE_BUNGEE, aWave, &aZombiePicker);

		
	if (!aIsFinalWave)
				continue;
	
	}

	
	int& aZombiePoints = aZombiePicker.mZombiePoints;
	
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
	
	{
		
	aZombiePoints = (mChallenge->mSurvivalStage * GetNumWavesPerSurvivalStage() + aWave + 10) * 2 / 5 + 1;
	
	}
		else if (mApp->IsSurvivalMode() && mChallenge->mSurvivalStage > 0)
	
	{
		
	aZombiePoints = (mChallenge->mSurvivalStage * GetNumWavesPerSurvivalStage() + aWave) * 2 / 5 + 1;
	
	}
		else if (mApp->IsAdventureMode() && mApp->HasFinishedAdventure() && mLevel != 5)
	
	{
		
	aZombiePoints = aWave * 2 / 5 + 1;
	
	}
		else
	
	{
		
	if (mApp->IsAdventureMode() && mLevel == 60)
		aZombiePoints = (aWave + 10) * 2 / 5 + 1;
	else
		aZombiePoints = aWave / 3 + 1;
	
	}

	
	if (aIsFlagWave)
	
	{
		
	int aPlainZombiesNum = std::min(aZombiePoints, 8);
		
	aZombiePoints *= 2.5f;

		
	if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2)
		
	{
			
	for (int _i = 0; _i < aPlainZombiesNum; _i++)
			
	{
					PutZombieInWave(ZombieType::ZOMBIE_NORMAL, aWave, &aZombiePicker);
			
	}
				PutZombieInWave(ZombieType::ZOMBIE_FLAG, aWave, &aZombiePicker);
		
	}
	
	}

	
	// Certain levels multiply the zombie points
	
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN || (mApp->IsAdventureMode() && mLevel == 50))
	
	{
		
	if (mApp->IsAdventureMode() && mLevel == 50)
	{
		aZombiePoints = aZombiePoints * 24 / 5; // 5-10: -20% vs the old x6
	}
	else
	{
		aZombiePoints *= 6;
	}
	
	}
		else if (mApp->IsLittleTroubleLevel() || mApp->IsWallnutBowlingLevel())
	
	{
		
	aZombiePoints *= 4;
	
	}
		else if (mApp->IsMiniBossLevel())
	
	{
		
	aZombiePoints *= 3;
	
	}
		else if (mApp->IsStormyNightLevel() && mApp->IsAdventureMode())
	
	{
		
	aZombiePoints *= 3;
	
	}
		else if (mApp->IsShovelLevel() || mApp->IsBungeeBlitzLevel() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL)
	
	{
		
	aZombiePoints *= 2;
	
	}

	// [PVZ-MOD] 设置面板的僵尸数量倍率（1~10，默认 5）
	if (mApp->mZombieCountMultiplier > 1)
		aZombiePoints *= mApp->mZombieCountMultiplier;
	if (mLevel == 55)
		aZombiePoints *= 1.25f;

	
	// [PVZ-MOD] 6-8 / 6-9: guarantee a dancer at wave 1 and the final wave
	if (mApp->IsAdventureMode() && (mLevel == 58 || mLevel == 59) && (aWave == 0 || aIsFinalWave))
		PutZombieInWave(ZombieType::ZOMBIE_DANCER, aWave, &aZombiePicker);

	// Newly introduced zombies have fixed spawns in specific waves
	
	if (aIntroZombieType != ZombieType::ZOMBIE_INVALID && aIntroZombieType != ZombieType::ZOMBIE_DUCKY_TUBE)
	
	{
		
	bool aSpawnIntro = false;
		
	if ((aIntroZombieType == ZombieType::ZOMBIE_DIGGER || aIntroZombieType == ZombieType::ZOMBIE_BALLOON))
		
	{
			
	if (aWave + 1== 7 || aIsFinalWave)
			
	{
				
	aSpawnIntro = true;
			
	}
		
	}
			else if (aIntroZombieType == ZombieType::ZOMBIE_YETI)
		
	{
			
	if (aWave == mNumWaves / 2 && !mApp->mSawYeti)
			
	{
				
	aSpawnIntro = true;
			
	}
		
	}
			else if (aWave == mNumWaves / 2 || aIsFinalWave)
		
	{
			
	aSpawnIntro = true;
		
	}

		
	if (aSpawnIntro)
		
	{
				PutZombieInWave(aIntroZombieType, aWave, &aZombiePicker);
		
	}
	
	}

	
	// Level 6-10 adds a Gargantuar to the final wave
	
	if (mLevel == 60 && aIsFinalWave && !mApp->IsAdventureMode())
	
	{
			PutZombieInWave(ZombieType::ZOMBIE_GARGANTUAR, aWave, &aZombiePicker);
	
	}
	
	// The final wave of an adventure level includes every zombie type of the level
	
	if (mApp->IsAdventureMode() && aIsFinalWave)
	
	{
			PutInMissingZombies(aWave, &aZombiePicker);
	
	}
	
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN || (mApp->IsAdventureMode() && mLevel == 50))
	
	{
		
	if (aWave % 10 == 5)
		
	{
			
	for (int _i = 0; _i < 10; _i++)
			
	{
					PutZombieInWave(ZombieType::ZOMBIE_LADDER, aWave, &aZombiePicker);
			
	}
		
	}

		
	if (aWave % 10 == 8)
		
	{
			
	for (int _i = 0; _i < 10; _i++)
			
	{
					PutZombieInWave(ZombieType::ZOMBIE_JACK_IN_THE_BOX, aWave, &aZombiePicker);
			
	}
		
	}

		
	if (aWave == 19)
		
	{
			
	for (int _i = 0; _i < 3; _i++)
			
	{
					PutZombieInWave(ZombieType::ZOMBIE_GARGANTUAR, aWave, &aZombiePicker);
			
	}
		
	}
		
	if (aWave == 29)
		
	{
			
	for (int _i = 0; _i < 5; _i++)
			
	{
					PutZombieInWave(ZombieType::ZOMBIE_GARGANTUAR, aWave, &aZombiePicker);
			
	}
		
	}
	
	if (mApp->IsAdventureMode() && mLevel == 50 && aWave > 0 && aWave % 3 == 0)
	{
		PutZombieInWave(ZombieType::ZOMBIE_GARGANTUAR, aWave, &aZombiePicker);
	}
	
	}

	
	// Spend the remaining zombie points on random zombies
	
	while (aZombiePoints > 0 && aZombiePicker.mZombieCount < MAX_ZOMBIES_IN_WAVE)
	
	{
		
	ZombieType aZombieType = PickZombieType(aZombiePoints, aWave, &aZombiePicker);
			PutZombieInWave(aZombieType, aWave, &aZombiePicker);
	
	}

	}
}

int Board::GetLevelRandSeed()
{

	int aRndSeed = mApp->mPlayerInfo->mId + mBoardRandSeed;

	if (mApp->IsAdventureMode())

	{
	
	aRndSeed += mApp->mPlayerInfo->mFinishedAdventure * 101 + mLevel;

	}
	else

	{
	
	aRndSeed += mChallenge->mSurvivalStage * 101 + mApp->mGameMode;

	}

	return aRndSeed;
}

void Board::LoadBackgroundImages()
{
	switch (mBackground)

	{
	case BackgroundType::BACKGROUND_1_DAY:
	
	mLoadedResourceNames.push_back("DelayLoad_Background1");
	
	if ((mApp->IsAdventureMode() && mLevel <= 4) || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED)
	
	{
		
	mLoadedResourceNames.push_back("DelayLoad_BackgroundUnsodded");
	
	}
		break;

	case BackgroundType::BACKGROUND_2_NIGHT:
	
	mLoadedResourceNames.push_back("DelayLoad_Background2");
		break;

	case BackgroundType::BACKGROUND_3_POOL:
	
	mLoadedResourceNames.push_back("DelayLoad_Background3");
		break;

	case BackgroundType::BACKGROUND_4_FOG:
	
	mLoadedResourceNames.push_back("DelayLoad_Background4");
		break;

	case BackgroundType::BACKGROUND_5_ROOF:
	
	mLoadedResourceNames.push_back("DelayLoad_Background5");
		break;

	case BackgroundType::BACKGROUND_6_BOSS:
	
	mLoadedResourceNames.push_back("DelayLoad_Background6");
		break;

	case BackgroundType::BACKGROUND_GREENHOUSE:
	
	mLoadedResourceNames.push_back("DelayLoad_GreenHouseGarden");
	
	mLoadedResourceNames.push_back("DelayLoad_GreenHouseOverlay");
		break;

	case BackgroundType::BACKGROUND_TREEOFWISDOM:
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_TREEOFWISDOM, true);
		break;

	case BackgroundType::BACKGROUND_ZOMBIQUARIUM:
	
	mLoadedResourceNames.push_back("DelayLoad_Zombiquarium");
	
	mLoadedResourceNames.push_back("DelayLoad_GreenHouseOverlay");
		break;

	case BackgroundType::BACKGROUND_MUSHROOM_GARDEN:
	
	mLoadedResourceNames.push_back("DelayLoad_MushroomGarden");
		break;

	default:
		PVZP_ASSERT(false);
		break;

	}


	for (std::string& resource : mLoadedResourceNames)
		PvzpLoadResources(resource.c_str());
}

void Board::PickBackground()
{
	switch (mApp->mGameMode)

	{
	case GameMode::GAMEMODE_ADVENTURE:
	
	if (mLevel <= 1 * LEVELS_PER_AREA)
	
	{
		
	mBackground = BackgroundType::BACKGROUND_1_DAY;
	
	}
		else if (mLevel <= 2 * LEVELS_PER_AREA)
	
	{
		
	mBackground = BackgroundType::BACKGROUND_2_NIGHT;
	
	}
		else if (mLevel <= 3 * LEVELS_PER_AREA)
	
	{
		
	mBackground = BackgroundType::BACKGROUND_3_POOL;
	
	}
		else if (mApp->IsScaryPotterLevel())
	
	{
		
	mBackground = BackgroundType::BACKGROUND_2_NIGHT;
	
	}
		else if (mLevel <= 4 * LEVELS_PER_AREA)
	
	{
		
	mBackground = BackgroundType::BACKGROUND_4_FOG;
	
	}
		else if (mLevel > 5 * LEVELS_PER_AREA)
	
	{
		
	mBackground = BackgroundType::BACKGROUND_6_BOSS;
	
	}
		else if (mLevel < FINAL_LEVEL)
	
	{
		
	mBackground = BackgroundType::BACKGROUND_5_ROOF;
	
	}
		else if (mLevel == FINAL_LEVEL)
	
	{
		
	mBackground = BackgroundType::BACKGROUND_6_BOSS;
	
	}
		else
	
	{
		
	mBackground = BackgroundType::BACKGROUND_1_DAY;
	
	}
		break;

	case GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1:
	case GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_1:
	case GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_1:
	case GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS:
	case GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING:
	case GameMode::GAMEMODE_CHALLENGE_SLOT_MACHINE:
	case GameMode::GAMEMODE_CHALLENGE_SEEING_STARS:
	case GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2:
	case GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT:
	case GameMode::GAMEMODE_CHALLENGE_SUNNY_DAY:
	case GameMode::GAMEMODE_CHALLENGE_RESODDED:
	case GameMode::GAMEMODE_CHALLENGE_BIG_TIME:
	case GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_SUNFLOWER:
	case GameMode::GAMEMODE_CHALLENGE_ICE:
	case GameMode::GAMEMODE_CHALLENGE_SHOVEL:
	case GameMode::GAMEMODE_CHALLENGE_SQUIRREL:
	
	mBackground = BackgroundType::BACKGROUND_1_DAY;
		break;

	case GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_2:
	case GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_2:
	case GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_2:
	case GameMode::GAMEMODE_CHALLENGE_BEGHOULED:
	case GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST:
	case GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT:
	case GameMode::GAMEMODE_CHALLENGE_WHACK_A_ZOMBIE:
	case GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER:
	case GameMode::GAMEMODE_SCARY_POTTER_1:
	case GameMode::GAMEMODE_SCARY_POTTER_2:
	case GameMode::GAMEMODE_SCARY_POTTER_3:
	case GameMode::GAMEMODE_SCARY_POTTER_4:
	case GameMode::GAMEMODE_SCARY_POTTER_5:
	case GameMode::GAMEMODE_SCARY_POTTER_6:
	case GameMode::GAMEMODE_SCARY_POTTER_7:
	case GameMode::GAMEMODE_SCARY_POTTER_8:
	case GameMode::GAMEMODE_SCARY_POTTER_9:
	case GameMode::GAMEMODE_SCARY_POTTER_ENDLESS:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9:
	case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS:
	
	mBackground = BackgroundType::BACKGROUND_2_NIGHT;
		break;

	case GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_3:
	case GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_3:
	case GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_3:
	case GameMode::GAMEMODE_CHALLENGE_LITTLE_TROUBLE:
	case GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA:
	case GameMode::GAMEMODE_CHALLENGE_SPEED:
	case GameMode::GAMEMODE_CHALLENGE_LAST_STAND:
	case GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2:
	case GameMode::GAMEMODE_UPSELL:
	case GameMode::GAMEMODE_INTRO:
	
	mBackground = BackgroundType::BACKGROUND_3_POOL;
		break;

	case GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_4:
	case GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_4:
	case GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_4:
	case GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS:
	case GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL:
	case GameMode::GAMEMODE_CHALLENGE_AIR_RAID:
	case GameMode::GAMEMODE_CHALLENGE_STORMY_NIGHT:
	
	mBackground = BackgroundType::BACKGROUND_4_FOG;
		break;

	case GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_5:
	case GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_5:
	case GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_5:
	case GameMode::GAMEMODE_CHALLENGE_COLUMN:
	case GameMode::GAMEMODE_CHALLENGE_POGO_PARTY:
	case GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY:
	case GameMode::GAMEMODE_CHALLENGE_BUNGEE_BLITZ:
	
	mBackground = BackgroundType::BACKGROUND_5_ROOF;
		break;

	case GameMode::GAMEMODE_CHALLENGE_FINAL_BOSS:
	
	mBackground = BackgroundType::BACKGROUND_6_BOSS;
		break;

	case GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM:
	
	mBackground = BackgroundType::BACKGROUND_ZOMBIQUARIUM;
		break;

	case GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN:
	
	mBackground = BackgroundType::BACKGROUND_GREENHOUSE;
		break;

	case GameMode::GAMEMODE_TREE_OF_WISDOM:
	
	mBackground = BackgroundType::BACKGROUND_TREEOFWISDOM;
		break;

	default:
		PVZP_ASSERT(false);
		break;

	}
	LoadBackgroundImages();


	if (mBackground == BackgroundType::BACKGROUND_1_DAY || mBackground == BackgroundType::BACKGROUND_GREENHOUSE || mBackground == BackgroundType::BACKGROUND_TREEOFWISDOM)

	{
	
	mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[2] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[3] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[5] = PlantRowType::PLANTROW_DIRT;

	
	if (mApp->IsAdventureMode() && mApp->IsFirstTimeAdventureMode())
	
	{
		
	if (mLevel == 1)
		
	{
			
	mPlantRow[0] = PlantRowType::PLANTROW_DIRT;
			
	mPlantRow[1] = PlantRowType::PLANTROW_DIRT;
			
	mPlantRow[3] = PlantRowType::PLANTROW_DIRT;
			
	mPlantRow[4] = PlantRowType::PLANTROW_DIRT;
		
	}
			else if (mLevel == 2 || mLevel == 3)
		
	{
			
	mPlantRow[0] = PlantRowType::PLANTROW_DIRT;
			
	mPlantRow[4] = PlantRowType::PLANTROW_DIRT;
		
	}
	
	}
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED)
	
	{
		
	mPlantRow[0] = PlantRowType::PLANTROW_DIRT;
		
	mPlantRow[4] = PlantRowType::PLANTROW_DIRT;
	
	}

	}
	else if (mBackground == BackgroundType::BACKGROUND_2_NIGHT)

	{
	
	mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[2] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[3] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[5] = PlantRowType::PLANTROW_DIRT;

	}
	else if (mBackground == BackgroundType::BACKGROUND_3_POOL || mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM || mBackground == BackgroundType::BACKGROUND_4_FOG)

	{
	
	mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[2] = PlantRowType::PLANTROW_POOL;
	
	mPlantRow[3] = PlantRowType::PLANTROW_POOL;
	
	mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[5] = PlantRowType::PLANTROW_NORMAL;

	}
	else if (mBackground == BackgroundType::BACKGROUND_5_ROOF || mBackground == BackgroundType::BACKGROUND_6_BOSS)

	{
	
	mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[2] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[3] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
	
	mPlantRow[5] = PlantRowType::PLANTROW_DIRT;

	}
	else

	{
		PVZP_ASSERT(false);

	}


	for (int x = 0; x < MAX_GRID_SIZE_X; x++)

	{
	
	for (int y = 0; y < MAX_GRID_SIZE_Y; y++)
	
	{
		
	if (mPlantRow[y] == PlantRowType::PLANTROW_DIRT)
		
	{
			
	mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_DIRT;
		
	}
			else if (mPlantRow[y] == PlantRowType::PLANTROW_POOL && x >= 0 && x <= 8)
		
	{
			
	mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_POOL;
		
	}
			else if (mPlantRow[y] == PlantRowType::PLANTROW_HIGH_GROUND && x >= 4 && x <= 8)
		
	{
			
	mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_HIGH_GROUND;
		
	}
	
	}

	}

	MTRand aLevelRNG(GetLevelRandSeed());

	if (mLevel == 60)
	{
		AddGraveStones(6, RandRangeInt(2, 3), aLevelRNG);
		AddGraveStones(7, RandRangeInt(2, 3), aLevelRNG);
		AddGraveStones(8, RandRangeInt(2, 3), aLevelRNG);
		AddGraveStones(9, RandRangeInt(2, 3), aLevelRNG);
	}
	if (StageHasGraveStones())

	{
	
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER)
	
	{
		
	AddGraveStones(6, RandRangeInt(1, 2), aLevelRNG);
		
	AddGraveStones(7, RandRangeInt(1, 3), aLevelRNG);
		
	AddGraveStones(8, RandRangeInt(2, 3), aLevelRNG);
	
	}
		else if (mApp->IsWhackAZombieLevel())
	
	{
		
	mChallenge->WhackAZombiePlaceGraves(9);
	
	}
		else if (mBackground == BackgroundType::BACKGROUND_2_NIGHT)
	
	{
		
	if (mApp->IsSurvivalNormal(mApp->mGameMode))
		
	{
			
	AddGraveStones(5, 1, aLevelRNG);
			
	AddGraveStones(6, 1, aLevelRNG);
			
	AddGraveStones(7, 1, aLevelRNG);
			
	AddGraveStones(8, 2, aLevelRNG);
		
	}
			else if (!mApp->IsAdventureMode())
		
	{
			
	AddGraveStones(4, 1, aLevelRNG);
			
	AddGraveStones(5, 1, aLevelRNG);
			
	AddGraveStones(6, 2, aLevelRNG);
			
	AddGraveStones(7, 2, aLevelRNG);
			
	AddGraveStones(8, 3, aLevelRNG);
		
	}
			else if (mLevel == 11 || mLevel == 12 || mLevel == 13)
		
	{
			
	AddGraveStones(6, 1, aLevelRNG);
			
	AddGraveStones(7, 1, aLevelRNG);
			
	AddGraveStones(8, 2, aLevelRNG);
		
	}
			else if (mLevel == 14 || mLevel == 16)
		
	{
			
	AddGraveStones(5, 1, aLevelRNG);
			
	AddGraveStones(6, 1, aLevelRNG);
			
	AddGraveStones(7, 2, aLevelRNG);
			
	AddGraveStones(8, 3, aLevelRNG);
		
	}
			else if (mLevel == 17 || mLevel == 18 || mLevel == 19)
		
	{
			
	AddGraveStones(4, 1, aLevelRNG);
			
	AddGraveStones(5, 2, aLevelRNG);
			
	AddGraveStones(6, 2, aLevelRNG);
			
	AddGraveStones(7, 3, aLevelRNG);
			
	AddGraveStones(8, 3, aLevelRNG);
		
	}
			else if (mLevel >= 20)
		
	{
			
	AddGraveStones(3, 1, aLevelRNG);
			
	AddGraveStones(4, 2, aLevelRNG);
			
	AddGraveStones(5, 2, aLevelRNG);
			
	AddGraveStones(6, 2, aLevelRNG);
			
	AddGraveStones(7, 3, aLevelRNG);
			
	AddGraveStones(8, 3, aLevelRNG);
		
	}
			else
		
	{
				PVZP_ASSERT(false);
		
	}
	
	}

	}
	PickSpecialGraveStone();
}

void Board::InitZombieWavesForLevel(int theForLevel)
{

	if (mApp->IsWhackAZombieLevel() || (mApp->IsWallnutBowlingLevel() && !mApp->IsFirstTimeAdventureMode()))

	{
	
	mChallenge->InitZombieWaves();
	
	return;

	}


	for (int aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType++)

	{
	
	mZombieAllowed[aZombieType] = CanZombieSpawnOnLevel(static_cast<ZombieType>(aZombieType), theForLevel);

	}
}

bool Board::IsZombieWaveDistributionOk()
{

	if (!mApp->IsAdventureMode())
	
	return true;


	int aZombieTypeCount[ZombieType::NUM_ZOMBIE_TYPES] = { 0 };

	for (int aWave = 0; aWave < mNumWaves; aWave++)

	{
	
	for (int aIndex = 0; aIndex < MAX_ZOMBIES_IN_WAVE; aIndex++)
	
	{
		
	ZombieType aZombieType = mZombiesInWave[aWave][aIndex];
		
	if (aZombieType == ZombieType::ZOMBIE_INVALID)
		
	{
				break;
		
	}

			PVZP_ASSERT(aZombieType >= 0 && aZombieType < ZombieType::NUM_ZOMBIE_TYPES);
		
	aZombieTypeCount[aZombieType]++;
	
	}

	}


	for (ZombieType aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType = static_cast<ZombieType>(static_cast<int>(aZombieType) + 1))

	{
	
	if (aZombieType != ZombieType::ZOMBIE_YETI && CanZombieSpawnOnLevel(aZombieType, mLevel) && aZombieTypeCount[aZombieType] == 0)
	
	{
			PvzpLogLn("Didn't spawn required zombie {}, level {}", GetZombieDefinition(aZombieType).mZombieName, mLevel);
		
	return false;
	
	}

	}

	return true;
}

void Board::InitZombieWaves()
{
	memset(mZombieAllowed, false, sizeof(mZombieAllowed));

	if (mApp->IsAdventureMode())

	{
		InitZombieWavesForLevel(mLevel);

	}
	else

	{
	
	mChallenge->InitZombieWaves();

	}
	PickZombieWaves();
	PVZP_ASSERT(IsZombieWaveDistributionOk());


	mCurrentWave = 0;

	mTotalSpawnedWaves = 0;

	mApp->mSawYeti = false;

	if (mApp->IsFirstTimeAdventureMode() && mLevel == 2)

	{
	
	mZombieCountDown = ZOMBIE_COUNTDOWN * 2;

	}
	else if (mApp->IsSurvivalMode() && mChallenge->mSurvivalStage > 0)

	{
	
	mZombieCountDown = ZOMBIE_COUNTDOWN_RANGE;

	}
	else

	{
	
	mZombieCountDown = ZOMBIE_COUNTDOWN_FIRST_WAVE;
	if (mApp->IsAdventureMode() && mLevel == 50)
	{
		mZombieCountDown = 600;
	}

	}


	mZombieHealthWaveStart = 0;

	mLastBungeeWave = 0;

	mProgressMeterWidth = 0;

	mHugeWaveCountDown = 0;

	mLevelAwardSpawned = false;

	mZombieCountDownStart = mZombieCountDown;

	mZombieHealthToNextWave = -1;
}

void Board::FreezeEffectsForCutscene(bool theFreeze)
{

	for (PvzpParticleSystem* aParticle : mApp->mEffectSystem->mParticleHolder->mParticleSystems)

	{
	
	if (aParticle->mDead)
			continue;
	
	if (aParticle->mEffectType == ParticleEffect::PARTICLE_GRAVE_BUSTER)
	
	{
		
	aParticle->mDontUpdate = theFreeze;
	
	}
		else if (aParticle->mEffectType == ParticleEffect::PARTICLE_POOL_SPARKLY && mIceTrapCounter == 0)
	
	{
		
	aParticle->mDontUpdate = theFreeze;
	
	}

	}


	for (Reanimation* aReanim : mApp->mEffectSystem->mReanimationHolder->mReanimations)

	{
	
	if (aReanim->mDead)
			continue;
	
	if (aReanim->mReanimationType == ReanimationType::REANIM_SLEEPING)
	
	{
		
	aReanim->mAnimRate = theFreeze ? 0.0f : RandRangeFloat(6, 8);
	
	}

	}
}

void Board::InitSurvivalStage()
{
	RefreshSeedPacketFromCursor();

	mApp->mSoundSystem->GamePause(true);
	FreezeEffectsForCutscene(true);

	mLevelComplete = false;
	InitZombieWaves();

	mApp->mGameScene = GameScenes::SCENE_LEVEL_INTRO;

	mApp->ShowSeedChooserScreen();

	mCutScene->StartLevelIntro();

	mSeedBank->UpdateWidth();


	for (int i = 0; i < SEEDBANK_MAX; i++)

	{
	
	SeedPacket* aPacket = &mSeedBank->mSeedPackets[i];
	
	aPacket->mX = GetSeedPacketPositionX(i);
	
	aPacket->mPacketType = SeedType::SEED_NONE;

	}


	if (StageHasFog())

	{
	
	mFogBlownCountDown = FOG_BLOW_RETURN_TIME;

	}

	for (int j = 0; j < MAX_GRID_SIZE_Y; j++)

	{
	
	mWaveRowGotLawnMowered[j] = -100;

	}
}

Rect Board::GetShovelButtonRect()
{
	Rect aRect(GetSeedBankExtraWidth() + 456, 0, Sexy::IMAGE_SHOVELBANK->GetWidth(), Sexy::IMAGE_SHOVELBANK->GetHeight());

	if (mApp->IsSlotMachineLevel() || mApp->IsSquirrelLevel())

	{
	
	aRect.mX = 600;

	}

	return aRect;
}

void Board::GetZenButtonRect(GameObjectType theObjectType, Rect& theRect)
{

	// theRect must be pre-initialized with the shovel button rect; this function only adjusts its X

	theRect.mX = 30;

	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)

	{
	
	return;

	}


	bool usable = true;

	for (int anObject = GameObjectType::OBJECT_TYPE_WATERING_CAN; anObject <= GameObjectType::OBJECT_TYPE_WHEELBARROW; anObject++)

	{
	
	if (!CanUseGameObject((GameObjectType)anObject))
	
	{
			usable = false;
			break;
	
	}

	}

	if (usable)

	{
		theRect.mX = 0;

	}


	int aShovelWidth = Sexy::IMAGE_SHOVELBANK->GetWidth();

	for (int anObject = GameObjectType::OBJECT_TYPE_WATERING_CAN; anObject < theObjectType; anObject++)

	{
	
	if (CanUseGameObject((GameObjectType)anObject))
	
	{
			theRect.mX += aShovelWidth;
	
	}

	}

	//return theRect;
}

void Board::InitLevel()
{

	mMainCounter = 0;

	mBoardUpdateCounter = 0;

	mEnableGraveStones = false;

	mSodPosition = 0;

	mPrevBoardResult = mApp->mBoardResult;

	GameMode aGameMode = mApp->mGameMode;

	if (aGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM && aGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	mApp->mMusic->StopAllMusic();

	}

	mLevel = mApp->IsAdventureMode() ? mApp->mPlayerInfo->mLevel : 0;
	PickBackground();
	InitZombieWaves();

	if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
	
	mApp->IsScaryPotterLevel() || mApp->IsWhackAZombieLevel())

	{
	
	mSunMoney = 0;

	}
	else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)

	{
	
	mSunMoney = 5000;

	}
	else if (mApp->IsIZombieLevel())

	{
	
	mSunMoney = 150;

	}
	else if (mApp->IsAdventureMode() && mLevel == 60)

	{
	
	mSunMoney = 500;

	}
	else if (mApp->IsFirstTimeAdventureMode() && mLevel == 1)

	{
	
	mSunMoney = ModConfig::ADVENTURE_FIRST_LEVEL_SUN;	
	// 改版：原�?150

	}
	else

	{
	
	mSunMoney = ModConfig::ADVENTURE_START_SUN;			
	// 改版：原�?50

	}

	std::fprintf(stderr, "[PVZ-MOD] board created: level=%d mode=%d sun=%d\n", mLevel, (int)aGameMode, mSunMoney);

	// 改版调试：自动种一株向日葵（自动化测试用）

	if (SDL_getenv("PVZ_MOD_AUTO_PLANT_SUNFLOWER") != nullptr)

	{
		try
	
	{
		
	AddPlant(1, 2, SeedType::SEED_SUNFLOWER);
			std::fprintf(stderr, "[PVZ-MOD] auto planted sunflower at (1,2)\n");
	
	}
		catch (...)
	
	{
			std::fprintf(stderr, "[PVZ-MOD] auto plant sunflower failed\n");
	
	}

	}

	// 改版调试：PVZ_MOD_TESTSUN=<数�? 覆盖起始阳光，仅供自动化测试

	const char* aTestSun = SDL_getenv("PVZ_MOD_TESTSUN");

	if (aTestSun != nullptr)

	{
	
	mSunMoney = std::atoi(aTestSun);
		std::fprintf(stderr, "[PVZ-MOD] test sun override = %d\n", mSunMoney);

	}


	// 改版调试：PVZ_MOD_TEST_CONE=1 在第 2 行放三株豌豆射手 + 一只路障僵�?+ 一只普通僵尸，

	// 用于验证"防具挨打掉落 �?后续僵尸捡起"；第 3 行另外放一株豌豆射�?+ 一块已掉落的防具，

	// 用于验证"植物能打掉地面上的防�?�?
	if (SDL_getenv("PVZ_MOD_TEST_CONE") != nullptr)

	{
	
	for (int aCol = 1; aCol <= 3; aCol++)
	
	{
		
	AddPlant(aCol, 2, SeedType::SEED_PEASHOOTER);
	
	}
	
	Zombie* aConeZombie = AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aConeZombie != nullptr)
	
	{
		
	aConeZombie->mPosX = 700.0f;
		
	aConeZombie->mX = 700;
	
	}
	
	// [PVZ-MOD] 铁桶：同一行再放一只铁桶僵�?	
	Zombie* aBucketZombie = AddZombieInRow(ZombieType::ZOMBIE_PAIL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aBucketZombie != nullptr)
	
	{
		
	aBucketZombie->mPosX = 940.0f;
		
	aBucketZombie->mX = 940;
	
	}
	
	Zombie* aNormalZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aNormalZombie != nullptr)
	
	{
		
	aNormalZombie->mPosX = 860.0f;
		
	aNormalZombie->mX = 860;
	
	}
		std::fprintf(stderr, "[PVZ-MOD] test cone setup: peashooters(1..3,2) + cone zombie + normal zombie\n");

	
	// �?3 行：验证植物能打掉地面上的防�?	
	AddPlant(1, 3, SeedType::SEED_PEASHOOTER);
	
	if (ModSpawnDroppedArmor(5, 3, 200, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE) != nullptr &&
		ModSpawnDroppedArmor(7, 3, 200, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET) != nullptr)
	
	{
			std::fprintf(stderr, "[PVZ-MOD] test dropped cone spawned at (5,3) with 200 hp\n");
	
	}

	}


	// 改版测试：PVZ_MOD_TEST_WAVE2=1 验证第二批植物改动（反伤/回血/掉阳�?打防�?卸甲�?
	if (SDL_getenv("PVZ_MOD_TEST_WAVE2") != nullptr)

	{
	
	Plant* aTallnut = AddPlant(1, 0, SeedType::SEED_TALLNUT);
	
	Plant* aWallnut = AddPlant(1, 1, SeedType::SEED_WALLNUT);
	
	AddPlant(1, 2, SeedType::SEED_TORCHWOOD);
	
	for (int aRow = 0; aRow <= 2; aRow++)
	
	{
		
	Zombie* aZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, aRow, Zombie::ZOMBIE_WAVE_DEBUG);
		
	if (aZ != nullptr)
		
	{
			
	aZ->mPosX = 150.0f;
			
	aZ->mX = 150;
		
	}
	
	}
	
	if (aTallnut != nullptr)
	
	{
			std::fprintf(stderr, "[PVZ-MOD] test tallnut health=%d max=%d\n", aTallnut->mPlantHealth, aTallnut->mPlantMaxHealth);
	
	}
	
	// 花盆回血：花盆上放一株半血向日�?	
	AddPlant(3, 3, SeedType::SEED_FLOWERPOT);
	
	Plant* aSun = AddPlant(3, 3, SeedType::SEED_SUNFLOWER);
	
	if (aSun != nullptr)
	
	{
		
	aSun->mPlantHealth = 100;
		
	aSun->mPlantMaxHealth = 300;
	
	}
	
	// 海蘑菇回血
	
	Plant* aSea = AddPlant(1, 4, SeedType::SEED_SEASHROOM);
	
	if (aSea != nullptr)
	
	{
		
	aSea->mPlantHealth = 50;
		
	aSea->SetSleeping(false); // [PVZ-MOD] 白天蘑菇在睡觉，测试时叫�?	
	}
	
	Zombie* aSeaZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 4, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aSeaZ != nullptr)
	
	{
		
	aSeaZ->mPosX = 360.0f;
		
	aSeaZ->mX = 360;
	
	}
	
	// 杨桃掉阳�?	
	AddPlant(4, 1, SeedType::SEED_STARFRUIT);
	
	Zombie* aStarZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aStarZ != nullptr)
	
	{
		
	aStarZ->mPosX = 470.0f;
		
	aStarZ->mX = 470;
	
	}
	
	// 星星果穿透测试：同一行再放两只僵尸
	for (int aStarExtra = 0; aStarExtra < 2; aStarExtra++)
	{
		Zombie* aExtra = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
		if (aExtra != nullptr)
		{
			aExtra->mPosX = 530.0f + aStarExtra * 60.0f;
			aExtra->mX = aExtra->mPosX;
		}
	}
	
	if (SDL_getenv("PVZ_MOD_TEST_STAR") != nullptr)
	{
		AddPlant(6, 2, SeedType::SEED_STARFRUIT);
		ModSpawnDroppedArmor(2, 2, 50, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
		for (int aStarTest = 0; aStarTest < 3; aStarTest++)
		{
			Zombie* aTestZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
			if (aTestZ != nullptr)
			{
				aTestZ->mPosX = 250.0f - aStarTest * 50.0f;
				aTestZ->mX = aTestZ->mPosX;
			}
		}
		std::fprintf(stderr, "[PVZ-MOD] test star: starfruit (6,2) + 3 zombies left row2\n");
	}
	
	// 大蒜减速：大蒜 + 一只正在啃的僵�?	
	AddPlant(4, 3, SeedType::SEED_GARLIC);
	
	Zombie* aGarlicZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aGarlicZ != nullptr)
	
	{
		
	aGarlicZ->mPosX = 470.0f;
		
	aGarlicZ->mX = 470;
	
	}
	
	// 仙人掌打地面防具
	
	AddPlant(5, 0, SeedType::SEED_CACTUS);
		ModSpawnDroppedArmor(6, 0, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
	
	Zombie* aCactusZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 0, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aCactusZ != nullptr)
	
	{
		
	aCactusZ->mPosX = 700.0f;
		
	aCactusZ->mX = 700;
	
	}
	
	// 地刺打地面防�?	
	AddPlant(5, 1, SeedType::SEED_SPIKEWEED);
		ModSpawnDroppedArmor(5, 1, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET);
	
	// 路灯花卸�?+ 冻结
	
	AddPlant(6, 3, SeedType::SEED_PLANTERN);
	
	Zombie* aConeZ2 = AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aConeZ2 != nullptr)
	
	{
		
	aConeZ2->mPosX = 700.0f;
		
	aConeZ2->mX = 700;
	
	}
	
	Zombie* aPailZ2 = AddZombieInRow(ZombieType::ZOMBIE_PAIL, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aPailZ2 != nullptr)
	
	{
		
	aPailZ2->mPosX = 780.0f;
		
	aPailZ2->mX = 780;
	
	}
		std::fprintf(stderr, "[PVZ-MOD] test wave2 setup done\n");

	}


	// 改版测试：PVZ_MOD_TEST_ICE=1 验证冰菇冻结防具

	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_BATCH3=1 验证土豆�?/ 金盏�?/ 磁力�?/ 大喷�?
	if (SDL_getenv("PVZ_MOD_TEST_BATCH3") != nullptr)

	{
	
	// �?0 行：土豆�?+ 靠近的僵尸（验证立即就绪 + 3x3 爆炸�?	
	Plant* aMine = AddPlant(1, 0, SeedType::SEED_POTATOMINE);
	
	Zombie* aMineZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 0, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aMineZ != nullptr)
	
	{
		
	aMineZ->mPosX = 210.0f;
		
	aMineZ->mX = 210;
	
	}
	
	// �?1 行：金盏�?+ 两块地面防具（验证清�?+ 掉金币）
		ModSpawnDroppedArmor(4, 1, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
		ModSpawnDroppedArmor(6, 1, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET);
	
	Plant* aMarigold = AddPlant(1, 1, SeedType::SEED_MARIGOLD);
	
	// �?2 行：磁力�?+ 铁桶僵尸（验证吸头盔 + 消化得金币）
	
	Plant* aMagnet = AddPlant(1, 2, SeedType::SEED_MAGNETSHROOM);
	
	Zombie* aPailZ = AddZombieInRow(ZombieType::ZOMBIE_PAIL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aPailZ != nullptr)
	
	{
		
	aPailZ->mPosX = 620.0f;
		
	aPailZ->mX = 620;
	
	}
	
	// �?3 行：大喷�?+ 地面铁桶（验证群攻打防具 / 击退�?	
	Plant* aFume = AddPlant(1, 3, SeedType::SEED_FUMESHROOM);
	
	if (aFume != nullptr)
	
	{
		
	aFume->SetSleeping(false);
	
	}
		ModSpawnDroppedArmor(3, 3, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET);
		std::fprintf(stderr, "[PVZ-MOD] test batch3 setup done\n");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_SQUASH=1 验证窝瓜砸完后卡牌回到卡�?
	if (SDL_getenv("PVZ_MOD_TEST_SQUASH") != nullptr)

	{
	
	AddPlant(2, 1, SeedType::SEED_SQUASH);
	
	Zombie* aSquashZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aSquashZombie != nullptr)
	
	{
		
	aSquashZombie->mPosX = 430.0f;
		
	aSquashZombie->mX = 430;
	
	}
		std::fprintf(stderr, "[PVZ-MOD] test squash setup done\n");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_LILYPAD=1 验证僵尸踩睡莲同归于�?
	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_TANGLEKELP=1 验证水草周期性拖僵尸 + 水上防具缠绕阻拦

	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_SQUASHIDLE=1 验证窝瓜空闲超时后原地掉免费�?
	if (SDL_getenv("PVZ_MOD_TEST_SQUASHIDLE") != nullptr)

	{
	
	AddPlant(3, 2, SeedType::SEED_SQUASH);
		std::fprintf(stderr, "[PVZ-MOD] test squashidle setup: squash at (3,2), no zombies nearby\n");

	}


	if (SDL_getenv("PVZ_MOD_TEST_TANGLEKELP") != nullptr)

	{
	
	// �?2 行（水面）：水草 + 走过来的僵尸 -> 被缠入水下；旁边水面的掉落铁�?-> 被缠�?	
	AddPlant(3, 2, SeedType::SEED_TANGLEKELP);
	
	Zombie* aDragZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aDragZombie != nullptr)
	
	{
		
	aDragZombie->mPosX = 560.0f;
		
	aDragZombie->mX = 560;
	
	}
	
	// �?3 行（水面）：已经被缠上的防具 + 走过来的僵尸 -> 被挡�?	
		GridItem* aBlockItem = ModSpawnDroppedArmor(2, 3, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
	
	if (aBlockItem != nullptr)
	
	{
		
	aBlockItem->mModTangleCounter = ModConfig::TANGLEKELP_ARMOR_TANGLE_TIME * 8;  // 测试用：拉长到僵尸走过来还在缠绕状�?	
	}
	
	ZombieType aBlockType = SDL_getenv("PVZ_MOD_TEST_TANGLE_DOLPHIN") != nullptr
		? ZombieType::ZOMBIE_DOLPHIN_RIDER : ZombieType::ZOMBIE_NORMAL;
	Zombie* aBlockZombie = AddZombieInRow(aBlockType, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aBlockZombie != nullptr)
	
	{
		
	aBlockZombie->mPosX = (aBlockType == ZombieType::ZOMBIE_DOLPHIN_RIDER) ? 710.0f : 450.0f;
		
	aBlockZombie->mX = (aBlockType == ZombieType::ZOMBIE_DOLPHIN_RIDER) ? 710 : 450;
	
	}
		std::fprintf(stderr, "[PVZ-MOD] test tanglekelp setup: kelp (3,2) for dragging, tangled cone (2,3) for blocking, blocker type %d\n", (int)aBlockType);

	}


	if (SDL_getenv("PVZ_MOD_TEST_LILYPAD") != nullptr)

	{
	
	Plant* aPad = AddPlant(2, 2, SeedType::SEED_LILYPAD);
	
	Zombie* aPadZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aPadZombie != nullptr)
	
	{
		
	aPadZombie->mPosX = 620.0f;
		
	aPadZombie->mX = 620;
	
	}
		std::fprintf(stderr, "[PVZ-MOD] test lilypad setup: %s, zombie in row 2\n",
		
	aPad != nullptr ? "lily pad at (2,2)" : "lily pad FAILED");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_BATCH5=1 验证胆小菇完整恐惧形�?
	if (SDL_getenv("PVZ_MOD_TEST_BATCH5") != nullptr)

	{
	
	// �?1 行：胆小菇；�?2 行僵尸从右边走过来（靠近 -> 缩起掉阳光；走过�?-> 站起来继续打�?	
	Plant* aDuckPlant = AddPlant(1, 1, SeedType::SEED_SCAREDYSHROOM);
	
	if (aDuckPlant != nullptr)
	
	{
		
	aDuckPlant->SetSleeping(false);
	
	}
	
	Zombie* aDuckZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aDuckZombie != nullptr)
	
	{
		
	aDuckZombie->mPosX = 560.0f;
		
	aDuckZombie->mX = 560;
	
	}
	
	// �?3 行：胆小�?+ 同排远处僵尸（始终保持站立，远距射速更快）
	
	Plant* aCalmPlant = AddPlant(1, 3, SeedType::SEED_SCAREDYSHROOM);
	
	if (aCalmPlant != nullptr)
	
	{
		
	aCalmPlant->SetSleeping(false);
	
	}
	
	Zombie* aCalmZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aCalmZombie != nullptr)
	
	{
		
	aCalmZombie->mPosX = 900.0f;
		
	aCalmZombie->mX = 900;
	
	}
		std::fprintf(stderr, "[PVZ-MOD] test batch5 setup done\n");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_ARMORDETAIL=1 验证磁力菇消化给�?+ 金盏花按种类结算

	if (SDL_getenv("PVZ_MOD_TEST_ARMORDETAIL") != nullptr)

	{
	
	// �?1 行：磁力�?+ 铁桶僵尸（原版吸走铁桶，消化完给金币�?	
	Plant* aMagnet = AddPlant(1, 1, SeedType::SEED_MAGNETSHROOM);
	
	if (aMagnet != nullptr)
		
	aMagnet->SetSleeping(false);  // 白天关测试：蘑菇默认睡着，唤醒才能吸铁质防具
	
	Zombie* aPail = AddZombieInRow(ZombieType::ZOMBIE_PAIL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aPail != nullptr)
	
	{
		
	aPail->mPosX = 420.0f;
		
	aPail->mX = 420;
	
	}
	
	// �?2 行：金盏�?+ 一块路�?+ 一块铁桶（按种类加权结算金币）
		ModSpawnDroppedArmor(4, 2, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
		ModSpawnDroppedArmor(5, 2, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET);
	
	AddPlant(1, 2, SeedType::SEED_MARIGOLD);
		std::fprintf(stderr, "[PVZ-MOD] test armordetail setup: magnet (1,1)+pail 420, marigold (1,2)+cone/bucket\n");

	}



	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_CARDS=1 验证金盏花产�?+ 三种卡牌

	if (SDL_getenv("PVZ_MOD_TEST_CARDS") != nullptr)

	{
	
	int aCardsKind = std::atoi(SDL_getenv("PVZ_MOD_TEST_CARDS"));
	
	Plant* aMarigold = AddPlant(1, 1, SeedType::SEED_MARIGOLD);
	
	if (aMarigold != nullptr)
	
	{
		
	aMarigold->mLaunchCounter = 60000;
	
	}

	
	int aCardX = 280;
	
	int aCardY = 240;
		CoinType aCardCoinType = CoinType::COIN_USABLE_SEED_PACKET;
		Coin* aCard = AddCoin(aCardX, aCardY, aCardCoinType, CoinMotion::COIN_MOTION_FROM_PLANT);
	
	if (aCard != nullptr)
	
	{
		
	aCard->mModCardKind = aCardsKind;
		
	if (aCardsKind == 3)
			
	aCard->mUsableSeedType = SeedType::SEED_CHERRYBOMB;
			else
			
	aCard->mUsableSeedType = SeedType::SEED_CABBAGEPULT;
	
	}

	
	for (int aRow = 0; aRow < 5; aRow++)
	
	{
		
	Zombie* aZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, aRow, Zombie::ZOMBIE_WAVE_DEBUG);
		
	if (aZ != nullptr)
		
	{
			
	aZ->mPosX = 720.0f;
			
	aZ->mX = 720;
		
	}
	
	}
		std::fprintf(stderr, "[PVZ-MOD] test cards setup: marigold (1,1), card kind %d at (%d, %d)\n",
		
	aCardsKind, aCardX, aCardY);

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_COFFEE=1 验证咖啡豆唤�?+ 加快蘑菇生长

	if (SDL_getenv("PVZ_MOD_TEST_COFFEE") != nullptr)

	{
	
	// �?1 行：白天（睡着）的阳光�?+ 一颗咖啡豆种在上面
	
	Plant* aSunShroom = AddPlant(2, 1, SeedType::SEED_SUNSHROOM);
	
	Plant* aCoffee = AddPlant(2, 1, SeedType::SEED_INSTANT_COFFEE);
		std::fprintf(stderr, "[PVZ-MOD] test coffee setup: sun-shroom %s, coffee bean %s (asleep in day)\n",
		
	aSunShroom != nullptr ? "ok" : "FAILED", aCoffee != nullptr ? "ok" : "FAILED");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_HYPNO=1 验证被魅惑僵尸攻击力提升

	if (SDL_getenv("PVZ_MOD_TEST_HYPNO") != nullptr)

	{
	
	// �?1 行：魅惑�?+ 一只普通僵尸（吃掉魅惑菇后变魅惑），右边再放一只僵尸当靶子
	
	Plant* aHypno = AddPlant(1, 1, SeedType::SEED_HYPNOSHROOM);
	
	if (aHypno != nullptr)
	
	{
		
	aHypno->SetSleeping(false);  // 白天关测试：魅惑菇白天默认睡着，唤醒才能被吃出魅惑
	
	}
	
	Zombie* aVictim = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aVictim != nullptr)
	
	{
		
	aVictim->mPosX = 430.0f;
		
	aVictim->mX = 430;
	
	}
	
	Zombie* aFodder = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aFodder != nullptr)
	
	{
		
	aFodder->mPosX = 760.0f;
		
	aFodder->mX = 760;
	
	}
		std::fprintf(stderr, "[PVZ-MOD] test hypno setup: hypno-shroom (1,1), zombie 430, fodder 760\n");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_GRAVEBUSTER=1 验证墓碑吞噬者留下回血地砖

	if (SDL_getenv("PVZ_MOD_TEST_GRAVEBUSTER") != nullptr)

	{
	
	AddAGraveStone(3, 2);
	
	Plant* aBuster = AddPlant(3, 2, SeedType::SEED_GRAVEBUSTER);
		std::fprintf(stderr, "[PVZ-MOD] test gravebuster setup: gravestone + grave buster at (3,2) %s\n",
		
	aBuster != nullptr ? "ok" : "FAILED");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_BATCH4=1 验证阳光�?/ 小喷�?/ 胆小�?
	if (SDL_getenv("PVZ_MOD_TEST_BATCH4") != nullptr)

	{
	
	// �?0 行：向日�?+ 叠种的阳光菇（应立刻�?25 阳光并消失）
	
	AddPlant(1, 0, SeedType::SEED_SUNFLOWER);
	
	AddPlant(1, 0, SeedType::SEED_SUNSHROOM);
	
	// �?1 行：单独种的阳光菇（长大 -> 给大阳光 -> 消失�?	
	AddPlant(1, 1, SeedType::SEED_SUNSHROOM);
	
	// �?2 行：小喷�?+ 僵尸（长�?-> 一次吐多发�?	
	Plant* aPuff = AddPlant(1, 2, SeedType::SEED_PUFFSHROOM);
	
	if (aPuff != nullptr)
	
	{
		
	aPuff->SetSleeping(false);
	
	}
	
	Zombie* aPuffZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aPuffZ != nullptr)
	
	{
		
	aPuffZ->mPosX = 330.0f;
		
	aPuffZ->mX = 330;
	
	}
	
	// �?3 行：胆小�?+ 近处僵尸（恐惧产阳光；被吃掉时再掉阳光）
	
	Plant* aScaredy = AddPlant(1, 3, SeedType::SEED_SCAREDYSHROOM);
	
	if (aScaredy != nullptr)
	
	{
		
	aScaredy->SetSleeping(false);
	
	}
	
	Zombie* aScaredyZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aScaredyZ != nullptr)
	
	{
		
	aScaredyZ->mPosX = 260.0f;
		
	aScaredyZ->mX = 260;
	
	}
		std::fprintf(stderr, "[PVZ-MOD] test batch4 setup done\n");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_REPEATER=1 验证双发射手两种形�?
	if (SDL_getenv("PVZ_MOD_TEST_REPEATER_STACK") != nullptr)

	{
	
	// [PVZ-MOD] 旧叠种测试，保留仅供对比；新的合并测试走 PVZ_MOD_TEST_REPEATER
	// �?0 行：单独种植的双发射手（攻速加倍）
	
	AddPlant(1, 0, SeedType::SEED_REPEATER);
	
	Zombie* aAloneZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 0, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aAloneZ != nullptr)
	
	{
		
	aAloneZ->mPosX = 560.0f;
		
	aAloneZ->mX = 560;
	
	}
	
	// �?1 行：豌豆射手 + 叠在上面的双发射手（三线�?	
	AddPlant(1, 1, SeedType::SEED_PEASHOOTER);
	
	AddPlant(1, 1, SeedType::SEED_REPEATER);
	
	for (int aRow = 0; aRow <= 2; aRow++)
	
	{
		
	if (aRow == 0)
				continue;
		
	Zombie* aRowZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, aRow, Zombie::ZOMBIE_WAVE_DEBUG);
		
	if (aRowZ != nullptr)
		
	{
			
	aRowZ->mPosX = 600.0f;
			
	aRowZ->mX = 600;
		
	}
	
	}
	
	// �?2 行：三线射手 + 叠在上面的双发射手（精确三线双发�?	
	AddPlant(1, 2, SeedType::SEED_THREEPEATER);
	
	AddPlant(1, 2, SeedType::SEED_REPEATER);
	
	// �?3 行：豌豆射手 + 叠种双发射手，对面放一只路障僵尸（验证穿甲打本体）
	
	AddPlant(1, 3, SeedType::SEED_PEASHOOTER);
	
	AddPlant(1, 3, SeedType::SEED_REPEATER);
	
	Zombie* aConeZ = AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aConeZ != nullptr)
	
	{
		
	aConeZ->mPosX = 520.0f;
		
	aConeZ->mX = 520;
	
	}
		std::fprintf(stderr, "[PVZ-MOD] test repeater setup done (row2: repeater on threepeater, row3: repeater on peashooter vs cone)\n");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_BATCH6=1 验证寒冰溅射 / 投手打防�?/ 炸弹与辣椒烧防具

	if (SDL_getenv("PVZ_MOD_TEST_BATCH6") != nullptr)

	{
	
	// �?0 行：寒冰射手 + 挤在一起的 3 只僵尸（验证 3x3 溅射�?	
	AddPlant(1, 0, SeedType::SEED_SNOWPEA);
	
	for (int i = 0; i < 3; i++)
	
	{
		
	Zombie* aZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 0, Zombie::ZOMBIE_WAVE_DEBUG);
		
	if (aZ != nullptr)
		
	{
			
	aZ->mPosX = 520.0f + 40.0f * i;
			
	aZ->mX = static_cast<int>(aZ->mPosX);
		
	}
	
	}
	
	// �?1 行：西瓜投手 + 路障僵尸（验证击落头盔）
	
	AddPlant(1, 1, SeedType::SEED_MELONPULT);
	
	Zombie* aConeZ = AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aConeZ != nullptr) { aConeZ->mPosX = 520.0f; aConeZ->mX = 520; }
	
	// �?2 行：玉米投手 + 铁桶僵尸（验证黄油减速）
	
	AddPlant(1, 2, SeedType::SEED_KERNELPULT);
	
	Zombie* aPailZ = AddZombieInRow(ZombieType::ZOMBIE_PAIL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aPailZ != nullptr) { aPailZ->mPosX = 520.0f; aPailZ->mX = 520; }
	
	// �?3 行：樱桃炸弹 + 两块地面防具（验证炸飞）
		ModSpawnDroppedArmor(2, 3, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
		ModSpawnDroppedArmor(4, 3, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET);
	
	AddPlant(3, 3, SeedType::SEED_CHERRYBOMB);
	
	// �?4 行：火爆辣椒 + 一块地面防具（验证整列烧防具）
		ModSpawnDroppedArmor(3, 4, 800, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET);
	
	AddPlant(2, 4, SeedType::SEED_JALAPENO);
		std::fprintf(stderr, "[PVZ-MOD] test batch6 setup done\n");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_BATCH7=1 验证大嘴花吃戴甲僵尸 / 土豆雷炸防具 / 卷心菜投�?
	if (SDL_getenv("PVZ_MOD_TEST_BATCH7") != nullptr)

	{
	
	// �?0 行：大嘴�?+ 路障僵尸（吃掉后掉防具、自己死亡）
	
	AddPlant(1, 0, SeedType::SEED_CHOMPER);
	
	Zombie* aConeZ = AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 0, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aConeZ != nullptr) { aConeZ->mPosX = 200.0f; aConeZ->mX = 200; }
	
	// �?1 行：土豆�?+ 僵尸 + 旁边两块地面防具
	
	AddPlant(2, 1, SeedType::SEED_POTATOMINE);
		ModSpawnDroppedArmor(2, 1, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
		ModSpawnDroppedArmor(3, 1, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET);
	
	Zombie* aMineZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aMineZ != nullptr) { aMineZ->mPosX = 330.0f; aMineZ->mX = 330; }
	
	// �?2 行：卷心菜投�?+ 路障僵尸
	
	AddPlant(1, 2, SeedType::SEED_CABBAGEPULT);
	
	Zombie* aCabZ = AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aCabZ != nullptr) { aCabZ->mPosX = 520.0f; aCabZ->mX = 520; }
		std::fprintf(stderr, "[PVZ-MOD] test batch7 setup done\n");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_THREEPEATER=1 验证三线射手三颗豌豆全向追踪、优先无甲僵�?
	if (SDL_getenv("PVZ_MOD_TEST_THREEPEATER") != nullptr)

	{
	
	AddPlant(1, 1, SeedType::SEED_THREEPEATER);
	
	// �?1 行放一只很近的铁桶僵尸，用来验�?优先无甲"：追踪豌豆应该绕过它
	
	Zombie* aArmoredZ = AddZombieInRow(ZombieType::ZOMBIE_PAIL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aArmoredZ != nullptr) { aArmoredZ->mPosX = 300.0f; aArmoredZ->mX = 300; }
	
	Zombie* aUpZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 0, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aUpZ != nullptr) { aUpZ->mPosX = 560.0f; aUpZ->mX = 560; }
	
	Zombie* aDownZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aDownZ != nullptr) { aDownZ->mPosX = 520.0f; aDownZ->mX = 520; }
	
	Zombie* aFarZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 4, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aFarZ != nullptr) { aFarZ->mPosX = 640.0f; aFarZ->mX = 640; }
		std::fprintf(stderr, "[PVZ-MOD] test threepeater setup done\n");

	}


	if (SDL_getenv("PVZ_MOD_TEST_WINTERMELON") != nullptr)
	{
		AddPlant(2, 2, SeedType::SEED_WINTERMELON);
		for (int aI = 0; aI < 3; aI++)
		{
			Zombie* aZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
			if (aZ != nullptr)
			{
				aZ->mPosX = 330.0f + aI * 55.0f;
				aZ->mX = (int)aZ->mPosX;
			}
		}
		std::fprintf(stderr, "[PVZ-MOD] test wintermelon: plant (2,2), zombies x330/385/440 row2\n");
	}

	if (SDL_getenv("PVZ_MOD_TEST_ICE") != nullptr)

	{
		ModSpawnDroppedArmor(3, 2, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
		ModSpawnDroppedArmor(5, 2, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET);
	
	Zombie* aZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ != nullptr)
	
	{
		
	aZ->mPosX = 650.0f;
		
	aZ->mX = 650;
	
	}
	
	AddPlant(7, 3, SeedType::SEED_ICESHROOM);
		std::fprintf(stderr, "[PVZ-MOD] test ice setup done\n");

	}


	// 改版调试：PVZ_MOD_TEST_SUNPLANTS=1 验证第二批植物的掉阳光路�?
	// 樱桃炸弹(6,4) 会自己爆炸；坚果�?1,4)/大嘴�?1,3)/土豆�?1,0) 各配一只僵尸去触发

	if (SDL_getenv("PVZ_MOD_TEST_SUNPLANTS") != nullptr)

	{
	
	AddPlant(6, 4, SeedType::SEED_CHERRYBOMB);
	
	AddPlant(1, 4, SeedType::SEED_WALLNUT);
	
	Zombie* aChewZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 4, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aChewZombie != nullptr)
	
	{
		
	aChewZombie->mPosX = 210.0f;
		
	aChewZombie->mX = 210;
	
	}
	
	AddPlant(1, 3, SeedType::SEED_CHOMPER);
	
	Zombie* aChompZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aChompZombie != nullptr)
	
	{
		
	aChompZombie->mPosX = 200.0f;
		
	aChompZombie->mX = 200;
	
	}
	
	AddPlant(1, 0, SeedType::SEED_POTATOMINE);
	
	Zombie* aMineZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 0, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aMineZombie != nullptr)
	
	{
		
	aMineZombie->mPosX = 130.0f;
		
	aMineZombie->mX = 130;
	
	}
		std::fprintf(stderr, "[PVZ-MOD] test sun plants setup: cherrybomb(6,4) wallnut(1,4) chomper(1,3) potatomine(1,0)\n");

	}



	memset(mRowPickingArray, 0, sizeof(mRowPickingArray));

	for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)

	{
	
	mWaveRowGotLawnMowered[aRow] = -100;
	
	mIceMinX[aRow] = BOARD_ICE_START;
	
	mIceTimer[aRow] = 0;
	
	mIceParticleID[aRow] = ParticleSystemID::PARTICLESYSTEMID_NULL;
	
	mRowPickingArray[aRow].mItem = aRow;

	}

	mNumSunsFallen = 0;

	if (!StageIsNight())

	{
	
	mSunCountDown = RandRangeInt(425, 700);

	}
	memset(mHelpDisplayed, 0, sizeof(mHelpDisplayed));

	mSeedBank->mNumPackets = GetNumSeedsInBank();

	mSeedBank->UpdateWidth();

	for (int i = 0; i < SEEDBANK_MAX; i++)

	{
	
	SeedPacket* aPacket = &mSeedBank->mSeedPackets[i];
	
	aPacket->mIndex = i;
	
	aPacket->mX = GetSeedPacketPositionX(i);
	
	aPacket->mY = 8;
	
	aPacket->mPacketType = SeedType::SEED_NONE;

	}

	if (mApp->IsSlotMachineLevel())

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 3);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_SUNFLOWER);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_PEASHOOTER);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_SNOWPEA);

	}
	else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_ICE)

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 6);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_PEASHOOTER);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_CHERRYBOMB);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_WALLNUT);
	
	mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_REPEATER);
	
	mSeedBank->mSeedPackets[4].SetPacketType(SeedType::SEED_SNOWPEA);
	
	mSeedBank->mSeedPackets[5].SetPacketType(SeedType::SEED_CHOMPER);

	}
	else if (aGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1)

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 3);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_FOOTBALL);

	}
	else if (aGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2)

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 3);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_SCREEN_DOOR);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);

	}
	else if (aGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3)

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 3);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_DIGGER);

	}
	else if (aGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4)

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 3);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_LADDER);

	}
	else if (aGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5)

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 4);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_BUNGEE);
	
	mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_BALLOON);

	}
	else if (aGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6)

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 4);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_POLEVAULTER);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
	
	mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_GARGANTUAR);

	}
	else if (aGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7)

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 4);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_NORMAL);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_POLEVAULTER);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
	
	mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_DANCER);

	}
	else if (aGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8)

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 6);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_IMP);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_TRAFFIC_CONE);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
	
	mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_BUNGEE);
	
	mSeedBank->mSeedPackets[4].SetPacketType(SeedType::SEED_ZOMBIE_DIGGER);
	
	mSeedBank->mSeedPackets[5].SetPacketType(SeedType::SEED_ZOMBIE_LADDER);

	}
	else if (aGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9)

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 8);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_IMP);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_TRAFFIC_CONE);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_POLEVAULTER);
	
	mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
	
	mSeedBank->mSeedPackets[4].SetPacketType(SeedType::SEED_ZOMBIE_BUNGEE);
	
	mSeedBank->mSeedPackets[5].SetPacketType(SeedType::SEED_ZOMBIE_DIGGER);
	
	mSeedBank->mSeedPackets[6].SetPacketType(SeedType::SEED_ZOMBIE_LADDER);
	
	mSeedBank->mSeedPackets[7].SetPacketType(SeedType::SEED_ZOMBIE_FOOTBALL);

	}
	else if (aGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 9);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIE_IMP);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIE_TRAFFIC_CONE);
	
	mSeedBank->mSeedPackets[2].SetPacketType(SeedType::SEED_ZOMBIE_POLEVAULTER);
	
	mSeedBank->mSeedPackets[3].SetPacketType(SeedType::SEED_ZOMBIE_PAIL);
	
	mSeedBank->mSeedPackets[4].SetPacketType(SeedType::SEED_ZOMBIE_BUNGEE);
	
	mSeedBank->mSeedPackets[5].SetPacketType(SeedType::SEED_ZOMBIE_DIGGER);
	
	mSeedBank->mSeedPackets[6].SetPacketType(SeedType::SEED_ZOMBIE_LADDER);
	
	mSeedBank->mSeedPackets[7].SetPacketType(SeedType::SEED_ZOMBIE_FOOTBALL);
	
	mSeedBank->mSeedPackets[8].SetPacketType(SeedType::SEED_ZOMBIE_DANCER);

	}
	else if (mApp->IsScaryPotterLevel())

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 1);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_CHERRYBOMB);

	}
	else if (mApp->IsWhackAZombieLevel())

	{
		PVZP_ASSERT(mSeedBank->mNumPackets == 3);
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_POTATOMINE);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_GRAVEBUSTER);
	
	mSeedBank->mSeedPackets[2].SetPacketType(mApp->IsAdventureMode() ? SeedType::SEED_CHERRYBOMB : SeedType::SEED_ICESHROOM);

	}
	else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM) {
	
	mSeedBank->mSeedPackets[0].SetPacketType(SeedType::SEED_ZOMBIQUARIUM_SNORKLE);
	
	mSeedBank->mSeedPackets[1].SetPacketType(SeedType::SEED_ZOMBIQUARIUM_TROPHY);

	}
	else if (!ChooseSeedsOnCurrentLevel() && !HasConveyorBeltSeedBank())

	{
	
	mSeedBank->mNumPackets = GetNumSeedsInBank();
	
	// fill the seed bank with all seed types in order
	
	for (int i = 0; i < mSeedBank->mNumPackets; i++)
	
	{
		
	mSeedBank->mSeedPackets[i].SetPacketType((SeedType)i);
	
	}

	}
	MarkAllDirty();


	mPaused = false;

	mOutOfMoneyCounter = 0;

	if (StageHasFog())

	{
	
	mFogBlownCountDown = 200;
	
	mFogOffset = 1065 - LeftFogColumn() * 80;

	}

	mChallenge->InitLevel();

	RunModTestHooks();
}

Reanimation* Board::CreateRakeReanim(float theRakeX, float theRakeY, int theRenderOrder)
{
	Reanimation* aReanim = mApp->AddReanimation(theRakeX + 20, theRakeY, theRenderOrder, REANIM_RAKE);

	aReanim->mAnimRate = 0;

	aReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;

	aReanim->mIsAttachment = true;

	return aReanim;
}

void Board::PlaceRake()
{

	if (!mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_RAKE])
	
	return;


	int aGridX = 7;

	if (mApp->IsScaryPotterLevel())

	{
	
	for (GridItem* aGridItem : mGridItems)
	
	{
		
	if (aGridItem->mDead)
				continue;
		
	if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT && aGridItem->mGridX <= aGridX && aGridItem->mGridX > 0)
		
	{
			
	aGridX = aGridItem->mGridX - 1;
		
	}
	
	}

	}
	else

	{
	
	if (!StageHasZombieWalkInFromRight() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED ||
		
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
		
	return;

	}


	int aPickCount = 0;
	PvzpWeightedArray aPickArray[MAX_GRID_SIZE_Y];

	for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)

	{
	
	if (aRow != 5 && mPlantRow[aRow] == PlantRowType::PLANTROW_NORMAL)
	
	{
		
	aPickArray[aPickCount].mWeight = 1;
		
	aPickArray[aPickCount].mItem = aRow;
		
	aPickCount++;
	
	}

	}

	if (aPickCount == 0)
	
	return;


	int aGridY = PvzpPickFromWeightedArray(aPickArray, aPickCount);

	mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_RAKE]--;
	GridItem* aRake = mGridItems.DataArrayAlloc();

	aRake->mGridItemType = GridItemType::GRIDITEM_RAKE;

	aRake->mGridX = aGridX;

	aRake->mGridY = aGridY;

	aRake->mPosX = GridToPixelX(aGridX, aGridY);

	aRake->mPosY = GridToPixelY(aGridX, aGridY);

	aRake->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, aGridY, 9);

	aRake->mGridItemReanimID = mApp->ReanimationGetID(CreateRakeReanim(aRake->mPosX, aRake->mPosY, 0)); // Lmao gotta pass in the right coords

	aRake->mGridItemState = GridItemState::GRIDITEM_STATE_RAKE_ATTRACTING;
}

void Board::InitLawnMowers()
{
	GameMode aGameMode = mApp->mGameMode;

	// levels that never have lawn mowers

	if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
	
	aGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || aGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
	
	aGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND || aGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM ||
	
	mApp->IsSquirrelLevel() || mApp->IsIZombieLevel() || (StageHasRoof() && !mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_ROOF_CLEANER]))
	
	return;


	for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)

	{
	
	if ((aGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED && aRow <= 4) ||
			(mApp->IsAdventureMode() && mLevel == 35) ||   // no row check here, so adventure 4-5 gets mowers on all 6 rows
			(!mApp->IsScaryPotterLevel() && mPlantRow[aRow] != PlantRowType::PLANTROW_DIRT))  // Scary Potter levels only have dirt rows, so they get no mowers
	
	{
			LawnMower* aLawnMower = mLawnMowers.DataArrayAlloc();
		
	aLawnMower->LawnMowerInitialize(aRow);
		
	aLawnMower->mVisible = false;
	
	}

	}
}

bool Board::ChooseSeedsOnCurrentLevel()
{

	if (mApp->IsChallengeWithoutSeedBank() || HasConveyorBeltSeedBank())
	
	return false;


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	
	return false;


	if (mApp->IsIZombieLevel() || mApp->IsSlotMachineLevel())
	
	return false;


	return (!mApp->IsFirstTimeAdventureMode() || mLevel > 7);
}

void Board::StartLevel()
{

	mCoinBankFadeCount = 0;

	mApp->mLastLevelStats->Reset();

	mChallenge->StartLevel();


	// the unsigned underflow below is intentional
	unsigned int aSurvivalStage = mApp->mGameMode - GAMEMODE_SURVIVAL_ENDLESS_STAGE_1;

	if (aSurvivalStage <= 4) {
	
	if (GetSurvivalFlagsCompleted() >= 20) {
			ReportAchievement::GiveAchievement(mApp, Immortal, true);
	
	}

	}


	if (mApp->IsSurvivalMode() && mChallenge->mSurvivalStage > 0)

	{
		FreezeEffectsForCutscene(false);
	
	mApp->mSoundSystem->GamePause(false);

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
	
	mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
	
	mApp->mGameMode == GameMode::GAMEMODE_UPSELL ||
	
	mApp->mGameMode == GameMode::GAMEMODE_INTRO ||
	
	mApp->IsFinalBossLevel())
	
	return;


	mApp->mMusic->StartGameMusic();
}

LawnMower* Board::GetBottomLawnMower()
{
	LawnMower* aBottomMower = nullptr;

	for (LawnMower* aLawnMower : mLawnMowers)

	{
	
	if (aLawnMower->mDead)
			continue;
	
	if (aLawnMower->mMowerState == LawnMowerState::MOWER_TRIGGERED || aLawnMower->mMowerState == LawnMowerState::MOWER_SQUISHED)
			continue;

	
	if (aBottomMower == nullptr || aBottomMower->mRow < aLawnMower->mRow)
	
	{
		
	aBottomMower = aLawnMower;
	
	}

	}

	return aBottomMower;
}

void Board::UpdateLevelEndSequence()
{

	if (mNextSurvivalStageCounter > 0)

	{
	
	if (!IsScaryPotterDaveTalking())
	
	{
		
	mNextSurvivalStageCounter--;
		
	if (mApp->IsAdventureMode() && mApp->IsScaryPotterLevel() && mNextSurvivalStageCounter == 300)
		
	{
			
	mApp->CrazyDaveEnter();
			
	mApp->CrazyDaveTalkIndex(mChallenge->mSurvivalStage == 0 ? 2700 : 2800);
			
	mChallenge->PuzzleNextStageClear();
			
	mNextSurvivalStageCounter = 100;
		
	}
	
	}

	
	if (mNextSurvivalStageCounter == 1 && mApp->IsSurvivalMode())
	
	{
			TryToSaveGame();
	
	}

	
	if (!mNextSurvivalStageCounter)
	
	{
		
	if (mApp->IsScaryPotterLevel())
		
	{
			
	if (mApp->IsAdventureMode())
				
	return;

			
	if (!IsFinalScaryPotterStage())
			
	{
				
	mChallenge->PuzzleNextStageClear();
				
	mChallenge->ScaryPotterPopulate();
			
	}
		
	}
			else if (LawnApp::IsEndlessIZombie(mApp->mGameMode))
		
	{
			
	mChallenge->PuzzleNextStageClear();
			
	mChallenge->IZombieInitLevel();
		
	}
			else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
		
	{
				ClearAdvice(AdviceType::ADVICE_NONE);
		
	}
			else
		
	{
			
	mLevelComplete = true;
				RemoveZombiesForRepick();
		
	}
		
	return;
	
	}

	}


	if (mBoardFadeOutCounter < 0)
	
	return;


	mBoardFadeOutCounter--;

	if (mBoardFadeOutCounter == 0)

	{
	
	mLevelComplete = true;
	
	return;

	}

	if (mBoardFadeOutCounter == 300)

	{
	
	if (!IsSurvivalStageWithRepick() && !(mLevel == 9 || mLevel == 19 || mLevel == 29 || mLevel == 39 || mLevel == 49))
	
	{
		
	mApp->PlaySample(Sexy::SOUND_LIGHTFILL);
	
	}

	}


	if (mScoreNextMowerCounter > 0)

	{
	
	mScoreNextMowerCounter--;
	
	if (mScoreNextMowerCounter)
	
	{
		
	return;
	
	}

	}


	if (CanDropLoot() && !IsSurvivalStageWithRepick())

	{
	
	mScoreNextMowerCounter = 40;
		LawnMower* aLawnMower = GetBottomLawnMower();
	
	if (aLawnMower)
	
	{
		
	AddCoin(aLawnMower->mPosX + 40, aLawnMower->mPosY + 40, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_LAWNMOWER_COIN);
			SoundInstance* aSoundInstance = mApp->mSoundManager->GetSoundInstance(Sexy::SOUND_POINTS);
		
	if (aSoundInstance)
		
	{
			
	aSoundInstance->Play(false, true);
			
	float aPitch = std::clamp(6 - CountUntriggerLawnMowers(), 0, 6);
			
	aSoundInstance->AdjustPitch(aPitch);
		
	}
		
	aLawnMower->Die();
	
	}

	}
}

void Board::CompleteEndLevelSequenceForSaving()
{

	if (CanDropLoot())

	{
	
	for (LawnMower* aLawnMower : mLawnMowers)
	
	{
		
	if (aLawnMower->mDead)
				continue;
		
	if (aLawnMower->mMowerState != LawnMowerState::MOWER_TRIGGERED && aLawnMower->mMowerState != LawnMowerState::MOWER_SQUISHED)
		
	{
			
	int aCoinValue = Coin::GetCoinValue(CoinType::COIN_GOLD);
			
	mApp->mPlayerInfo->AddCoins(aCoinValue);
			
	mCoinsCollected += aCoinValue;
		
	}
	
	}

	}


	for (Coin* aCoin : mCoins)

	{
	
	if (aCoin->mDead)
			continue;
	
	if (aCoin->mIsBeingCollected)
	
	{
		
	aCoin->ScoreCoin();
	
	}
		else
	
	{
		
	aCoin->Die();
	
	}

	}


	mApp->UpdatePlayerProfileForFinishingLevel();
}

void Board::FadeOutLevel()
{

	if (mApp->mGameScene != GameScenes::SCENE_PLAYING)

	{
		RefreshSeedPacketFromCursor();
	
	mApp->mLastLevelStats->Reset();
	
	mLevelComplete = true;

	}


	bool aNeedSoundEffect = true;

	if (mApp->IsScaryPotterLevel() && !IsFinalScaryPotterStage())

	{
	
	aNeedSoundEffect = false;

	}
	else if (IsSurvivalStageWithRepick() || IsLastStandStageWithRepick() || mApp->IsEndlessIZombie(mApp->mGameMode))

	{
	
	aNeedSoundEffect = false;

	}

	if (aNeedSoundEffect)

	{
	
	mApp->mMusic->StopAllMusic();
	
	if (mApp->IsAdventureMode() && mLevel == 60)
	
	{
		
	mApp->PlayFoley(FoleyType::FOLEY_FINAL_FANFARE);
	
	}
		else if (mApp->TrophiesNeedForGoldSunflower() == 1)
	
	{
		
	mApp->PlayFoley(FoleyType::FOLEY_FINAL_FANFARE);
	
	}
		else
	
	{
		
	mApp->PlayFoley(FoleyType::FOLEY_WINMUSIC);
	
	}

	}


	if (mApp->IsScaryPotterLevel() && !IsFinalScaryPotterStage())

	{
	
	mNextSurvivalStageCounter = 500;
	
	if (mApp->IsAdventureMode())
	
	{
			ClearAdvice(AdviceType::ADVICE_NONE);
	
	}
		else
	
	{
		
	mLevelAwardSpawned = true;
			std::string aStreakStr = mApp->IsEndlessScaryPotter(mApp->mGameMode) ? "[ADVICE_MORE_SCARY_POTS]" : "[ADVICE_3_IN_A_ROW]";
			std::string aMessage = PvzpReplaceNumberString(aStreakStr, "{STREAK}", mChallenge->mSurvivalStage + 1);
			PuzzleSaveStreak();
			ClearAdvice(AdviceType::ADVICE_NONE);
			DisplayAdvice(aMessage, MessageStyle::MESSAGE_STYLE_BIG_MIDDLE, AdviceType::ADVICE_NONE);
	
	}
	
	return;

	}


	if (mApp->IsEndlessIZombie(mApp->mGameMode))

	{
	
	mNextSurvivalStageCounter = 500;
		std::string aMessage = PvzpReplaceNumberString("[ADVICE_MORE_IZOMBIE]", "{STREAK}", mChallenge->mSurvivalStage + 1);
		PuzzleSaveStreak();
		ClearAdvice(AdviceType::ADVICE_NONE);
		DisplayAdvice(aMessage, MessageStyle::MESSAGE_STYLE_BIG_MIDDLE, AdviceType::ADVICE_NONE);
	
	return;

	}


	if (IsLastStandStageWithRepick())

	{
	
	mNextSurvivalStageCounter = 500;
	
	mChallenge->LastStandCompletedStage();
	
	return;

	}


	if (!IsSurvivalStageWithRepick())

	{
		RefreshSeedPacketFromCursor();
	
	mApp->mLastLevelStats->mUnusedLawnMowers = CountUntriggerLawnMowers();

	
	mBoardFadeOutCounter = 600;
	
	if (mLevel == 9 || mLevel == 19 || mLevel == 29 || mLevel == 39 || mLevel == 49)
	
	{
		
	mBoardFadeOutCounter = 500;
	
	}

	
	if (CanDropLoot())
	
	{
		
	mScoreNextMowerCounter = 200;
	
	}

	
	for (Coin* aCoin : mCoins)
	
	{
		
	if (aCoin->mDead)
				continue;
		
	aCoin->TryAutoCollectAfterLevelAward();
	
	}

	}
	else

	{
		PVZP_ASSERT(mApp->IsSurvivalMode());
	
	mNextSurvivalStageCounter = 500;
		DisplayAdvice("[ADVICE_MORE_ZOMBIES]", MessageStyle::MESSAGE_STYLE_BIG_MIDDLE, AdviceType::ADVICE_NONE);
	
	mApp->mMusic->FadeOut(500);
	
	mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
	
	for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)
	
	{
		
	mIceTimer[aRow] = mNextSurvivalStageCounter;
	
	}

	}


	mApp->SetCursor(CURSOR_POINTER);
}

void Board::DisplayAdvice(std::string_view theAdvice, MessageStyle theMessageStyle, AdviceType theHelpIndex)
{

	if (theHelpIndex != AdviceType::ADVICE_NONE)

	{
	
	if (mHelpDisplayed[theHelpIndex])
		
	return;

	
	mHelpDisplayed[theHelpIndex] = true;

	}


	mAdvice->SetLabel(theAdvice, theMessageStyle);

	mHelpIndex = theHelpIndex;
}

void Board::DisplayAdviceAgain(std::string_view theAdvice, MessageStyle theMessageStyle, AdviceType theHelpIndex)
{

	if (theHelpIndex != AdviceType::ADVICE_NONE)

	{
	
	mHelpDisplayed[theHelpIndex] = false;

	}
	DisplayAdvice(theAdvice, theMessageStyle, theHelpIndex);
}

void Board::ClearAdviceImmediately()
{
	ClearAdvice(AdviceType::ADVICE_NONE);

	mAdvice->mDuration = 0;
}

void Board::ClearAdvice(AdviceType theHelpIndex)
{

	if (theHelpIndex == AdviceType::ADVICE_NONE || theHelpIndex == mHelpIndex)

	{
	
	mAdvice->ClearLabel();
	
	mHelpIndex = AdviceType::ADVICE_NONE;

	}
}

Coin* Board::AddCoin(int theX, int theY, CoinType theCoinType, CoinMotion theCoinMotion)
{
	Coin* aCoin = mCoins.DataArrayAlloc();

	aCoin->CoinInitialize(theX, theY, theCoinType, theCoinMotion);

	if (mApp->IsFirstTimeAdventureMode() && mLevel == 1)

	{
		DisplayAdvice("[ADVICE_CLICK_ON_SUN]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_CLICK_ON_SUN);

	}

	return aCoin;
}

bool Board::IsPlantInCursor()
{

	return
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK ||
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN ||
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE ||
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_DUPLICATOR ||
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW;
}

SeedType Board::GetSeedTypeInCursor()
{

	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEEELBARROW)

	{
		PottedPlant* aPottedPlant = mApp->mZenGarden->GetPottedPlantInWheelbarrow();
	
	if (aPottedPlant)
	
	{
		
	return aPottedPlant->mSeedType;
	
	}

	}


	if (!IsPlantInCursor())

	{
	
	return SeedType::SEED_NONE;

	}

	return mCursorObject->mType == SeedType::SEED_IMITATER ? mCursorObject->mImitaterType : mCursorObject->mType;
}

void Board::RefreshSeedPacketFromCursor()
{

	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN)

	{
	
	mCoins.DataArrayTryToGet(mCursorObject->mCoinID)->DroppedUsableSeed();

	}
	else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK)

	{
		PVZP_ASSERT(mCursorObject->mSeedBankIndex >= 0 && mCursorObject->mSeedBankIndex < mSeedBank->mNumPackets);
	
	mSeedBank->mSeedPackets[mCursorObject->mSeedBankIndex].Activate();

	}
	ClearCursor();
}

bool Board::IsPoolSquare(int theGridX, int theGridY)
{

	if (theGridX >= 0 && theGridY >= 0)

	{
		PVZP_ASSERT(theGridX < MAX_GRID_SIZE_X && theGridY < MAX_GRID_SIZE_Y);
	
	return mGridSquareType[theGridX][theGridY] == GridSquareType::GRIDSQUARE_POOL;

	}

	return false;
}

Plant* Board::NewPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType)
{

	Plant* aPlant = mPlants.DataArrayAlloc();

	aPlant->mIsOnBoard = true;

	aPlant->PlantInitialize(theGridX, theGridY, theSeedType, theImitaterType);

	return aPlant;
}

void Board::DoPlantingEffects(int theGridX, int theGridY, Plant* thePlant)
{

	int aXPos = GridToPixelX(theGridX, theGridY) + 41;

	int aYPos = GridToPixelY(theGridX, theGridY) + 74;

	if (thePlant)

	{
	
	if (thePlant->mSeedType == SeedType::SEED_LILYPAD)
	
	{
		
	aYPos += 15;
	
	}
		else if (thePlant->mSeedType == SeedType::SEED_FLOWERPOT)
	
	{
		
	aYPos += 30;
	
	}

	}


	if (mBackground == BackgroundType::BACKGROUND_GREENHOUSE)

	{
	
	mApp->PlayFoley(FoleyType::FOLEY_CERAMIC);
	
	return;

	}

	if (mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)

	{
	
	mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);
	
	return;

	}

	if (Plant::IsFlying(thePlant->mSeedType))

	{
	
	mApp->PlayFoley(FoleyType::FOLEY_PLANT);
	
	return;

	}


	if (IsPoolSquare(theGridX, theGridY))

	{
	
	mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);
	
	mApp->AddPvzpParticle(aXPos, aYPos, RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_PLANTING_POOL);

	}
	else

	{
	
	mApp->PlayFoley(FoleyType::FOLEY_PLANT);
	
	mApp->AddPvzpParticle(aXPos, aYPos, RenderLayer::RENDER_LAYER_TOP, ParticleEffect::PARTICLE_PLANTING);

	}
}

// [PVZ-MOD] 卷心菜投手：右键花阳光投一颗大卷心菜（投完植物立刻死亡�?
// [PVZ-MOD] 缠绕水草：判断僵尸前方是否有正在缠绕的水上防具（有则挡住僵尸�?
bool Board::ModTangleArmorBlocks(int theRow, float theX)
{

	for (GridItem* aItem : mGridItems)

	{
	
	if (aItem == nullptr || aItem->mModTangleCounter <= 0)
			continue;
	
	if (aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_CONE &&
		
	aItem->mGridItemType != GridItemType::GRIDITEM_DROPPED_BUCKET)
			continue;
	
	if (aItem->mGridY != theRow || !IsPoolSquare(aItem->mGridX, aItem->mGridY))
			continue;
	
	// [PVZ-MOD] 僵尸从右向左走：身体前沿接近防具时就要停下。
	// 允许中心已经略微越过防具（-10px），避免慢速/被减速时单帧跨过判定。
	float aDeltaX = theX - aItem->mPosX;
	if (aDeltaX > -10.0f && aDeltaX < 60.0f)
		
	return true;

	}

	return false;
}


// [PVZ-MOD] 金盏花：每隔一段时间产出一张特殊卡�?
// 1 = 支援卡（玉米加农炮定位贴图）�? = 玉米炮弹卡，3 = 灰烬卡牌组合包（产出后金盏花消失�?
void Board::ModMarigoldProduceCard(Plant* thePlant)
{

	if (thePlant == nullptr)

	{
	
	return;

	}


	int aRoll = Sexy::Rand(100);

	int aKind = 0;

	if (aRoll < ModConfig::MARIGOLD_CARD_SUPPORT_CHANCE)

	{
	
	aKind = 1;

	}
	else if (aRoll < ModConfig::MARIGOLD_CARD_SUPPORT_CHANCE + ModConfig::MARIGOLD_CARD_COB_CHANCE)

	{
	
	aKind = 2;

	}
	else

	{
	
	aKind = 3;

	}

	Coin* aCard = AddCoin(thePlant->mX, thePlant->mY, CoinType::COIN_USABLE_SEED_PACKET, CoinMotion::COIN_MOTION_FROM_PLANT);

	if (aCard == nullptr)

	{
	
	return;

	}


	aCard->mModCardKind = aKind;

	if (aKind == 1 || aKind == 2)

	{
	
	// 支援�?/ 炮弹卡都用卷心菜投手�?占位种子"，真正的效果�?MouseDownWithPlant 拦下来做
	
	aCard->mUsableSeedType = SeedType::SEED_CABBAGEPULT;

	}
	else

	{
	
	aCard->mUsableSeedType = SeedType::SEED_CHERRYBOMB;

	}

	std::fprintf(stderr, "[PVZ-MOD] marigold produced %s card at (%d, %d)\n",
	
	aKind == 1 ? "support" : (aKind == 2 ? "corn cob" : "ash bundle"),
		thePlant->mPlantCol, thePlant->mRow);


	if (aKind == 3)

	{
		std::fprintf(stderr, "[PVZ-MOD] marigold disappears after dropping the ash bundle\n");
		thePlant->Die();

	}
}

// [PVZ-MOD] 支援卡：种植格所在行，从最左侧抛出一波随机投掷物（卷心菜 / 西瓜 / 玉米�?
void Board::ModSupportVolley(int theRow)
{

	const ProjectileType aTypes[3] =

	{
		ProjectileType::PROJECTILE_CABBAGE,
		ProjectileType::PROJECTILE_MELON,
		ProjectileType::PROJECTILE_KERNEL

	};


	int aCount = ModConfig::SUPPORT_CARD_VOLLEY_COUNT;

	int aBaseY = GridToPixelY(0, theRow);

	for (int i = 0; i < aCount; i++)

	{
		ProjectileType aType = aTypes[Sexy::Rand(3)];
	
	int aStartX = -60 - (i % 5) * 14;
		Projectile* aProjectile = AddProjectile(
		
	aStartX, aBaseY + 20, MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, theRow, 0), theRow, aType);
	
	if (aProjectile == nullptr)
	
	{
			continue;
	
	}

	
	int aTargetCol = Sexy::Rand(MAX_GRID_SIZE_X);
	
	float aRangeX = static_cast<float>(GridToPixelX(aTargetCol, theRow) + 40 - aStartX);
	
	if (aRangeX < 60.0f)
	
	{
		
	aRangeX = 60.0f;
	
	}

	
	aProjectile->mMotionType = ProjectileMotion::MOTION_LOBBED;
	
	aProjectile->mDamageRangeFlags = 13;
	
	aProjectile->mVelX = aRangeX / 120.0f;
	
	aProjectile->mVelY = 0.0f;
	
	aProjectile->mVelZ = -7.0f + static_cast<float>(i % 3) * 0.6f;
	
	aProjectile->mAccZ = 0.115f;

	}

	std::fprintf(stderr, "[PVZ-MOD] support card: %d lobs fired from the left into row %d\n", aCount, theRow);
}

// [PVZ-MOD] 玉米炮弹卡：目标格子上空落下一发玉米加农炮炮弹
void Board::ModCobStrike(int theGridX, int theGridY)
{

	int aTargetX = GridToPixelX(theGridX, theGridY) + 40;

	int aTargetY = GridToPixelY(theGridX, theGridY);

	Projectile* aProjectile = AddProjectile(
	
	aTargetX, aTargetY, MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, theGridY, 0), theGridY,
		ProjectileType::PROJECTILE_COBBIG);

	if (aProjectile == nullptr)

	{
	
	return;

	}


	aProjectile->mMotionType = ProjectileMotion::MOTION_LOBBED;

	aProjectile->mDamageRangeFlags = 127;

	aProjectile->mVelX = 0.001f;

	aProjectile->mVelY = 0.0f;

	aProjectile->mVelZ = -8.0f;

	aProjectile->mAccZ = 0.0f;

	aProjectile->mCobTargetX = aTargetX - 40;

	aProjectile->mCobTargetRow = theGridY;

	std::fprintf(stderr, "[PVZ-MOD] corn cob card: cob falling onto (%d, %d)\n", theGridX, theGridY);
}

// [PVZ-MOD] 灰烬卡牌组合包：一次性开�?3 张随机灰烬植物卡（含咖啡豆，同种最�?2 张）
void Board::ModSpawnAshBundle(int theGridX, int theGridY)
{

	const SeedType aAshSeeds[5] =

	{
		SeedType::SEED_CHERRYBOMB,
		SeedType::SEED_JALAPENO,
		SeedType::SEED_DOOMSHROOM,
		SeedType::SEED_ICESHROOM,
		SeedType::SEED_INSTANT_COFFEE

	};

	const int aAshCount = 5;

	int aPicked[aAshCount] = { 0, 0, 0, 0, 0 };


	int aBaseX = GridToPixelX(theGridX, theGridY) + 40;

	int aBaseY = GridToPixelY(theGridX, theGridY) - 80;

	int aSpawned = 0;

	for (int i = 0; i < ModConfig::ASH_BUNDLE_CARD_COUNT; i++)

	{
	
	int aIdx = 0;
	
	for (int aTry = 0; aTry < 60; aTry++)
	
	{
		
	aIdx = Sexy::Rand(aAshCount);
		
	if (aPicked[aIdx] < ModConfig::ASH_BUNDLE_MAX_SAME)
		
	{
				break;
		
	}
	
	}
	
	if (aPicked[aIdx] >= ModConfig::ASH_BUNDLE_MAX_SAME)
	
	{
			continue;
	
	}
		++aPicked[aIdx];

		Coin* aCard = AddCoin(aBaseX + (i - 1) * 46, aBaseY, CoinType::COIN_USABLE_SEED_PACKET, CoinMotion::COIN_MOTION_FROM_PLANT);
	
	if (aCard != nullptr)
	
	{
		
	aCard->mModCardKind = 0;
		
	aCard->mUsableSeedType = aAshSeeds[aIdx];
		
	aCard->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 3);
			++aSpawned;
			std::fprintf(stderr, "[PVZ-MOD] ash bundle gave seed type %d\n", static_cast<int>(aAshSeeds[aIdx]));
	
	}

	}

	std::fprintf(stderr, "[PVZ-MOD] ash bundle opened at (%d, %d): %d card(s)\n", theGridX, theGridY, aSpawned);
}

void Board::ModSetupHiddenAmbush()
{

	mModAmbushCount = 0;

	mModAmbushReady = false;

	// [PVZ-MOD] 1-1 ~ 1-4 清空埋伏池
	if (mApp->IsAdventureMode() && mLevel >= 1 && mLevel <= 4)
		return;

	// [PVZ-MOD] 6-5 不使用埋伏机制
	if (mLevel == 55)
		return;

	if (ModConfig::HIDDEN_AMBUSH <= 0)
	
	return;


	int aCount = ModConfig::AMBUSH_MIN_COUNT +
		Sexy::Rand(ModConfig::AMBUSH_MAX_COUNT - ModConfig::AMBUSH_MIN_COUNT + 1);

	int aFirstCol = MAX_GRID_SIZE_X - ModConfig::AMBUSH_COLUMNS;

	for (int aTry = 0; aTry < 200 && mModAmbushCount < aCount && mModAmbushCount < 8; ++aTry)

	{
	
	int aCol = aFirstCol + Sexy::Rand(ModConfig::AMBUSH_COLUMNS);
	
	int aRow = Sexy::Rand(MAX_GRID_SIZE_Y);
	
	if (!RowCanHaveZombieType(aRow, ZombieType::ZOMBIE_NORMAL))
			continue;

	
	bool aTaken = false;
	
	for (int i = 0; i < mModAmbushCount; ++i)
	
	{
		
	if (mModAmbushSpots[i].mRow == aRow && mModAmbushSpots[i].mCol == aCol)
		
	{
			
	aTaken = true;
				break;
		
	}
	
	}
	
	if (aTaken)
			continue;

	
	mModAmbushSpots[mModAmbushCount].mRow = aRow;
	
	mModAmbushSpots[mModAmbushCount].mCol = aCol;
	
	mModAmbushSpots[mModAmbushCount].mTimer = ModConfig::AMBUSH_DELAY_MIN_FRAMES +
			Sexy::Rand(ModConfig::AMBUSH_DELAY_MAX_FRAMES - ModConfig::AMBUSH_DELAY_MIN_FRAMES + 1);
		++mModAmbushCount;

	}


	// 测试钩子：固定两个格子（其中一个先放一株向日葵，用来验�?植物被啃�?�?
	// [PVZ-MOD] 测试钩子：大嘴花防具机制（PVZ_MOD_TEST_CHOMPER=1�?
	// [PVZ-MOD] 测试钩子：防具堆本身（被僵尸�?/ 被铲掉）PVZ_MOD_TEST_CHOMPERPILE=1

	// [PVZ-MOD] purple card merge test: peashooter base + gatling pea on top, cabbagepult base + gatling pea

	// [PVZ-MOD] spikerock metal drain test: damaged spikerock + armored zombies

	if (SDL_getenv("PVZ_MOD_TEST_ZAMBONI") != nullptr)
	{
		Plant* aSpike = AddPlant(4, 2, SeedType::SEED_SPIKEWEED);
		Zombie* aZamboni = AddZombieInRow(ZombieType::ZOMBIE_ZAMBONI, 2, Zombie::ZOMBIE_WAVE_DEBUG);
		if (aZamboni != nullptr)
		{
			aZamboni->mPosX = 650.0f;
			aZamboni->mX = 650;
		}
		std::fprintf(stderr, "[PVZ-MOD] test zamboni: spikeweed (4,2), zamboni row2 x650\n");
	}

	if (SDL_getenv("PVZ_MOD_TEST_CATTAIL") != nullptr)
	{
		fprintf(stderr, "[PVZ-MOD] test cattail cooldowns: pea=%d sunflower=%d wallnut=%d cherry=%d\n",
			gPlantDefs[SeedType::SEED_PEASHOOTER].mRefreshTime,
			gPlantDefs[SeedType::SEED_SUNFLOWER].mRefreshTime,
			gPlantDefs[SeedType::SEED_WALLNUT].mRefreshTime,
			gPlantDefs[SeedType::SEED_CHERRYBOMB].mRefreshTime);
		AddPlant(5, 3, SeedType::SEED_FLOWERPOT);
		int aLawnReason = (int)CanPlantAt(4, 3, SeedType::SEED_CATTAIL);
		int aPotReason = (int)CanPlantAt(5, 3, SeedType::SEED_CATTAIL);
		Plant* aLawnCattail = AddPlant(4, 3, SeedType::SEED_CATTAIL);
		Plant* aPotCattail = AddPlant(5, 3, SeedType::SEED_CATTAIL);
		fprintf(stderr, "[PVZ-MOD] test cattail: lawn reason=%d planted=%d, pot reason=%d planted=%d\n",
			aLawnReason, aLawnCattail != nullptr, aPotReason, aPotCattail != nullptr);
	}

	if (SDL_getenv("PVZ_MOD_TEST_SPIKEROCK") != nullptr)

	{
	
	Plant* aSpike = AddPlant(2, 1, SeedType::SEED_SPIKEROCK);
	
	if (aSpike != nullptr)
	
	{
		
	aSpike->mPlantHealth = 100;
			std::fprintf(stderr, "[PVZ-MOD] test spikerock: spikerock (2,1) hp %d / %d\n",
			
	aSpike->mPlantHealth, aSpike->mPlantMaxHealth);
	
	}
	
	Zombie* aPail = AddZombieInRow(ZombieType::ZOMBIE_PAIL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aPail != nullptr)
		
	aPail->mPosX = 215.0f;
	
	Zombie* aFoot = AddZombieInRow(ZombieType::ZOMBIE_FOOTBALL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aFoot != nullptr)
		
	aFoot->mPosX = 245.0f;

	}


	if (SDL_getenv("PVZ_MOD_TEST_PURPLE") != nullptr)

	{
	
	Plant* aBase = AddPlant(1, 1, SeedType::SEED_PEASHOOTER);
	
	if (aBase != nullptr)
	
	{
		
	mModPendingMergeBase = SeedType::SEED_PEASHOOTER;
		
	aBase->Die();
		
	AddPlant(1, 1, SeedType::SEED_GATLINGPEA);
	
	}
	
	Plant* aPult = AddPlant(1, 2, SeedType::SEED_CABBAGEPULT);
	
	if (aPult != nullptr)
	
	{
		
	mModPendingMergeBase = SeedType::SEED_CABBAGEPULT;
		
	aPult->Die();
		
	AddPlant(1, 2, SeedType::SEED_GATLINGPEA);
	
	}
	
	// 单独的紫卡（没有基底�?	
	AddPlant(1, 3, SeedType::SEED_GATLINGPEA);
	
	// 香蒲合并（种在豌豆射手上，应继承豌豆�?+ 追踪�?	
	Plant* aCatBase = AddPlant(2, 1, SeedType::SEED_PEASHOOTER);
	
	if (aCatBase != nullptr)
	
	{
		
	mModPendingMergeBase = SeedType::SEED_PEASHOOTER;
		
	aCatBase->Die();
		
	AddPlant(2, 1, SeedType::SEED_CATTAIL);
	
	}

	
	// 忧郁菇合并：豌豆基底 -> 4 发豌豆；卷心菜基�?-> 4 发抛物线卷心�?	
	Plant* aGloomPea = AddPlant(3, 2, SeedType::SEED_PEASHOOTER);
	
	if (aGloomPea != nullptr)
	
	{
		
	mModPendingMergeBase = SeedType::SEED_PEASHOOTER;
		
	aGloomPea->Die();
		
	Plant* aMerged = AddPlant(3, 2, SeedType::SEED_GLOOMSHROOM);
		
	if (aMerged != nullptr)
		
	{
			
	aMerged->SetSleeping(false);  // 白天关测试：叫醒忧郁�?		
	}
	
	}
	
	Plant* aGloomPult = AddPlant(3, 3, SeedType::SEED_CABBAGEPULT);
	
	if (aGloomPult != nullptr)
	
	{
		
	mModPendingMergeBase = SeedType::SEED_CABBAGEPULT;
		
	aGloomPult->Die();
		
	Plant* aMerged = AddPlant(3, 3, SeedType::SEED_GLOOMSHROOM);
		
	if (aMerged != nullptr)
			
	aMerged->SetSleeping(false);
	
	}

	
	// 目标僵尸：放在忧郁菇 3x3 范围内，便于观察 4 发继承弹
	
	Zombie* aZ1 = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	Zombie* aZ2 = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	Zombie* aZ3 = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ2 != nullptr) aZ2->mPosX = 430.0f;
	
	if (aZ3 != nullptr) aZ3->mPosX = 455.0f;
		std::fprintf(stderr, "[PVZ-MOD] test purple: peashooter+gatling (1,1), cabbagepult+gatling (1,2), solo gatling (1,3), gloom+pea (3,2), gloom+cabbage (3,3)\n");

	}


}

void Board::RunModTestHooks()
{
	if (SDL_getenv("PVZ_MOD_TEST_ARMOR_REPLACE") != nullptr)
	{
		const char* aMode = SDL_getenv("PVZ_MOD_TEST_ARMOR_REPLACE");
		Zombie* aFootball = AddZombieInRow(ZombieType::ZOMBIE_FOOTBALL, 2, 0);
		if (aFootball) { aFootball->mPosX = 600.0f; aFootball->mX = 600; }
		if (strcmp(aMode, "football_broken") == 0)
		{
			if (aFootball)
			{
				aFootball->mHelmType = HelmType::HELMTYPE_NONE;
				aFootball->mHelmHealth = 0;
				aFootball->mHelmMaxHealth = 0;
			}
			ModSpawnDroppedArmor(6, 2, 560, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
			fprintf(stderr, "[PVZ-MOD] test armor replace/push setup (football broken, cone at 560)\n");
			return;
		}
		ModSpawnDroppedArmor(6, 2, 200, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
		if (strcmp(aMode, "football") == 0)
		{
			fprintf(stderr, "[PVZ-MOD] test armor replace/push setup (football with helmet, cone at 200)\n");
			return;
		}
		Zombie* aZamboni = AddZombieInRow(ZombieType::ZOMBIE_ZAMBONI, 3, 0);
		if (aZamboni) aZamboni->mPosX = 650.0f;
		ModSpawnDroppedArmor(6, 3, 200, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET);
		Zombie* aGarg = AddZombieInRow(ZombieType::ZOMBIE_GARGANTUAR, 4, 0);
		if (aGarg) aGarg->mPosX = 650.0f;
		ModSpawnDroppedArmor(6, 4, 200, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
		fprintf(stderr, "[PVZ-MOD] test armor replace/push setup\n");
	}

	if (SDL_getenv("PVZ_MOD_TEST_CATTAIL") != nullptr)
	{
		fprintf(stderr, "[PVZ-MOD] test cattail cooldowns: pea=%d sunflower=%d wallnut=%d cherry=%d\n",
			gPlantDefs[SeedType::SEED_PEASHOOTER].mRefreshTime,
			gPlantDefs[SeedType::SEED_SUNFLOWER].mRefreshTime,
			gPlantDefs[SeedType::SEED_WALLNUT].mRefreshTime,
			gPlantDefs[SeedType::SEED_CHERRYBOMB].mRefreshTime);
		AddPlant(5, 3, SeedType::SEED_FLOWERPOT);
		Plant* aLawnCattail = AddPlant(4, 3, SeedType::SEED_CATTAIL);
		Plant* aPotCattail = AddPlant(5, 3, SeedType::SEED_CATTAIL);
		fprintf(stderr, "[PVZ-MOD] test cattail: lawn planted=%d pot planted=%d\n",
			aLawnCattail != nullptr, aPotCattail != nullptr);
	}

	// [PVZ-MOD] 6-3 black football test
	if (SDL_getenv("PVZ_MOD_TEST_63") != nullptr)
	{
		Plant* aBait = AddPlant(6, 2, SeedType::SEED_TALLNUT);
		Zombie* aBlack = AddZombieInRow(ZombieType::ZOMBIE_FOOTBALL, 2, 520);
		if (aBait != nullptr && aBlack != nullptr)
		{
			aBlack->EatPlant(aBait);
			aBlack->EatPlant(aBait);
		}
		fprintf(stderr, "[PVZ-MOD] test 63: black football vs tallnut, two bites forced\n");
	}
	// [PVZ-MOD] 6-2 visual test: gatling-head newspaper zombie + zamboni
	if (SDL_getenv("PVZ_MOD_TEST_62") != nullptr)
	{
		AddZombieInRow(ZombieType::ZOMBIE_NEWSPAPER, 2, 500);
		AddZombieInRow(ZombieType::ZOMBIE_ZAMBONI, 3, 500);
		fprintf(stderr, "[PVZ-MOD] test 62: newspaper (gatling head) + zamboni spawned\n");
	}
	// [PVZ-MOD] 图鉴截图测试：直接打开指定植物的图鉴页
	if (const char* aAlmanacSeed = SDL_getenv("PVZ_MOD_TEST_ALMANAC"))
	{
		SeedType aSeed = (SeedType)std::atoi(aAlmanacSeed);
		fprintf(stderr, "[PVZ-MOD] test almanac open seed=%d\n", (int)aSeed);
		mApp->DoAlmanacDialog(aSeed, ZombieType::ZOMBIE_INVALID);
	}

	// [PVZ-MOD] 钱袋奖励测试：直接打开第六章的过关奖励页
	if (SDL_getenv("PVZ_MOD_TEST_AWARD") != nullptr)
	{
		mApp->mPlayerInfo->SetLevel(55);
		fprintf(stderr, "[PVZ-MOD] test award money bag open\n");
		mApp->ShowAwardScreen(AwardType::AWARD_FORLEVEL, false);
	}

	// [PVZ-MOD] 僵尸特性测试：扶梯/巨人碾压普通植物，坚果与地刺留下；舞王跳舞免疫
	if (SDL_getenv("PVZ_MOD_TEST_LADDER_ARMOR") != nullptr)
	{
		ModSpawnDroppedArmor(5, 1, 200, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET);
		Zombie* aLadder = AddZombieInRow(ZombieType::ZOMBIE_LADDER, 1, 0);
		if (aLadder) aLadder->mPosX = 690.0f;
		std::fprintf(stderr, "[PVZ-MOD] test ladder armor: bucket at col5 row1, ladder x690\n");
	}
	if (SDL_getenv("PVZ_MOD_TEST_ZOMBIE_SPECIAL") != nullptr)
	{
		AddPlant(3, 1, SeedType::SEED_WALLNUT);
		AddPlant(4, 1, SeedType::SEED_PEASHOOTER);
		AddPlant(5, 1, SeedType::SEED_SPIKEWEED);
		AddPlant(3, 2, SeedType::SEED_PEASHOOTER);
		AddPlant(4, 2, SeedType::SEED_TALLNUT);
		AddPlant(2, 3, SeedType::SEED_PEASHOOTER);
		AddPlant(5, 2, SeedType::SEED_SPIKEWEED);
		Zombie* aLadder = AddZombieInRow(ZombieType::ZOMBIE_LADDER, 1, 0);
		Zombie* aGarg = AddZombieInRow(ZombieType::ZOMBIE_GARGANTUAR, 2, 0);
		Zombie* aDancer = AddZombieInRow(ZombieType::ZOMBIE_DANCER, 3, 0);
		if (aLadder) aLadder->mPosX = 470.0f;
		if (aGarg) aGarg->mPosX = 470.0f;
		if (aDancer)
		{
			aDancer->mPosX = 520.0f;
			int aOldHealth = aDancer->mBodyHealth;
			aDancer->TakeDamage(50, 0U);
			fprintf(stderr, "[PVZ-MOD] test dancer health %d -> %d\n", aOldHealth, aDancer->mBodyHealth);
		}
		fprintf(stderr, "[PVZ-MOD] test zombie special: ladder/garg/dancer at rows 1/2/3\n");
	}

	// [PVZ-MOD] 模仿者测试：基底保留，模仿者变身结束后掉复制卡
	if (SDL_getenv("PVZ_MOD_TEST_IMITATER") != nullptr)
	{
		Plant* aBase = AddPlant(2, 1, SeedType::SEED_PEASHOOTER);
		if (aBase != nullptr)
		{
			mModPendingMergeBase = SeedType::SEED_PEASHOOTER;
			aBase->Die();
		}
		Plant* aMerged = AddPlant(2, 1, SeedType::SEED_REPEATER);
		Plant* aImitater = AddPlant(2, 1, SeedType::SEED_IMITATER, SeedType::SEED_REPEATER);
		if (aImitater != nullptr)
		{
			aImitater->mImitaterType = SeedType::SEED_REPEATER;
			aImitater->mStateCountdown = 30;
			if (aMerged != nullptr)
			{
				aImitater->mModMerged = aMerged->mModMerged;
				aImitater->mModMergedBase = aMerged->mModMergedBase;
				aImitater->mModCobMortar = aMerged->mModCobMortar;
			}
		}
		fprintf(stderr, "[PVZ-MOD] test imitater planted on merged repeater at (2,1), base kept\n");
	}

	if (SDL_getenv("PVZ_MOD_TEST_SUNSHROOM_POT") != nullptr)
	{
		AddPlant(5, 1, SeedType::SEED_FLOWERPOT);
		Plant* aOnPot = AddPlant(5, 1, SeedType::SEED_SUNSHROOM);
		AddPlant(7, 1, SeedType::SEED_SUNFLOWER);
		Plant* aOnSun = AddPlant(7, 1, SeedType::SEED_SUNSHROOM);
		std::fprintf(stderr, "[PVZ-MOD] test sunshroom: on pot overlap=%d alive=%d, on sunflower overlap=%d alive=%d\n",
			aOnPot ? (int)aOnPot->mModOverlapPlanted : -1, aOnPot && !aOnPot->mDead,
			aOnSun ? (int)aOnSun->mModOverlapPlanted : -1, aOnSun && !aOnSun->mDead);
	}

	if (SDL_getenv("PVZ_MOD_TEST_GATLING_FUME") != nullptr)
	{
		Plant* aFume = AddPlant(2, 2, SeedType::SEED_FUMESHROOM);
		mModPendingMergeBase = SeedType::SEED_FUMESHROOM;
		if (aFume) aFume->Die();
		Plant* aGatling = AddPlant(2, 2, SeedType::SEED_GATLINGPEA);
		if (aGatling) aGatling->SetSleeping(false);
		AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, 620);
		std::fprintf(stderr, "[PVZ-MOD] test gatling fume: merged=%d base=%d\n", aGatling ? (int)aGatling->mModMerged : -1, aGatling ? (int)aGatling->mModMergedBase : -1);
	}

	if (SDL_getenv("PVZ_MOD_TEST_68_69") != nullptr)
	{
		AddZombieInRow(ZombieType::ZOMBIE_DANCER, 1, 620);
		AddZombieInRow(ZombieType::ZOMBIE_NEWSPAPER, 2, 620);
		AddZombieInRow(ZombieType::ZOMBIE_ZAMBONI, 3, 620);
		AddZombieInRow(ZombieType::ZOMBIE_REDEYE_GARGANTUAR, 4, 620);
		std::fprintf(stderr, "[PVZ-MOD] test 68/69 spawns: dancer row1 newspaper row2 zamboni row3 redeye row4\n");
	}

	if (SDL_getenv("PVZ_MOD_TEST_GATLING_KERNEL") != nullptr)
	{
		Plant* aKernel = AddPlant(2, 2, SeedType::SEED_KERNELPULT);
		mModPendingMergeBase = SeedType::SEED_KERNELPULT;
		if (aKernel) aKernel->Die();
		Plant* aGatling = AddPlant(2, 2, SeedType::SEED_GATLINGPEA);
		if (aGatling) aGatling->SetSleeping(false);
		AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, 620);
		std::fprintf(stderr, "[PVZ-MOD] test gatling kernel: merged=%d base=%d\n", aGatling ? (int)aGatling->mModMerged : -1, aGatling ? (int)aGatling->mModMergedBase : -1);
	}

	if (SDL_getenv("PVZ_MOD_TEST_MAGNET") != nullptr)
	{
		Plant* aMagnet = AddPlant(2, 2, SeedType::SEED_GOLD_MAGNET, SeedType::SEED_NONE);
		Coin* aSilver = AddCoin(400, 300, CoinType::COIN_SILVER, CoinMotion::COIN_MOTION_FROM_SKY);
		Coin* aGold = AddCoin(450, 300, CoinType::COIN_GOLD, CoinMotion::COIN_MOTION_FROM_SKY);
		Coin* aDiamond = AddCoin(500, 300, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_FROM_SKY);
		aSilver->mCoinAge = 60; aGold->mCoinAge = 60; aDiamond->mCoinAge = 60;
		AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, 650);
		AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 3, 680);
		if (aMagnet)
		{
			aMagnet->mState = PlantState::STATE_READY;
			aMagnet->GoldMagnetFindTargets();
		}
		std::fprintf(stderr, "[PVZ-MOD] test magnet: 3 coins, 2 zombies, direct suck\n");
	}

	if (SDL_getenv("PVZ_MOD_TEST_GLOOM") != nullptr)

	{
	
	// [PVZ-MOD] 忧郁菇合并专用测试：只留一株合并忧郁菇 + 一个目标僵尸，便于截图取证
	
	Plant* aBase = AddPlant(2, 2, SeedType::SEED_PEASHOOTER);
	
	if (aBase != nullptr)
	
	{
		
	mModPendingMergeBase = SeedType::SEED_PEASHOOTER;
		
	aBase->Die();
		
	Plant* aMerged = AddPlant(2, 2, SeedType::SEED_GLOOMSHROOM);
		
	if (aMerged != nullptr)
			
	aMerged->SetSleeping(false);
	
	}
	
	Zombie* aZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZombie != nullptr)
		
	aZombie->mPosX = 430.0f;
		std::fprintf(stderr, "[PVZ-MOD] test gloom: merged gloom+pea at (2,2), zombie row2 x430, slot span cob=%d pea=%d\n",
		
	SeedPacketSlotSpan(SeedType::SEED_COBCANNON), SeedPacketSlotSpan(SeedType::SEED_PEASHOOTER));

	}


	if (SDL_getenv("PVZ_MOD_TEST_GLOOM_PUFF") != nullptr)
	{
		// [PVZ-MOD] 忧郁菇 8 方向短射程喷菇弹：单独种植 vs 大喷菇基底合并
		Plant* aSolo = AddPlant(3, 3, SeedType::SEED_GLOOMSHROOM);
		if (aSolo != nullptr)
			aSolo->SetSleeping(false);
		Plant* aFumeBase = AddPlant(6, 3, SeedType::SEED_FUMESHROOM);
		if (aFumeBase != nullptr)
		{
			mModPendingMergeBase = SeedType::SEED_FUMESHROOM;
			aFumeBase->Die();
			Plant* aMerged = AddPlant(6, 3, SeedType::SEED_GLOOMSHROOM);
			if (aMerged != nullptr)
				aMerged->SetSleeping(false);
		}
		Zombie* aZ2 = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
		Zombie* aZ3 = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 3, Zombie::ZOMBIE_WAVE_DEBUG);
		Zombie* aZ4 = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 4, Zombie::ZOMBIE_WAVE_DEBUG);
		if (aZ2) aZ2->mPosX = 400.0f;
		if (aZ3) aZ3->mPosX = 470.0f;
		if (aZ4) aZ4->mPosX = 400.0f;
		std::fprintf(stderr, "[PVZ-MOD] test gloom puff: solo (3,3), fume-merge (6,3), zombies rows 2/3/4\n");
	}

	if (SDL_getenv("PVZ_MOD_TEST_COB_CARDS") != nullptr)
	{
		// [PVZ-MOD] 玉米炮双卡：同一张选卡生成两张卡，分别种出单格迫击炮/双格加农炮
		SeedPacket& aMortarCard = mSeedBank->mSeedPackets[0];
		aMortarCard.SetPacketType(SeedType::SEED_COBCANNON);
		aMortarCard.mModCobMortarCard = true;
		aMortarCard.mActive = true;
		aMortarCard.mRefreshing = false;
		aMortarCard.mRefreshTime = 0;
		SeedPacket& aCannonCard = mSeedBank->mSeedPackets[1];
		aCannonCard.SetPacketType(SeedType::SEED_COBCANNON);
		aCannonCard.mModCobMortarCard = false;
		aCannonCard.mActive = true;
		aCannonCard.mRefreshing = false;
		aCannonCard.mRefreshTime = 0;
		mSeedBank->UpdateWidth();

		GameScenes aOldScene = mApp->mGameScene;
		mApp->mGameScene = GameScenes::SCENE_PLAYING;
		// [PVZ-MOD] 迫击炮用三线基底验证放射弹继承追踪/精确
		Plant* aMortarBase = AddPlant(2, 1, SeedType::SEED_THREEPEATER);
		if (aMortarBase != nullptr)
		{
			mModPendingMergeBase = SeedType::SEED_THREEPEATER;
			aMortarBase->Die();
		}
		aMortarCard.MouseDown(0, 0, 1);
		std::fprintf(stderr, "[PVZ-MOD] test cob cards: mortar cursor kind %d\n", mCursorObject->mModCardKind);
		MouseDownWithPlant(GridToPixelX(2, 1) + 50, GridToPixelY(2, 1) + 50, 1);
		Plant* aMortar = GetTopPlantAt(2, 1, PlantPriority::TOPPLANT_ANY);
		PlantsOnLawn aMortarCells;
		GetPlantsOnLawn(2, 1, &aMortarCells);
		GetPlantsOnLawn(3, 1, &aMortarCells);
		std::fprintf(stderr, "[PVZ-MOD] test cob cards: mortar plant=%p mortar=%d\n",
			(void*)aMortar, aMortar != nullptr && aMortar->mModCobMortar ? 1 : 0);
		AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 0, 0);
		AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 1, 0);

		// [PVZ-MOD] 先放一株豌豆作基底，验证加农炮合并后的 3 倍炮伤与 24 发放射载荷
		Plant* aCannonBase = AddPlant(5, 2, SeedType::SEED_THREEPEATER);
		if (aCannonBase != nullptr)
		{
			mModPendingMergeBase = SeedType::SEED_THREEPEATER;
			aCannonBase->Die();
		}
		aCannonCard.MouseDown(0, 0, 1);
		std::fprintf(stderr, "[PVZ-MOD] test cob cards: cannon cursor kind %d\n", mCursorObject->mModCardKind);
		MouseDownWithPlant(GridToPixelX(5, 2) + 50, GridToPixelY(5, 2) + 50, 1);
		Plant* aCannon = GetTopPlantAt(5, 2, PlantPriority::TOPPLANT_ANY);
		PlantsOnLawn aCannonLeft;
		PlantsOnLawn aCannonRight;
		GetPlantsOnLawn(5, 2, &aCannonLeft);
		GetPlantsOnLawn(6, 2, &aCannonRight);
		std::fprintf(stderr, "[PVZ-MOD] test cob cards: cannon plant=%p mortar=%d cells %d/%d\n",
			(void*)aCannon, aCannon != nullptr && aCannon->mModCobMortar ? 1 : 0,
			aCannonLeft.mNormalPlant != nullptr ? 1 : 0, aCannonRight.mNormalPlant != nullptr ? 1 : 0);
		if (aCannon != nullptr)
		{
			aCannon->mState = PlantState::STATE_COBCANNON_READY;
			aCannon->mStateCountdown = 0;
			aCannon->mShootingCounter = 0;
			Zombie* aTarget = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, 0);
			if (aTarget != nullptr)
			{
				aTarget->mPosX = 650.0f;
				aTarget->mBodyHealth = 5000;
				aTarget->mBodyMaxHealth = 5000;
			}
			aCannon->CobCannonFire(GridToPixelX(6, 2) + 40, GridToPixelY(6, 2) + 40);
			std::fprintf(stderr, "[PVZ-MOD] test cob cards: cannon fired at row2, target zombie health 5000\n");
		}
		mApp->mGameScene = aOldScene;
	}

	if (SDL_getenv("PVZ_MOD_TEST_COB") != nullptr)

	{
	
	// [PVZ-MOD] 玉米炮测试：默认双格加农�?+ 单格迫击炮自动索�?+ 右键形态切�?	
	Plant* aCob = AddPlant(4, 2, SeedType::SEED_COBCANNON);
	
	if (aCob != nullptr)
	
	{
		
	aCob->mState = PlantState::STATE_COBCANNON_ARMING;
		
	aCob->mStateCountdown = 0;
		
	aCob->mShootingCounter = 0;
		
	PlantsOnLawn aLeft;
		
	PlantsOnLawn aRight;
			GetPlantsOnLawn(4, 2, &aLeft);
			GetPlantsOnLawn(5, 2, &aRight);
			std::fprintf(stderr, "[PVZ-MOD] test cob: double-cell cannon at (4,2), cells (4,2)=%d (5,2)=%d, pos x=%d y=%d reanim=%d\n",
			
	aLeft.mNormalPlant != nullptr, aRight.mNormalPlant != nullptr, aCob->mX, aCob->mY, (int)aCob->mBodyReanimID);
	
	}
	
	Plant* aMortar = AddPlant(2, 1, SeedType::SEED_COBCANNON);
	
	if (aMortar != nullptr)
	
	{
		
	aMortar->mModCobMortar = true;
		
	aMortar->mState = PlantState::STATE_COBCANNON_ARMING;
		
	aMortar->mStateCountdown = 0;
		
	aMortar->mShootingCounter = 0;
		
	PlantsOnLawn aMortarLeft;
		
	PlantsOnLawn aMortarRight;
			GetPlantsOnLawn(2, 1, &aMortarLeft);
			GetPlantsOnLawn(3, 1, &aMortarRight);
			std::fprintf(stderr, "[PVZ-MOD] test cob: single-cell mortar at (2,1), cells (2,1)=%d (3,1)=%d, pos x=%d y=%d reanim=%d\n",
			
	aMortarLeft.mNormalPlant != nullptr, aMortarRight.mNormalPlant != nullptr, aMortar->mX, aMortar->mY, (int)aMortar->mBodyReanimID);
	
	}
	
	// 直接调用右键入口验证两种切换都走得�?	
	if (aCob != nullptr)
	
	{
		
	aCob->MouseDown(0, 0, -1);
		
	aCob->MouseDown(0, 0, -1);
	
	}
	
	Zombie* aZ1 = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ1 != nullptr) aZ1->mPosX = 640.0f;
	
	Zombie* aZ2 = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ2 != nullptr) aZ2->mPosX = 700.0f;
	
	Zombie* aZ3 = AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 4, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ3 != nullptr) aZ3->mPosX = 600.0f;
		std::fprintf(stderr, "[PVZ-MOD] test cob: zombies rows 1/3/4\n");

	}


	if (SDL_getenv("PVZ_MOD_TEST_COB_ART") != nullptr)

	{
	
	// [PVZ-MOD] 合并玉米炮美术测试：一排单格迫击炮 + 一排双格加农炮
		auto aAddMergedCob = [&](int aCol, int aRow, SeedType aBase, bool aMortar)
	
	{
		
	Plant* aBasePlant = AddPlant(aCol, aRow, aBase);
		
	if (aBasePlant == nullptr)
			
	return;
		
	mModPendingMergeBase = aBase;
		
	aBasePlant->Die();
		
	Plant* aCob = AddPlant(aCol, aRow, SeedType::SEED_COBCANNON);
		
	if (aCob == nullptr)
			
	return;
		
	aCob->mModCobMortar = aMortar;
		
	aCob->InitModCobVisuals();
		
	aCob->mState = PlantState::STATE_COBCANNON_READY;
		
	aCob->mStateCountdown = 0;
		
	aCob->mShootingCounter = 0;
			std::fprintf(stderr, "[PVZ-MOD] test cob art: base %d at (%d,%d) mortar %d\n",
				(int)aBase, aCol, aRow, aMortar ? 1 : 0);
	
	};

	
	aAddMergedCob(1, 1, SeedType::SEED_PEASHOOTER, true);
	
	aAddMergedCob(3, 1, SeedType::SEED_CABBAGEPULT, true);
	
	aAddMergedCob(5, 1, SeedType::SEED_MELONPULT, true);
	
	aAddMergedCob(7, 1, SeedType::SEED_KERNELPULT, true);
	
	aAddMergedCob(1, 3, SeedType::SEED_PEASHOOTER, false);
	
	aAddMergedCob(4, 3, SeedType::SEED_CABBAGEPULT, false);
	
	aAddMergedCob(7, 3, SeedType::SEED_KERNELPULT, false);
		std::fprintf(stderr, "[PVZ-MOD] test cob art: mortars row1 (pea/cabbage/melon/kernel), cannons row3 (pea/cabbage/kernel)\n");

	}

	if (SDL_getenv("PVZ_MOD_TEST_REPEATER") != nullptr)
	{
		Plant* aBase = AddPlant(1, 1, SeedType::SEED_PEASHOOTER);
		PlantingReason aRepReason = CanPlantAt(1, 1, SeedType::SEED_REPEATER);
		bool aRepUpgrade = aBase != nullptr && aBase->IsUpgradableTo(SeedType::SEED_REPEATER);
		std::fprintf(stderr, "[PVZ-MOD] test repeater: CanPlantAt(1,1,repeater)=%d upgradable=%d\n",
			(int)aRepReason, aRepUpgrade ? 1 : 0);
		if (aRepUpgrade)
		{
			mModPendingMergeBase = SeedType::SEED_PEASHOOTER;
			aBase->Die();
		}
		Plant* aRep = AddPlant(1, 1, SeedType::SEED_REPEATER);
		Plant* aCellPlant = GetTopPlantAt(1, 1, PlantPriority::TOPPLANT_ANY);
		AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 1, 0);
		std::fprintf(stderr, "[PVZ-MOD] test repeater: repeater merged on peashooter, cone zombie row1; merged=%d cell_seed=%d\n",
			aRep ? (aRep->mModMerged ? 1 : 0) : -1,
			aCellPlant ? (int)aCellPlant->mSeedType : -1);

		Plant* aSnowBase = AddPlant(2, 1, SeedType::SEED_SNOWPEA);
		bool aSnowUpgrade = aSnowBase != nullptr && aSnowBase->IsUpgradableTo(SeedType::SEED_REPEATER);
		if (aSnowUpgrade)
		{
			mModPendingMergeBase = SeedType::SEED_SNOWPEA;
			aSnowBase->Die();
		}
		Plant* aSnowRep = AddPlant(2, 1, SeedType::SEED_REPEATER);
		std::fprintf(stderr, "[PVZ-MOD] test repeater: snowpea merge upgradable=%d merged=%d\n",
			aSnowUpgrade ? 1 : 0, aSnowRep ? (aSnowRep->mModMerged ? 1 : 0) : -1);

		Plant* aThreeBase = AddPlant(3, 1, SeedType::SEED_THREEPEATER);
		bool aThreeUpgrade = aThreeBase != nullptr && aThreeBase->IsUpgradableTo(SeedType::SEED_REPEATER);
		if (aThreeUpgrade)
		{
			mModPendingMergeBase = SeedType::SEED_THREEPEATER;
			aThreeBase->Die();
		}
		Plant* aThreeRep = AddPlant(3, 1, SeedType::SEED_REPEATER);
		ModSpawnDroppedArmor(4, 1, 400, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
		AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 0, 0);
		AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 1, 0);
		AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 2, 0);
		Plant* aThreeCell = GetTopPlantAt(3, 1, PlantPriority::TOPPLANT_ANY);
		std::fprintf(stderr, "[PVZ-MOD] test repeater: threepeater merge upgradable=%d merged=%d cell_seed=%d\n",
			aThreeUpgrade ? 1 : 0, aThreeRep ? (aThreeRep->mModMerged ? 1 : 0) : -1,
			aThreeCell ? (int)aThreeCell->mSeedType : -1);

		// [PVZ-MOD] 链式合并：三线基底的双发 → 机枪，验证有效基底继续传给机枪。
		if (aThreeRep != nullptr && aThreeRep->IsUpgradableTo(SeedType::SEED_GATLINGPEA))
		{
			SeedType aEffectiveBase = aThreeRep->mModMergedBase;
			mModPendingMergeBase = aEffectiveBase;
			aThreeRep->Die();
			Plant* aGat = AddPlant(3, 1, SeedType::SEED_GATLINGPEA);
			std::fprintf(stderr, "[PVZ-MOD] test gatling chain: base=%d merged=%d gatling_base=%d\n",
				(int)aEffectiveBase, aGat ? (aGat->mModMerged ? 1 : 0) : -1,
				aGat ? (int)aGat->mModMergedBase : -1);
		}
	}

	if (SDL_getenv("PVZ_MOD_TEST_POLE") != nullptr)
	{
		Zombie* aPole = AddZombieInRow(ZombieType::ZOMBIE_POLEVAULTER, 2, Zombie::ZOMBIE_WAVE_DEBUG);
		if (aPole != nullptr)
		{
			aPole->mPosX = 430.0f;
			aPole->mX = 430;
			aPole->mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
			aPole->mHelmHealth = 370;
			aPole->mHelmMaxHealth = 370;
			std::fprintf(stderr, "[PVZ-MOD] test pole: polevaulter at row2 x430 with cone helm\n");
		}
		AddPlant(4, 2, SeedType::SEED_SUNFLOWER);
		AddPlant(2, 2, SeedType::SEED_SUNFLOWER);
	}

	if (SDL_getenv("PVZ_MOD_TEST_HELM_IMP") != nullptr)
	{
		Zombie* aImp = AddZombieInRow(ZombieType::ZOMBIE_IMP, 2, Zombie::ZOMBIE_WAVE_DEBUG);
		if (aImp != nullptr)
		{
			aImp->mPosX = 430.0f;
			aImp->mX = 430;
			aImp->mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
			aImp->mHelmHealth = 370;
			aImp->mHelmMaxHealth = 370;
			std::fprintf(stderr, "[PVZ-MOD] test imp: imp at row2 x430 with cone helm\n");
		}
	}

	if (SDL_getenv("PVZ_MOD_TEST_COB_BUTTER") != nullptr)

	{
	
	// [PVZ-MOD] 玉米投手基底：黄油迫击炮 + 黄油玉米炮弹
		auto aAddMergedButterCob = [&](int aCol, int aRow, bool aMortar)
	
	{
		
	Plant* aBase = AddPlant(aCol, aRow, SeedType::SEED_KERNELPULT);
		
	if (aBase == nullptr)
			
	return;
		
	mModPendingMergeBase = SeedType::SEED_KERNELPULT;
		
	aBase->Die();
		
	Plant* aCob = AddPlant(aCol, aRow, SeedType::SEED_COBCANNON);
		
	if (aCob == nullptr)
			
	return;
		
	aCob->mModCobMortar = aMortar;
		
	aCob->InitModCobVisuals();
		
	aCob->mState = PlantState::STATE_COBCANNON_READY;
		
	aCob->mStateCountdown = 0;
		
	aCob->mShootingCounter = 0;
		
	if (!aMortar)
			
	aCob->CobCannonFire(530, GridToPixelY(0, aRow) + 40);
			std::fprintf(stderr, "[PVZ-MOD] test cob butter: base kernel at (%d,%d) mortar %d\n",
			
	aCol, aRow, aMortar ? 1 : 0);
	
	};

	
	aAddMergedButterCob(2, 2, true);
	
	aAddMergedButterCob(5, 1, false);
	
	Zombie* aZ1 = AddZombieInRow(ZombieType::ZOMBIE_GARGANTUAR, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ1 != nullptr) aZ1->mPosX = 450.0f;
	
	Zombie* aZ2 = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ2 != nullptr) aZ2->mPosX = 500.0f;
		std::fprintf(stderr, "[PVZ-MOD] test cob butter: zombie rows 1/2\n");

	}


	if (SDL_getenv("PVZ_MOD_TEST_COB_MORTAR") != nullptr)

	{
	
	// [PVZ-MOD] 单格迫击�?+ 豌豆基底：炮弹落点炸�?300/20 = 15 颗豌�?	
	Plant* aBase = AddPlant(3, 1, SeedType::SEED_PEASHOOTER);
	
	if (aBase != nullptr)
	
	{
		
	mModPendingMergeBase = SeedType::SEED_PEASHOOTER;
		
	aBase->Die();
		
	Plant* aMortar = AddPlant(3, 1, SeedType::SEED_COBCANNON);
		
	if (aMortar != nullptr)
		
	{
			
	aMortar->mModCobMortar = true;
			
	aMortar->mState = PlantState::STATE_COBCANNON_READY;
			
	aMortar->mStateCountdown = 0;
			
	aMortar->mShootingCounter = 0;
			
	aMortar->InitModCobVisuals();
			
	PlantsOnLawn aLeft;
			
	PlantsOnLawn aRight;
				GetPlantsOnLawn(3, 1, &aLeft);
				GetPlantsOnLawn(4, 1, &aRight);
				std::fprintf(stderr, "[PVZ-MOD] test cob mortar: merged=%d base=%d mortar=%d cells (3,1)=%d (4,1)=%d\n",
				
	aMortar->mModMerged ? 1 : 0, (int)aMortar->mModMergedBase, aMortar->mModCobMortar ? 1 : 0,
				
	aLeft.mNormalPlant != nullptr, aRight.mNormalPlant != nullptr);
		
	}
	
	}
	
	Zombie* aTarget = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 3, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aTarget != nullptr)
		
	aTarget->mPosX = 480.0f;
		std::fprintf(stderr, "[PVZ-MOD] test cob mortar: zombie row3 x480\n");

	}


	if (SDL_getenv("PVZ_MOD_TEST_COB_SALVO") != nullptr)

	{
	
	// [PVZ-MOD] 单格迫击炮齐射：全屏 5 个僵尸，最多锁 4 �?	
	Plant* aBase = AddPlant(2, 2, SeedType::SEED_PEASHOOTER);
	
	if (aBase != nullptr)
	
	{
		
	mModPendingMergeBase = SeedType::SEED_PEASHOOTER;
		
	aBase->Die();
		
	Plant* aMortar = AddPlant(2, 2, SeedType::SEED_COBCANNON);
		
	if (aMortar != nullptr)
		
	{
			
	aMortar->mModCobMortar = true;
			
	aMortar->mState = PlantState::STATE_COBCANNON_READY;
			
	aMortar->mStateCountdown = 0;
			
	aMortar->mShootingCounter = 0;
			
	aMortar->InitModCobVisuals();
				std::fprintf(stderr, "[PVZ-MOD] test cob salvo: mortar at (2,2), 5 zombies rows 0-4\n");
		
	}
	
	}
	
	for (int aRow = 0; aRow < 5; aRow++)
	
	{
		
	Zombie* aZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, aRow, Zombie::ZOMBIE_WAVE_DEBUG);
		
	if (aZombie != nullptr)
			
	aZombie->mPosX = 450.0f + aRow * 20.0f;
	
	}

	}


	if (SDL_getenv("PVZ_MOD_TEST_COB_EAT") != nullptr)

	{
	
	// [PVZ-MOD] 回归：单格迫击炮在低行、僵尸贴身时必须在被吃掉前开�?	
	Plant* aCob = AddPlant(3, 4, SeedType::SEED_COBCANNON);
	
	if (aCob != nullptr)
	
	{
		
	aCob->mModCobMortar = true;
		
	aCob->mState = PlantState::STATE_COBCANNON_ARMING;
		
	aCob->mStateCountdown = ModConfig::COBCANNON_MORTAR_ARM_TIME;
			std::fprintf(stderr, "[PVZ-MOD] test cob eat: mortar at (3,4) arming countdown=%d\n",
			
	aCob->mStateCountdown);
	
	}
	
	Zombie* aZombie = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 4, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZombie != nullptr) aZombie->mPosX = 430.0f;
		std::fprintf(stderr, "[PVZ-MOD] test cob eat: zombie row4 x430\n");

	}


	if (SDL_getenv("PVZ_MOD_TEST_CHOMPERPILE") != nullptr)

	{
	
	Plant* aPile = AddPlant(2, 2, SeedType::SEED_POTATOMINE);
	
	if (aPile != nullptr)
	
	{
		
	aPile->mState = PlantState::STATE_NOTREADY;
		
	aPile->mStateCountdown = 0;
		
	aPile->mPlantHealth = ModConfig::CHOMPER_PILE_HP;
		
	aPile->mPlantMaxHealth = ModConfig::CHOMPER_PILE_HP;
		
	aPile->mModArmorPile = true;
		
	aPile->mModArmorEatenCount = 2;
		
	aPile->mModArmorEatenTypes[0] = static_cast<int>(HelmType::HELMTYPE_PAIL);
		
	aPile->mModArmorEatenTypes[1] = static_cast<int>(HelmType::HELMTYPE_TRAFFIC_CONE);
			std::fprintf(stderr, "[PVZ-MOD] test chomperpile: armor pile at (2,2) hp %d, zombie at 260\n",
				ModConfig::CHOMPER_PILE_HP);
	
	}
	
	Zombie* aZ = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 2, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ != nullptr) { aZ->mPosX = 260.0f; aZ->mX = (int)aZ->mPosX; }
		ModSpawnDroppedArmor(5, 2, 1500, 0.0f, GridItemType::GRIDITEM_DROPPED_BUCKET);
		ModSpawnDroppedArmor(6, 2, 1500, 0.0f, GridItemType::GRIDITEM_DROPPED_CONE);
		std::fprintf(stderr, "[PVZ-MOD] test chomperpile: dropped bucket at (5,2) for size comparison\n");

	}


	if (SDL_getenv("PVZ_MOD_TEST_CHOMPER") != nullptr)

	{
	
	AddPlant(1, 1, SeedType::SEED_CHOMPER);
	
	Zombie* aZ1 = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ1 != nullptr) { aZ1->mPosX = 250.0f; aZ1->mX = (int)aZ1->mPosX; }
	
	Zombie* aZ2 = AddZombieInRow(ZombieType::ZOMBIE_TRAFFIC_CONE, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ2 != nullptr) { aZ2->mPosX = 300.0f; aZ2->mX = (int)aZ2->mPosX; }
	
	Zombie* aZ3 = AddZombieInRow(ZombieType::ZOMBIE_PAIL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ3 != nullptr) { aZ3->mPosX = 360.0f; aZ3->mX = (int)aZ3->mPosX; }
	
	Zombie* aZ4 = AddZombieInRow(ZombieType::ZOMBIE_NEWSPAPER, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ4 != nullptr) { aZ4->mPosX = 300.0f; aZ4->mX = (int)aZ4->mPosX; }
	
	Zombie* aZ5 = AddZombieInRow(ZombieType::ZOMBIE_NORMAL, 1, Zombie::ZOMBIE_WAVE_DEBUG);
	
	if (aZ5 != nullptr) { aZ5->mPosX = 340.0f; aZ5->mX = (int)aZ5->mPosX; }
		std::fprintf(stderr, "[PVZ-MOD] test chomper setup: chomper (1,1), normal 250, cone 300, pail 360\n");

	}


	if (SDL_getenv("PVZ_MOD_TEST_AMBUSH") != nullptr)

	{
	
	mModAmbushCount = 0;
	
	const char* aAmbushMode = SDL_getenv("PVZ_MOD_TEST_AMBUSH");
	
	bool aVisMode = (aAmbushMode != nullptr && std::strcmp(aAmbushMode, "vis") == 0);
	
	mModAmbushSpots[0].mRow = 1; mModAmbushSpots[0].mCol = aVisMode ? 2 : 7; mModAmbushSpots[0].mTimer = 120;
	
	mModAmbushSpots[1].mRow = 3; mModAmbushSpots[1].mCol = aVisMode ? 4 : 8; mModAmbushSpots[1].mTimer = 240;
	
	mModAmbushCount = 2;
	
	if (GetTopPlantAt(mModAmbushSpots[0].mCol, 1, PlantPriority::TOPPLANT_ANY) == nullptr)
		
	AddPlant(mModAmbushSpots[0].mCol, 1, SeedType::SEED_SUNFLOWER);
		std::fprintf(stderr, "[PVZ-MOD] test ambush: spots (row 1, col %d) t=120 and (row 3, col %d) t=240%s\n",
		
	mModAmbushSpots[0].mCol, mModAmbushSpots[1].mCol, aVisMode ? " (vis mode: visible columns)" : "");

	}

	std::fprintf(stderr, "[PVZ-MOD] hidden ambush: %d spot(s) in the rightmost %d columns\n",
	
	mModAmbushCount, ModConfig::AMBUSH_COLUMNS);

	for (int i = 0; i < mModAmbushCount; ++i)

	{
		std::fprintf(stderr, "[PVZ-MOD] hidden ambush spot %d: row %d col %d, timer %d frames\n",
			i, mModAmbushSpots[i].mRow, mModAmbushSpots[i].mCol, mModAmbushSpots[i].mTimer);

	}
	mModAmbushReady = (mModAmbushCount > 0);
}

void Board::ModAmbushFire(int theIndex)
{
	ModAmbushSpot& aSpot = mModAmbushSpots[theIndex];

	const ZombieType aTypes[5] =

	{
	
	ZombieType::ZOMBIE_IMP,
	
	ZombieType::ZOMBIE_NORMAL,
	
	ZombieType::ZOMBIE_TRAFFIC_CONE,
	
	ZombieType::ZOMBIE_PAIL,
	
	ZombieType::ZOMBIE_NEWSPAPER

	};

	int aTypeMask = std::clamp(mApp->mAmbushTypeMask, 0, 127);
	ZombieType aChosenTypes[7];
	int aChosenCount = 0;
	for (int aBit = 0; aBit < 7; ++aBit)
	{
		if ((aTypeMask & (1 << aBit)) != 0)
		{
			aChosenTypes[aChosenCount++] =
				aBit == 5 ? ZombieType::ZOMBIE_FOOTBALL :
				aBit == 6 ? ZombieType::ZOMBIE_POLEVAULTER :
				aTypes[aBit];
		}
	}
	if (aChosenCount <= 0)
	{
		std::fprintf(stderr, "[PVZ-MOD] hidden ambush: no zombie type selected (mask=0), skip\n");
		return;
	}
	ZombieType aZombieType = aChosenTypes[Sexy::Rand(aChosenCount)];


	Plant* aPlant = GetTopPlantAt(aSpot.mCol, aSpot.mRow, PlantPriority::TOPPLANT_ANY);

	if (aPlant != nullptr && ModConfig::AMBUSH_EAT_PLANT > 0)

	{
	
	int aX = aPlant->mX + 40;
	
	int aY = aPlant->mY + 40;
	
	int aRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, aSpot.mRow, 0);
	
	mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
	
	mApp->AddPvzpParticle(aX, aY, aRenderOrder, ParticleEffect::PARTICLE_PLANTING);
	
	mApp->AddPvzpParticle(aX, aY + 20, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_RISE);
	
	aPlant->mRecentlyEatenCountdown = 40;

	
	// [PVZ-MOD] �?Zombie::EatPlant 口径一致：被啃掉阳光的植物（向日葵/坚果墙）�?	
	// "�?40 血一个阶�?把剩余阶段一次结算掉，避免埋伏秒杀时玩家白丢植物、拿不到阳光�?	
	int aSunPerStage = 0;
	
	if (aPlant->mSeedType == SeedType::SEED_SUNFLOWER && !mApp->IsIZombieLevel() &&
			ModConfig::SUNFLOWER_SUN_WHEN_EATEN > 0)
	
	{
		
	aSunPerStage = ModConfig::SUNFLOWER_SUN_WHEN_EATEN;
	
	}
		else if (aPlant->mSeedType == SeedType::SEED_WALLNUT && !mApp->IsIZombieLevel() &&
			ModConfig::WALLNUT_SUN_WHEN_EATEN > 0)
	
	{
		
	aSunPerStage = ModConfig::WALLNUT_SUN_WHEN_EATEN;
	
	}
	
	if (aSunPerStage > 0)
	
	{
		
	int aStages = (aPlant->mPlantHealth + 39) / 40;
		
	int aCoinCount = aStages * (aSunPerStage / 25);
		
	if (aCoinCount < 1)
		
	{
			
	aCoinCount = 1;
		
	}
		
	if (aCoinCount > 8)  // 一次最�?8 枚，避免坚果墙这种大血量刷�?		
	{
			
	aCoinCount = 8;
		
	}
		
	for (int i = 0; i < aCoinCount; i++)
		
	{
			
	AddCoin(aPlant->mX + 5 * i, aPlant->mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
		
	}
			std::fprintf(stderr, "[PVZ-MOD] hidden ambush ate the plant at (%d, %d): dropped %d sun coin(s) (+%d sun when collected)\n",
			
	aPlant->mPlantCol, aPlant->mRow, aCoinCount, aCoinCount * 25);
	
	}
		else
	
	{
			std::fprintf(stderr, "[PVZ-MOD] hidden ambush ate the plant at (%d, %d)\n",
			
	aPlant->mPlantCol, aPlant->mRow);
	
	}
	
	aPlant->Die();

	}


	int aSpawnCount = 1;
	if (ModConfig::AMBUSH_ZOMBIE_MULTIPLIER > 0)
	{
		aSpawnCount = std::clamp(mApp->mAmbushCountMultiplier, 1, 10);
	}
	for (int aSpawn = 0; aSpawn < aSpawnCount; ++aSpawn)
	{
		ZombieType aSpawnType = aChosenTypes[Sexy::Rand(aChosenCount)];
		Zombie* aZombie = AddZombieInRow(aSpawnType, aSpot.mRow, Zombie::ZOMBIE_WAVE_DEBUG);
		if (aZombie != nullptr)
		{
			aZombie->RiseFromGrave(aSpot.mCol, aSpot.mRow);
			aZombie->mPosX += aSpawn * 7.0f;
			std::fprintf(stderr, "[PVZ-MOD] hidden ambush spawned zombie type %d at (row %d, col %d) pos (%.1f, %.1f) alt %.1f phase %d wave %d (%d/%d)\n",
				static_cast<int>(aSpawnType), aSpot.mRow, aSpot.mCol, aZombie->mPosX, aZombie->mPosY,
				aZombie->mAltitude, static_cast<int>(aZombie->mZombiePhase), aZombie->mFromWave,
				aSpawn + 1, aSpawnCount);
		}
	}
}

void Board::ModUpdateHiddenAmbush()
{
	if (mLevel == 55)
		return;

	if (ModConfig::HIDDEN_AMBUSH <= 0)
	
	return;

	if (mMainCounter < static_cast<uint32_t>(ModConfig::AMBUSH_SETUP_FRAMES))
	
	return;

	if (!mModAmbushReady)
	{
		ModSetupHiddenAmbush();
		if (mModAmbushCount > 0)
			mModAmbushReady = true;
	}


	for (int i = 0; i < mModAmbushCount; ++i)

	{
	
	if (mModAmbushSpots[i].mTimer <= 0)
			continue;
		--mModAmbushSpots[i].mTimer;
	
	if (mModAmbushSpots[i].mTimer == 0)
	
	{
			ModAmbushFire(i);

		
	// [PVZ-MOD] 一轮打完后换一个隐藏格继续埋伏，整局持续
		
	if (ModConfig::AMBUSH_REPEAT > 0 && mModAmbushCount > 0)
		
	{
			
	int aFirstCol = MAX_GRID_SIZE_X - ModConfig::AMBUSH_COLUMNS;
			
	for (int aTry = 0; aTry < 80; ++aTry)
			
	{
				
	int aCol = aFirstCol + Sexy::Rand(ModConfig::AMBUSH_COLUMNS);
				
	int aRow = Sexy::Rand(MAX_GRID_SIZE_Y);
				
	if (!RowCanHaveZombieType(aRow, ZombieType::ZOMBIE_NORMAL))
						continue;

				
	bool aTaken = false;
				
	for (int j = 0; j < mModAmbushCount; ++j)
				
	{
					
	if (j == i)
							continue;
					
	if (mModAmbushSpots[j].mRow == aRow && mModAmbushSpots[j].mCol == aCol)
					
	{
						
	aTaken = true;
							break;
					
	}
				
	}
				
	if (aTaken)
						continue;

				
	mModAmbushSpots[i].mRow = aRow;
				
	mModAmbushSpots[i].mCol = aCol;
					break;
			
	}
			
	int aRepeatMin = ModConfig::AMBUSH_REPEAT_MIN_FRAMES;
			
	int aRepeatMax = ModConfig::AMBUSH_REPEAT_MAX_FRAMES;
			
	if (SDL_getenv("PVZ_MOD_TEST_AMBUSH") != nullptr)
			
	{
				
	aRepeatMin = 400;
				
	aRepeatMax = 700;
			
	}
			
	mModAmbushSpots[i].mTimer = aRepeatMin + Sexy::Rand(aRepeatMax - aRepeatMin + 1);
				std::fprintf(stderr,
					"[PVZ-MOD] hidden ambush re-armed at (row %d, col %d), next zombie in %d frames\n",
				
	mModAmbushSpots[i].mRow, mModAmbushSpots[i].mCol, mModAmbushSpots[i].mTimer);
		
	}
	
	}

	}
}

void Board::ModReturnSquashCard()
{

	if (ModConfig::SQUASH_RETURN_CARD <= 0)

	{
	
	return;

	}


	for (int i = 0; i < mSeedBank->mNumPackets; i++)

	{
	
	SeedPacket& aPacket = mSeedBank->mSeedPackets[i];
	
	bool aIsSquash = (aPacket.mPacketType == SeedType::SEED_SQUASH);
	
	bool aIsImitaterSquash = (aPacket.mPacketType == SeedType::SEED_IMITATER &&
		
	aPacket.mImitaterType == SeedType::SEED_SQUASH);
	
	if (aIsSquash || aIsImitaterSquash)
	
	{
			std::fprintf(stderr, "[PVZ-MOD] squash packet found: active %d, refreshing %d, refresh time %d\n",
			
	aPacket.mActive ? 1 : 0, aPacket.mRefreshing ? 1 : 0, aPacket.mRefreshTime);
		
	if (ModConfig::SQUASH_CARD_INSTANT > 0)
		
	{
			
	// 砸罐子式：卡片原地恢复成可用状态（就像刚种下前那样），不进入冷�?			
	aPacket.mActive = true;
			
	aPacket.mRefreshing = false;
			
	aPacket.mRefreshCounter = 0;
			
	aPacket.mRefreshTime = 0;
			
	aPacket.mTimesUsed = 0;
				std::fprintf(stderr, "[PVZ-MOD] squash smashed: seed card returned instantly (vasebreaker style)\n");
		
	}
			else
		
	{
			
	aPacket.mActive = false;
			
	aPacket.mRefreshing = true;
			
	aPacket.mRefreshCounter = 0;
			
	aPacket.mRefreshTime = ModConfig::SQUASH_CARD_COOLDOWN;
				std::fprintf(stderr, "[PVZ-MOD] squash smashed: seed card returns (cooldown %d frames)\n",
					ModConfig::SQUASH_CARD_COOLDOWN);
		
	}
		
	return;
	
	}

	}

	std::fprintf(stderr, "[PVZ-MOD] squash smashed: no squash packet in the seed bank\n");
}

void Board::ModFireBigCabbage(Plant* thePlant)
{

	if (thePlant == nullptr || thePlant->mDead)
	
	return;

	if (mSunMoney < ModConfig::CABBAGEPULT_BIG_COST)

	{
		std::fprintf(stderr, "[PVZ-MOD] big cabbage refused: not enough sun (%d < %d)\n",
		
	mSunMoney, ModConfig::CABBAGEPULT_BIG_COST);
	
	return;

	}

	mSunMoney -= ModConfig::CABBAGEPULT_BIG_COST;
	Projectile* aProjectile = AddProjectile(thePlant->mX + 40, thePlant->mY - 20, thePlant->mRenderOrder - 1,
		thePlant->mRow, ProjectileType::PROJECTILE_CABBAGE);

	if (aProjectile != nullptr)

	{
	
	aProjectile->mDamageRangeFlags = thePlant->GetDamageRangeFlags();
	
	aProjectile->mModDamageOverride = ModConfig::CABBAGEPULT_BIG_DAMAGE;

	}

	mApp->PlayFoley(FoleyType::FOLEY_THROW);
	std::fprintf(stderr, "[PVZ-MOD] big cabbage thrown: -%d sun, damage %d (plant dies)\n",
		ModConfig::CABBAGEPULT_BIG_COST, ModConfig::CABBAGEPULT_BIG_DAMAGE);
	thePlant->Die();
}

Plant* Board::AddPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType)
{

	Plant* aPlant = NewPlant(theGridX, theGridY, theSeedType, theImitaterType);


	// [PVZ-MOD] 紫卡合并：把待继承的基底类型交给新植�?
	if (aPlant != nullptr && mModPendingMergeBase != SeedType::SEED_NONE)

	{
	
	aPlant->mModMergedBase = mModPendingMergeBase;
	
	aPlant->mModMerged = true;
	
	aPlant->InitModCobVisuals();
		std::fprintf(stderr, "[PVZ-MOD] merged plant: %d inherits base %d\n",
			(int)theSeedType, (int)mModPendingMergeBase);
	
	mModPendingMergeBase = SeedType::SEED_NONE;

	}


	// [PVZ-MOD] repeater planted on a peashooter -> precise shooter (damages body through helmets)

	if (theSeedType == SeedType::SEED_REPEATER && ModConfig::REPEATER_PRECISE > 0 && aPlant != nullptr)

	{
	
	for (Plant* aOther : mPlants)
	
	{
		
	if (aOther == aPlant || aOther->mDead)
				continue;
		
	if (aOther->mPlantCol != theGridX || aOther->mRow != theGridY)
				continue;
		
	if (aOther->mSeedType == SeedType::SEED_PEASHOOTER)
		
	{
			
	aPlant->mModStackedOnPeashooter = true;
		
	}
			else if (aOther->mSeedType == SeedType::SEED_THREEPEATER)
		
	{
			
	aPlant->mModStackedOnThreepeater = true;
		
	}
	
	}

	}


	// [PVZ-MOD] sun-shroom planted on top of another plant? (it will give sun and disappear)

	if (theSeedType == SeedType::SEED_SUNSHROOM && ModConfig::SUNSHROOM_OVERLAP > 0 && aPlant != nullptr)

	{
	
	for (Plant* aOther : mPlants)
	
	{
		
	if (aOther == aPlant || aOther->mDead)
				continue;
		
	if (aOther->mPlantCol == theGridX && aOther->mRow == theGridY && aOther->mSeedType != SeedType::SEED_FLOWERPOT)
		
	{
			
	aPlant->mModOverlapPlanted = true;
				break;
		
	}
	
	}

	}

	DoPlantingEffects(theGridX, theGridY, aPlant);

	mChallenge->PlantAdded(aPlant);


	int aSunPlantsCount = CountPlantByType(SeedType::SEED_SUNSHROOM) + CountPlantByType(SeedType::SEED_SUNFLOWER);

	if (aSunPlantsCount > mMaxSunPlants)

	{
	
	mMaxSunPlants = aSunPlantsCount;  //mMaxSunPlants = max(aSunPlantsCount, mMaxSunPlants);

	}


	if (theSeedType == SeedType::SEED_PEASHOOTER ||
		theSeedType == SeedType::SEED_SNOWPEA ||
		theSeedType == SeedType::SEED_REPEATER ||
		theSeedType == SeedType::SEED_THREEPEATER ||
		theSeedType == SeedType::SEED_SPLITPEA ||
		theSeedType == SeedType::SEED_GATLINGPEA)

	{
	
	mPeaShooterUsed = true;

	}

	if (theSeedType == SeedType::SEED_CABBAGEPULT ||
		theSeedType == SeedType::SEED_KERNELPULT ||
		theSeedType == SeedType::SEED_MELONPULT ||
		theSeedType == SeedType::SEED_WINTERMELON)

	{
	
	mCatapultPlantsUsed = true;

	}


	bool aIsFungi = Plant::IsFungus(theSeedType);

	if (!Plant::IsFlying(theSeedType) && !aIsFungi) {
	
	mMushroomAndCoffeeBeansOnly = false;

	}

	if (aIsFungi) {
	
	mMushroomsUsed = true;

	}


	return aPlant;
}

Plant* Board::GetPumpkinAt(int theGridX, int theGridY)
{

	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	if (aPlant->mPlantCol == theGridX && aPlant->mRow == theGridY && !aPlant->NotOnGround() && aPlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
	
	{
		
	return aPlant;
	
	}

	}

	return nullptr;
}

Plant* Board::GetFlowerPotAt(int theGridX, int theGridY)
{

	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	if (aPlant->mPlantCol == theGridX && aPlant->mRow == theGridY && !aPlant->NotOnGround() && aPlant->mSeedType == SeedType::SEED_FLOWERPOT)
	
	{
		
	return aPlant;
	
	}

	}

	return nullptr;
}

void Board::GetPlantsOnLawn(int theGridX, int theGridY, PlantsOnLawn* thePlantOnLawn)
{
	thePlantOnLawn->mUnderPlant = nullptr;
	thePlantOnLawn->mPumpkinPlant = nullptr;
	thePlantOnLawn->mFlyingPlant = nullptr;
	thePlantOnLawn->mNormalPlant = nullptr;


	if (theGridX < 0 || theGridX >= MAX_GRID_SIZE_X || theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y)
	
	return;


	if (mApp->IsWallnutBowlingLevel() && !mCutScene->IsInShovelTutorial())
	
	return;


	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	if (aPlant->mRow != theGridY)
	
	{
			continue;
	
	}
		SeedType aSeedType = aPlant->mSeedType;
	
	if (aSeedType == SeedType::SEED_IMITATER && aPlant->mImitaterType != SeedType::SEED_NONE)
	
	{
		
	aSeedType = aPlant->mImitaterType;
	
	}

	
	if (aSeedType == SeedType::SEED_COBCANNON && !aPlant->mModCobMortar)
	
	{
		
	if (aPlant->mPlantCol < theGridX - 1 || aPlant->mPlantCol > theGridX)
		
	{
				continue;
		
	}
	
	}
		else
	
	{
		
	if (aPlant->mPlantCol != theGridX)
		
	{
				continue;
		
	}
	
	}
	
	if (aPlant->NotOnGround())
	
	{
			continue;
	
	}

	
	if (Plant::IsFlying(aSeedType))
	
	{
			PVZP_ASSERT(!thePlantOnLawn->mFlyingPlant);
			thePlantOnLawn->mFlyingPlant = aPlant;
	
	}
		else if (aSeedType == SeedType::SEED_FLOWERPOT || (aSeedType == SeedType::SEED_LILYPAD && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN))
	
	{
			PVZP_ASSERT(!thePlantOnLawn->mUnderPlant);
			thePlantOnLawn->mUnderPlant = aPlant;
	
	}
		else if (aSeedType == SeedType::SEED_PUMPKINSHELL)
	
	{
			PVZP_ASSERT(!thePlantOnLawn->mPumpkinPlant);
			thePlantOnLawn->mPumpkinPlant = aPlant;
	
	}
		else
	
	{
			PVZP_ASSERT(!thePlantOnLawn->mNormalPlant);
			thePlantOnLawn->mNormalPlant = aPlant;
	
	}

	}
}

Plant* Board::GetTopPlantAt(int theGridX, int theGridY, PlantPriority thePriority)
{

	if (theGridX < 0 || theGridX >= MAX_GRID_SIZE_X || theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y)
	
	return nullptr;


	if (mApp->IsWallnutBowlingLevel() && !mCutScene->IsInShovelTutorial())
	
	return nullptr;


	PlantsOnLawn aPlantOnLawn;
	GetPlantsOnLawn(theGridX, theGridY, &aPlantOnLawn);

	switch (thePriority)

	{
	case PlantPriority::TOPPLANT_EATING_ORDER:
	
	if (aPlantOnLawn.mPumpkinPlant)						
	return aPlantOnLawn.mPumpkinPlant;
		else if (aPlantOnLawn.mNormalPlant)					
	return aPlantOnLawn.mNormalPlant;
		else												
	return aPlantOnLawn.mUnderPlant;
	case PlantPriority::TOPPLANT_DIGGING_ORDER:
	
	if (aPlantOnLawn.mNormalPlant)						
	return aPlantOnLawn.mNormalPlant;
		else												
	return aPlantOnLawn.mUnderPlant;
	case PlantPriority::TOPPLANT_BUNGEE_ORDER:
	case PlantPriority::TOPPLANT_CATAPULT_ORDER:
	case PlantPriority::TOPPLANT_ANY:
	
	if (aPlantOnLawn.mFlyingPlant)						
	return aPlantOnLawn.mFlyingPlant;
		else if (aPlantOnLawn.mNormalPlant)					
	return aPlantOnLawn.mNormalPlant;
		else if (aPlantOnLawn.mPumpkinPlant)				
	return aPlantOnLawn.mPumpkinPlant;
		else												
	return aPlantOnLawn.mUnderPlant;
	case PlantPriority::TOPPLANT_ZEN_TOOL_ORDER:
	
	if (aPlantOnLawn.mFlyingPlant)						
	return aPlantOnLawn.mFlyingPlant;
		else if (aPlantOnLawn.mPumpkinPlant)				
	return aPlantOnLawn.mPumpkinPlant;
		else if (aPlantOnLawn.mNormalPlant)					
	return aPlantOnLawn.mNormalPlant;
		else												
	return aPlantOnLawn.mUnderPlant;
	case PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION:		
	return aPlantOnLawn.mNormalPlant;
	case PlantPriority::TOPPLANT_ONLY_FLYING:				
	return aPlantOnLawn.mFlyingPlant;
	case PlantPriority::TOPPLANT_ONLY_PUMPKIN:				
	return aPlantOnLawn.mPumpkinPlant;
	case PlantPriority::TOPPLANT_ONLY_UNDER_PLANT:			
	return aPlantOnLawn.mUnderPlant;
	default:													PVZP_ASSERT(false);

	}
	unreachable();
}

int Board::CountSunFlowers()
{

	int aCount = 0;

	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	if (aPlant->MakesSun())
	
	{
		
	aCount++;
	
	}

	}

	return aCount;
}

int Board::CountPlantByType(SeedType theSeedType)
{

	int aCount = 0;

	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	if (aPlant->mSeedType == theSeedType)
	
	{
		
	aCount++;
	
	}

	}

	return aCount;
}

int Board::CountEmptyPotsOrLilies(SeedType theSeedType)
{

	int aCount = 0;

	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	if (aPlant->mSeedType == theSeedType && !GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION))
	
	{
		
	aCount++;
	
	}

	}

	return aCount;
}

bool Board::IsValidCobCannonSpotHelper(int theGridX, int theGridY)
{

	PlantsOnLawn aPlantOnLawn;
	GetPlantsOnLawn(theGridX, theGridY, &aPlantOnLawn);

	if (aPlantOnLawn.mPumpkinPlant)
	
	return false;


	if (aPlantOnLawn.mNormalPlant && aPlantOnLawn.mNormalPlant->mSeedType == SeedType::SEED_KERNELPULT)
	
	return true;


	return mApp->mEasyPlantingCheat && CanPlantAt(theGridX, theGridY, SeedType::SEED_KERNELPULT) == PlantingReason::PLANTING_OK;
}

bool Board::IsValidCobCannonSpot(int theGridX, int theGridY)
{

	if (!IsValidCobCannonSpotHelper(theGridX, theGridY) || !IsValidCobCannonSpotHelper(theGridX + 1, theGridY))
	
	return false;


	return !GetFlowerPotAt(theGridX, theGridY) == !GetFlowerPotAt(theGridX + 1, theGridY);
}

bool Board::HasValidCobCannonSpot()
{

	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	if (aPlant->mSeedType == SeedType::SEED_KERNELPULT && IsValidCobCannonSpot(aPlant->mPlantCol, aPlant->mRow))
	
	{
		
	return true;
	
	}

	}

	return false;
}

Projectile* Board::AddProjectile(int theX, int theY, int theRenderOrder, int theRow, ProjectileType theProjectileType)
{
	Projectile* aProjectile = mProjectiles.DataArrayAlloc();

	aProjectile->ProjectileInitialize(theX, theY, theRenderOrder, theRow, theProjectileType);

	return aProjectile;
}

// 改版：向日葵右键技�?—�?消耗阳光，向右发射一枚阳光弹�?
// 数值全部来�?ModConfig.h；不�?pak、不改界面�?
void Board::ModFireSunflowerSunShot(Plant* thePlant)
{

	if (thePlant == nullptr || thePlant->mDead)
	
	return;


	if (mSunMoney < ModConfig::SUNFLOWER_SUNSHOT_COST)

	{
		std::fprintf(stderr, "[PVZ-MOD] sunflower sun shot refused: not enough sun (%d < %d)\n",
		
	mSunMoney, ModConfig::SUNFLOWER_SUNSHOT_COST);
	
	return;

	}


	mSunMoney -= ModConfig::SUNFLOWER_SUNSHOT_COST;

	Projectile* aProjectile = AddProjectile(thePlant->mX + 40, thePlant->mY - 20,
		thePlant->mRenderOrder + 1, thePlant->mRow, ProjectileType::PROJECTILE_SUNSHOT);

	// 关键：伤害范围标记决定能否命中地面僵尸（0 = 谁都打不到，�?穿�?�?
	// 向日葵走 GetDamageRangeFlags 的默认分支，等价于普通豌豆的 DAMAGES_GROUND

	aProjectile->mDamageRangeFlags = thePlant->GetDamageRangeFlags();

	mApp->PlayFoley(FoleyType::FOLEY_THROW);

	std::fprintf(stderr, "[PVZ-MOD] sunflower fired sun shot: -%d sun (left %d), damage %d\n",
		ModConfig::SUNFLOWER_SUNSHOT_COST, mSunMoney, ModConfig::SUNFLOWER_SUNSHOT_DAMAGE);
}

bool Board::CanZombieSpawnOnLevel(ZombieType theZombieType, int theLevel)
{
	if (theLevel == 60 && theZombieType == ZombieType::ZOMBIE_BOSS)
		return false;

	const ZombieDefinition& aZombieDef = GetZombieDefinition(theZombieType);

	if (theZombieType == ZombieType::ZOMBIE_YETI)

	{
	
	return gLawnApp->CanSpawnYetis();

	}


	// [PVZ-MOD] 6-5: ladder / digger / polevaulter + gatling head
	if (theLevel == 55 && (theZombieType == ZombieType::ZOMBIE_LADDER || theZombieType == ZombieType::ZOMBIE_DIGGER || theZombieType == ZombieType::ZOMBIE_POLEVAULTER || theZombieType == ZombieType::ZOMBIE_NEWSPAPER))
	{
		return true;
	}
	// [PVZ-MOD] 6-6: gargantuar in normal pool
	if (theLevel == 56 && (theZombieType == ZombieType::ZOMBIE_GARGANTUAR || theZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR))
	{
		return true;
	}
	// [PVZ-MOD] 6-7: dancer + gatling-head zombies in normal pool
	if (theLevel == 57 && (theZombieType == ZombieType::ZOMBIE_DANCER || theZombieType == ZombieType::ZOMBIE_GATLING_HEAD))
	{
		return true;
	}
	// [PVZ-MOD] 6-8: dancer zombie
	if (theLevel == 58 && theZombieType == ZombieType::ZOMBIE_DANCER)
	{
		return true;
	}
	// [PVZ-MOD] 6-9: gatling-newspaper / zamboni / red-eye gargantuar
	if ((theLevel == 59 || theLevel == 60) && (theZombieType == ZombieType::ZOMBIE_NEWSPAPER || theZombieType == ZombieType::ZOMBIE_DOOR || theZombieType == ZombieType::ZOMBIE_ZAMBONI || theZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR || theZombieType == ZombieType::ZOMBIE_DANCER || theZombieType == ZombieType::ZOMBIE_FOOTBALL))
	{
		return true;
	}
	// [PVZ-MOD] 6-10 survival round 1: yeti / bobsled team / balloon
	if (theLevel == 60 && (theZombieType == ZombieType::ZOMBIE_YETI || theZombieType == ZombieType::ZOMBIE_BOBSLED || theZombieType == ZombieType::ZOMBIE_BALLOON || theZombieType == ZombieType::ZOMBIE_DIGGER || theZombieType == ZombieType::ZOMBIE_NEWSPAPER))
	{
		return true;
	}
	// [PVZ-MOD] 6-1: add bucket / screen-door / gatling-pea zombies
	if (theLevel == 51 && (theZombieType == ZombieType::ZOMBIE_PAIL || theZombieType == ZombieType::ZOMBIE_DOOR || theZombieType == ZombieType::ZOMBIE_GATLING_HEAD))
	{
		return true;
	}
	// [PVZ-MOD] 6-2: newspaper zombie with gatling head + zamboni
	if (theLevel == 52 && theZombieType == ZombieType::ZOMBIE_ZAMBONI)
	{
		return true;
	}
	// [PVZ-MOD] 6-4: gargantuar + catapult
	if (theLevel == 54 && (theZombieType == ZombieType::ZOMBIE_GARGANTUAR || theZombieType == ZombieType::ZOMBIE_CATAPULT))
	{
		return true;
	}

	if (theLevel < aZombieDef.mStartingLevel || aZombieDef.mPickWeight == 0)

	{
	
	return false;

	}

	PVZP_ASSERT(gZombieAllowedLevels[theZombieType].mZombieType == theZombieType);

	int aAllowedLevel = theLevel;
	if (aAllowedLevel > 5 * LEVELS_PER_AREA)
	{
		aAllowedLevel -= LEVELS_PER_AREA;
	}
	return gZombieAllowedLevels[theZombieType].mAllowedOnLevel[std::clamp(aAllowedLevel - 1, 0, NUM_LEVELS - 1)];
}

ZombieType Board::GetIntroducedZombieType()
{

	if (!mApp->IsAdventureMode() || mLevel == 1)

	{
	
	return ZombieType::ZOMBIE_INVALID;

	}


	for (ZombieType aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType = static_cast<ZombieType>(static_cast<int>(aZombieType) + 1))

	{
	
	const ZombieDefinition& aZombieDef = GetZombieDefinition(aZombieType);
	
	if ((aZombieType != ZombieType::ZOMBIE_YETI || mApp->CanSpawnYetis()) && aZombieDef.mStartingLevel == mLevel)
	
	{
		
	return aZombieType;
	
	}

	}

	return ZombieType::ZOMBIE_INVALID;
}

ZombieType Board::PickGraveRisingZombieType()
{
	PvzpWeightedArray aZombieWeightArray[ZombieType::NUM_ZOMBIE_TYPES];

	int aCount = 2;

	aZombieWeightArray[0].mItem = ZombieType::ZOMBIE_NORMAL;

	aZombieWeightArray[0].mWeight = GetZombieDefinition(ZombieType::ZOMBIE_NORMAL).mPickWeight;

	aZombieWeightArray[1].mItem = ZombieType::ZOMBIE_TRAFFIC_CONE;

	aZombieWeightArray[1].mWeight = GetZombieDefinition(ZombieType::ZOMBIE_TRAFFIC_CONE).mPickWeight;

	if (!StageHasGraveStones())

	{
	
	aZombieWeightArray[2].mItem = ZombieType::ZOMBIE_PAIL;
	
	aZombieWeightArray[2].mWeight = GetZombieDefinition(ZombieType::ZOMBIE_PAIL).mPickWeight;
	
	aCount++;

	}


	for (int i = 0; i < aCount; i++)

	{
	
	ZombieType aZombieType = static_cast<ZombieType>(aZombieWeightArray[i].mItem);
	
	const ZombieDefinition& aZombieDef = GetZombieDefinition(aZombieType);
	
	if ((mApp->IsFirstTimeAdventureMode() && mLevel < aZombieDef.mStartingLevel) || (!mZombieAllowed[aZombieType] && aZombieType != ZombieType::ZOMBIE_NORMAL))
	
	{
		
	aZombieWeightArray[i].mWeight = 0;
	
	}

	}


	return (ZombieType)PvzpPickFromWeightedArray(aZombieWeightArray, aCount);
}

ZombieType Board::PickZombieType(int theZombiePoints, int theWaveIndex, ZombiePicker* theZombiePicker)
{

	int aPickCount = 0;
	PvzpWeightedArray aZombieWeightArray[ZombieType::NUM_ZOMBIE_TYPES];

	for (int aZombieType = ZombieType::ZOMBIE_NORMAL; aZombieType < ZombieType::NUM_ZOMBIE_TYPES; aZombieType++)

	{
	
	if (!mZombieAllowed[aZombieType])
			continue;

	
	const ZombieDefinition& aZombieDef = GetZombieDefinition((ZombieType)aZombieType);

	
	// Exclude zombie types that fail the spawn restrictions or exceed the remaining points
		GameMode aGameMode = mApp->mGameMode;
	
	// In endless mode bungee zombies only appear in flag waves
	
	if (aZombieType == ZombieType::ZOMBIE_BUNGEE && mApp->IsSurvivalEndless(aGameMode))
	
	{
		
	if (!IsFlagWave(theWaveIndex))
		
	{
				continue;
		
	}
	
	}
		else if (aGameMode != GameMode::GAMEMODE_CHALLENGE_POGO_PARTY && aGameMode != GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA && aGameMode != GameMode::GAMEMODE_CHALLENGE_AIR_RAID)
	
	{
		
	int aFirstAllowedWave = aZombieDef.mFirstAllowedWave;
		
	// Endless mode gradually moves the first allowed wave earlier
		
	if (mApp->IsSurvivalEndless(aGameMode))
		
	{
			
	int aFlags = GetSurvivalFlagsCompleted();
			
	int aAllowedWave = aFirstAllowedWave - PvzpAnimateCurve(18, 50, aFlags, 0, 15, PvzpCurves::CURVE_LINEAR);
			
	aFirstAllowedWave = std::max(aAllowedWave, 1);
		
	}
		
	if (theWaveIndex + 1 < aFirstAllowedWave || theZombiePoints < aZombieDef.mZombieValue)
		
	{
				continue;
		
	}
	
	}

	
	// Survival mode recomputes pick weights from the completed flag count
	
	int aPickWeight = aZombieDef.mPickWeight;
	
	if (mApp->IsSurvivalMode())
	
	{
		
	int aFlags = GetSurvivalFlagsCompleted();
		
	// Per-wave spawn cap for Gargantuar and Zomboni
		
	if (aZombieType == ZombieType::ZOMBIE_GARGANTUAR || aZombieType == ZombieType::ZOMBIE_ZAMBONI)
		
	{
			
	if (theZombiePicker->mZombieTypeCount[aZombieType] >= PvzpAnimateCurve(10, 50, aFlags, 2, 50, PvzpCurves::CURVE_LINEAR))
			
	{
					continue;
			
	}
		
	}
		
	// Redeye caps: per flag wave, and total across non-flag waves
			else if (aZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
		
	{
			
	if (IsFlagWave(theWaveIndex))
			
	{
				
	if (theZombiePicker->mZombieTypeCount[aZombieType] >= PvzpAnimateCurve(14, 100, aFlags, 1, 50, PvzpCurves::CURVE_LINEAR))
				
	{
						continue;
				
	}
			
	}
				else
			
	{
				
	if (theZombiePicker->mAllWavesZombieTypeCount[aZombieType] >= PvzpAnimateCurve(10, 110, aFlags, 1, 50, PvzpCurves::CURVE_LINEAR))
				
	{
						continue;
				
	}
				
	aPickWeight = 1000;
			
	}
		
	}
		
	// Weight decay for normal and conehead zombies
			else if (aZombieType == ZombieType::ZOMBIE_NORMAL)
		
	{
			
	aPickWeight = PvzpAnimateCurve(10, 50, aFlags, aPickWeight, aPickWeight / 10, PvzpCurves::CURVE_LINEAR);
		
	}
			else if (aZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE)
		
	{
			
	aPickWeight = PvzpAnimateCurve(10, 50, aFlags, aPickWeight, aPickWeight / 4, PvzpCurves::CURVE_LINEAR);
		
	}
	
	}
	
	aZombieWeightArray[aPickCount].mItem = aZombieType;
	
	aZombieWeightArray[aPickCount].mWeight = aPickWeight;
	
	aPickCount++;

	}


	return (ZombieType)PvzpPickFromWeightedArray(aZombieWeightArray, aPickCount);
}

bool Board::IsZombieTypePoolOnly(ZombieType theZombieType)
{

	return (theZombieType == ZombieType::ZOMBIE_SNORKEL || theZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER);
}

bool Board::RowCanHaveZombieType(int theRow, ZombieType theZombieType)
{

	if (!RowCanHaveZombies(theRow))

	{
	
	return false;

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED && mPlantRow[theRow] == PlantRowType::PLANTROW_DIRT && mCurrentWave < 5)

	{
	
	return false;

	}

	if (mPlantRow[theRow] == PlantRowType::PLANTROW_POOL && !Zombie::ZombieTypeCanGoInPool(theZombieType) && theZombieType != ZombieType::ZOMBIE_BALLOON)

	{
	
	return false;

	}

	if (mPlantRow[theRow] == PlantRowType::PLANTROW_HIGH_GROUND && !Zombie::ZombieTypeCanGoOnHighGround(theZombieType))

	{
	
	return false;

	}


	int aCurrentWave = mCurrentWave;

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)

	{
	
	aCurrentWave += mChallenge->mSurvivalStage * GetNumWavesPerSurvivalStage();

	}

	if (mPlantRow[theRow] == PlantRowType::PLANTROW_POOL)

	{
	
	if (aCurrentWave < 5 && !IsZombieTypePoolOnly(theZombieType))
	
	{
		
	return false;
	
	}

	}
	else if (IsZombieTypePoolOnly(theZombieType))

	{
	
	return false;

	}

	if (theZombieType == ZOMBIE_BOBSLED && !mIceTimer[theRow])

	{
	
	return false;

	}

	if (theRow == 0 && !mApp->IsSurvivalMode())

	{
	
	if (theZombieType == ZombieType::ZOMBIE_GARGANTUAR || theZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
	
	{
		
	return false;
	
	}

	}

	if (theZombieType != ZombieType::ZOMBIE_DANCER || StageHasPool())

	{
	
	return true;

	}

	// Outside pool levels, dancer zombies need rows on both sides to summon backup dancers

	return RowCanHaveZombies(theRow - 1) && RowCanHaveZombies(theRow + 1);
}

int Board::PickRowForNewZombie(ZombieType theZombieType)
{

	// A rake that is attracting a zombie pulls the new zombie into its row
	GridItem* aRake = GetRake();

	if (aRake && aRake->mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_ATTRACTING && RowCanHaveZombieType(aRake->mGridY, theZombieType))

	{
	
	aRake->mGridItemState = GridItemState::GRIDITEM_STATE_RAKE_WAITING;
		PvzpUpdateSmoothArrayPick(mRowPickingArray, MAX_GRID_SIZE_Y, aRake->mGridY);
	
	return aRake->mGridY;

	}


	for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)

	{
	
	if (!RowCanHaveZombieType(aRow, theZombieType))
	
	{
		
	mRowPickingArray[aRow].mWeight = 0;
	
	}
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT)
	
	{
		
	mRowPickingArray[aRow].mWeight = mChallenge->PortalCombatRowSpawnWeight(aRow);
	
	}
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL && mCurrentWave <= 3 && aRow == 5)
	
	{
		
	mRowPickingArray[aRow].mWeight = 0;
	
	}
	
	// lawn mower loss protection
		else
	
	{
		
	int aWavesMowered = mCurrentWave - mWaveRowGotLawnMowered[aRow];
		
	if (mApp->IsContinuousChallenge() && mCurrentWave == mNumWaves - 1)
		
	{
			
	aWavesMowered = 100;
		
	}

		
	if (aWavesMowered <= 1)
		
	{
			
	mRowPickingArray[aRow].mWeight = 0.01f;
		
	}
			else if (aWavesMowered <= 2)
		
	{
			
	mRowPickingArray[aRow].mWeight = 0.5f;
		
	}
			else
		
	{
			
	mRowPickingArray[aRow].mWeight = 1.0f;
		
	}
	
	}

	}

	return PvzpPickFromSmoothArray(mRowPickingArray, MAX_GRID_SIZE_Y);
}

bool Board::CanAddBobSled()
{

	for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)

	{
	
	if (mIceTimer[aRow] > 0 && mIceMinX[aRow] < 700)
	
	{
		
	return true;
	
	}

	}

	return false;
}

Zombie* Board::AddZombieInRow(ZombieType theZombieType, int theRow, int theFromWave)
{
	if (mLevel == 55 && theZombieType != ZombieType::ZOMBIE_LADDER && theZombieType != ZombieType::ZOMBIE_DIGGER && theZombieType != ZombieType::ZOMBIE_POLEVAULTER && theZombieType != ZombieType::ZOMBIE_NEWSPAPER)
	{
		static const ZombieType aAllowed[4] = { ZombieType::ZOMBIE_LADDER, ZombieType::ZOMBIE_DIGGER, ZombieType::ZOMBIE_POLEVAULTER, ZombieType::ZOMBIE_NEWSPAPER };
		theZombieType = aAllowed[Rand(4)];
	}

	if (mZombies.mSize >= mZombies.mMaxSize - 1)

	{
		PvzpLogLn("Too many zombies!!");
	
	return nullptr;

	}


	if (theZombieType == ZombieType::ZOMBIE_YETI) {
	
	if (mApp->IsAdventureMode() && mLevel == 40 && theFromWave >= 0)
			ReportAchievement::GiveAchievement(mApp, Zombologist, true);

	}


	bool aVariant = !Rand(5);

	Zombie* aZombie = mZombies.DataArrayAlloc();

	aZombie->ZombieInitialize(theRow, theZombieType, aVariant, nullptr, theFromWave);
	// [PVZ-MOD] 6-3: black football zombie (board level is reliable here)
	if (aZombie != nullptr && (mLevel == 53 || mLevel == 59) && theZombieType == ZombieType::ZOMBIE_FOOTBALL)
	{
		aZombie->mModBlackFootball = true;
	}

	if (theZombieType == ZombieType::ZOMBIE_BOBSLED && aZombie->IsOnBoard())

	{
	
	for (int _i = 0; _i < 3; _i++)
	
	{
		
	mZombies.DataArrayAlloc()->ZombieInitialize(theRow, ZombieType::ZOMBIE_BOBSLED, false, aZombie, theFromWave);
	
	}

	}

	return aZombie;
}

Zombie* Board::AddZombie(ZombieType theZombieType, int theFromWave)
{

	return AddZombieInRow(theZombieType, PickRowForNewZombie(theZombieType), theFromWave);
}

void Board::RemoveAllZombies()
{

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (!aZombie->IsDeadOrDying())
	
	{
		
	aZombie->DieNoLoot();
	
	}

	}
}

void Board::RemoveZombiesForRepick()
{

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (!aZombie->IsDeadOrDying() && aZombie->mMindControlled && aZombie->mPosX > 720)
	
	{
		
	aZombie->DieNoLoot();
	
	}

	}
}

void Board::RemoveCutsceneZombies()
{

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (aZombie->mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
	
	{
		
	aZombie->DieNoLoot();
	
	}

	}
}

bool Board::IsIceAt(int theGridX, int theGridY)
{
	PVZP_ASSERT(theGridY >= 0 && theGridY < MAX_GRID_SIZE_Y);

	if (mIceTimer[theGridY] == 0 || mIceMinX[theGridY] > 750)
	
	return false;


	return theGridX >= PixelToGridXKeepOnBoard(mIceMinX[theGridY] + 12, 0);
}

PlantingReason Board::CanPlantAt(int theGridX, int theGridY, SeedType theSeedType)
{

	if (theGridX < 0 || theGridX >= MAX_GRID_SIZE_X || theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y)

	{
	
	return PlantingReason::PLANTING_NOT_HERE;

	}


	PlantingReason aReason = mChallenge->CanPlantAt(theGridX, theGridY, theSeedType);

	if (aReason != PlantingReason::PLANTING_OK || Challenge::IsZombieSeedType(theSeedType))

	{
	
	return aReason;

	}


	// [PVZ-MOD] sun-shroom may be planted on top of an existing plant (it gives sun and disappears)

	if (theSeedType == SeedType::SEED_SUNSHROOM && ModConfig::SUNSHROOM_OVERLAP > 0)

	{
	
	PlantsOnLawn aOverlapPlants;
		GetPlantsOnLawn(theGridX, theGridY, &aOverlapPlants);
	
	if (aOverlapPlants.mNormalPlant != nullptr)
	
	{
		
	return PlantingReason::PLANTING_OK;
	
	}

	}


	if ((theSeedType == SeedType::SEED_IMITATER ||
		(mCursorObject != nullptr && mCursorObject->mType == SeedType::SEED_IMITATER)) &&
		ModConfig::IMITATER_COPY > 0)
	{
		PlantsOnLawn aImitaterPlants;
		GetPlantsOnLawn(theGridX, theGridY, &aImitaterPlants);
		if (aImitaterPlants.mNormalPlant == nullptr ||
			aImitaterPlants.mNormalPlant->mSeedType == SeedType::SEED_FLOWERPOT ||
			aImitaterPlants.mNormalPlant->mSeedType != SeedType::SEED_IMITATER)
		{
			return PlantingReason::PLANTING_OK;
		}
	}

	PlantsOnLawn aPlantOnLawn;
	GetPlantsOnLawn(theGridX, theGridY, &aPlantOnLawn);

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	if (aPlantOnLawn.mUnderPlant || aPlantOnLawn.mPumpkinPlant || aPlantOnLawn.mFlyingPlant || aPlantOnLawn.mNormalPlant)
	
	{
		
	return PlantingReason::PLANTING_NOT_HERE;
	
	}
	
	if (mApp->mZenGarden->mGardenType == GARDEN_AQUARIUM && !Plant::IsAquatic(theSeedType))
	
	{
		
	return PlantingReason::PLANTING_NOT_ON_WATER;
	
	}

	
	return PlantingReason::PLANTING_OK;

	}


	bool aHasGrave = GetGraveStoneAt(theGridX, theGridY);

	if (theSeedType == SeedType::SEED_GRAVEBUSTER)

	{
	
	if (aPlantOnLawn.mNormalPlant)
	
	{
		
	return PlantingReason::PLANTING_NOT_HERE;
	
	}

	
	return aHasGrave ? PlantingReason::PLANTING_OK : PlantingReason::PLANTING_ONLY_ON_GRAVES;

	}

	if (theSeedType == SeedType::SEED_INSTANT_COFFEE)

	{
	
	if (aPlantOnLawn.mFlyingPlant)
	
	{
		
	return PlantingReason::PLANTING_NOT_HERE;
	
	}

	
	if (!aPlantOnLawn.mNormalPlant || !aPlantOnLawn.mNormalPlant->mIsAsleep || aPlantOnLawn.mNormalPlant->mWakeUpCounter > 0 ||
		
	aPlantOnLawn.mNormalPlant->mOnBungeeState == PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
	
	{
		
	return PlantingReason::PLANTING_NEEDS_SLEEPING;
	
	}

	
	return PlantingReason::PLANTING_OK;

	}

	if (aHasGrave)

	{
	
	return Plant::IsFlying(theSeedType) ? PlantingReason::PLANTING_OK : PlantingReason::PLANTING_NOT_ON_GRAVE;

	}


	Plant* aUnderPlant = aPlantOnLawn.mUnderPlant;

	bool aHasLilypad, aHasFlowerPot;

	if (!aUnderPlant || aUnderPlant->mOnBungeeState == PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)

	{
	
	aHasLilypad = false;
	
	aHasFlowerPot = false;

	}
	else

	{
	
	aHasLilypad = aUnderPlant->mSeedType == SeedType::SEED_LILYPAD;
	
	aHasFlowerPot = aUnderPlant->mSeedType == SeedType::SEED_FLOWERPOT;

	}

	if (GetCraterAt(theGridX, theGridY))

	{
	
	return PlantingReason::PLANTING_NOT_ON_CRATER;

	}

	if (GetScaryPotAt(theGridX, theGridY) || IsIceAt(theGridX, theGridY))

	{
	
	return PlantingReason::PLANTING_NOT_HERE;

	}
	GridSquareType aGridSquare = mGridSquareType[theGridX][theGridY];

	if (aGridSquare == GridSquareType::GRIDSQUARE_DIRT || aGridSquare == GridSquareType::GRIDSQUARE_NONE)

	{
	
	return PlantingReason::PLANTING_NOT_HERE;

	}

	Plant* aNormalPlant = aPlantOnLawn.mNormalPlant;

	if (theSeedType == SeedType::SEED_LILYPAD || theSeedType == SeedType::SEED_TANGLEKELP || theSeedType == SeedType::SEED_SEASHROOM)

	{
	
	if (!IsPoolSquare(theGridX, theGridY))
	
	{
		
	return PlantingReason::PLANTING_ONLY_IN_POOL;
	
	}

	
	return (aNormalPlant || aUnderPlant) ? PlantingReason::PLANTING_NOT_HERE : PlantingReason::PLANTING_OK;

	}

	if (Plant::IsFlying(theSeedType))

	{
	
	return aPlantOnLawn.mFlyingPlant ? PlantingReason::PLANTING_NOT_HERE : PlantingReason::PLANTING_OK;

	}

	if (theSeedType == SeedType::SEED_SPIKEWEED || theSeedType == SeedType::SEED_SPIKEROCK)

	{
	
	if (aGridSquare == GridSquareType::GRIDSQUARE_POOL || StageHasRoof() || aUnderPlant)
	
	{
		
	return PlantingReason::PLANTING_NEEDS_GROUND;
	
	}

	}

	// non-aquatic plants need a lily pad on water, but a pumpkin shell may go on a cattail

	Plant* aPumpkinPlant = aPlantOnLawn.mPumpkinPlant;

	if (aGridSquare == GridSquareType::GRIDSQUARE_POOL && !aHasLilypad && theSeedType != SeedType::SEED_CATTAIL)

	{
	
	if (!aNormalPlant || aNormalPlant->mSeedType != SeedType::SEED_CATTAIL || theSeedType != SeedType::SEED_PUMPKINSHELL)
	
	{
		
	return PlantingReason::PLANTING_NOT_ON_WATER;
	
	}

	}

	if (theSeedType == SeedType::SEED_FLOWERPOT)

	{
	
	return (aNormalPlant || aUnderPlant || aPumpkinPlant) ? PlantingReason::PLANTING_NOT_HERE : PlantingReason::PLANTING_OK;

	}

	// [PVZ-MOD] ash plants can be planted on the roof without a flower pot
	bool aAshPlant = theSeedType == SeedType::SEED_CHERRYBOMB ||
		theSeedType == SeedType::SEED_JALAPENO ||
		theSeedType == SeedType::SEED_DOOMSHROOM;
	if (StageHasRoof() && !aHasFlowerPot && !aAshPlant)

	{

	return PlantingReason::PLANTING_NEEDS_POT;

	}

	bool aAidPurchased = mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FIRSTAID] > 0;

	if (theSeedType == SeedType::SEED_PUMPKINSHELL)

	{
	
	if (aNormalPlant && aNormalPlant->mSeedType == SeedType::SEED_COBCANNON)
	
	{
		
	return PlantingReason::PLANTING_NOT_HERE;
	
	}
	
	if (!aPumpkinPlant)
	
	{
		
	return PlantingReason::PLANTING_OK;
	
	}
	
	// wall-nut first aid on a damaged pumpkin
	
	if (aAidPurchased && aPumpkinPlant->mPlantHealth < aPumpkinPlant->mPlantMaxHealth * 2 / 3 &&
		
	aPumpkinPlant->mSeedType == SeedType::SEED_PUMPKINSHELL && aPumpkinPlant->mOnBungeeState != PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
	
	{
		
	return PlantingReason::PLANTING_OK;
	
	}

	
	return PlantingReason::PLANTING_NOT_HERE;

	}

	if (aHasLilypad && theSeedType == SeedType::SEED_POTATOMINE)

	{
	
	return PlantingReason::PLANTING_ONLY_ON_GROUND;

	}


	if (aUnderPlant)

	{
	
	if (theSeedType == SeedType::SEED_CATTAIL)
	
	{
		// [PVZ-MOD] 猫尾草可以直接种在花盆上，不需要莲叶
		if (aUnderPlant->mSeedType == SeedType::SEED_FLOWERPOT && !aNormalPlant)
			return PlantingReason::PLANTING_OK;
		
	if (aNormalPlant)
		
	{
			
	return PlantingReason::PLANTING_NOT_HERE;
		
	}
		
	if (aUnderPlant->IsUpgradableTo(theSeedType) && aUnderPlant->mOnBungeeState != PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
		
	{
			
	return PlantingReason::PLANTING_OK;
		
	}
		
	if (Plant::IsUpgrade(theSeedType))
		
	{
			
	return PlantingReason::PLANTING_NEEDS_UPGRADE;
		
	}
	
	}
		else
	
	{
		
	if (aUnderPlant->mSeedType == SeedType::SEED_IMITATER)
		
	{
			
	return PlantingReason::PLANTING_NOT_HERE;
		
	}
	
	}

	}


	if (aNormalPlant)

	{
	
	if (aNormalPlant->IsUpgradableTo(theSeedType) && aNormalPlant->mOnBungeeState != PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
	
	{
		
	return PlantingReason::PLANTING_OK;
	
	}
	
	if (Plant::IsUpgrade(theSeedType))
	
	{
		
	return PlantingReason::PLANTING_NEEDS_UPGRADE;
	
	}

	
	// wall-nut first aid
	
	if ((theSeedType == SeedType::SEED_WALLNUT || theSeedType == SeedType::SEED_TALLNUT) && aAidPurchased)
	
	{
		
	if (aNormalPlant->mPlantHealth < aNormalPlant->mPlantMaxHealth * 2 / 3 &&
			
	aNormalPlant->mSeedType == theSeedType && aNormalPlant->mOnBungeeState != PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
		
	{
			
	return PlantingReason::PLANTING_OK;
		
	}
	
	}

	
	return PlantingReason::PLANTING_NOT_HERE;

	}


	// the easy planting cheat skips the upgrade requirement

	// [PVZ-MOD] 紫卡可以不需要基底直接种植（PURPLE_CARD_FREE_PLANT�?
	bool aPurpleFree = (ModConfig::PURPLE_CARD_FREE_PLANT > 0) && Plant::IsUpgrade(theSeedType);

	if (!mApp->mEasyPlantingCheat && Plant::IsUpgrade(theSeedType))

	{
	
	if (!aPurpleFree)
		
	return PlantingReason::PLANTING_NEEDS_UPGRADE;

	}

	if (theSeedType == SeedType::SEED_COBCANNON)
	{
		bool aMortarCard = mCursorObject != nullptr && mCursorObject->mModCardKind == 10;
		// [PVZ-MOD] 双格加农炮必须有两格；单格迫击炮只占本格
		if (!aMortarCard && theGridX + 1 >= MAX_GRID_SIZE_X)
			return PlantingReason::PLANTING_NOT_HERE;
		if (!IsValidCobCannonSpot(theGridX, theGridY) && !aPurpleFree)
			return PlantingReason::PLANTING_NEEDS_UPGRADE;
	}
	// [PVZ-MOD] 猫尾草不再必须种在泳池/莲叶上，草坪与花盆也可直接种

	return PlantingReason::PLANTING_OK;
}

void Board::UpdateCursor(const HitResult* theHitResult)
{

	int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;

	int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;

	bool aShowFinger = false;

	bool aShowDrag = false;

	bool aHideCursor = false;


	if (mApp->mSeedChooserScreen && mApp->mSeedChooserScreen->Contains(aMouseX + mX, aMouseY + mY))
	
	return;


	if (mApp->GetDialogCount() > 0)
	
	return;


	if (mPaused || mBoardFadeOutCounter >= 0 || mTimeStopCounter > 0 || mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)

	{
	
	mApp->SetCursor(Sexy::CURSOR_POINTER);
	
	return;

	}

	HitResult aLocalHitResult;

	if (theHitResult == nullptr)

	{
		MouseHitTest(aMouseX, aMouseY, &aLocalHitResult);
		theHitResult = &aLocalHitResult;

	}
	switch (theHitResult->mObjectType)

	{
	case GameObjectType::OBJECT_TYPE_MENU_BUTTON:
	case GameObjectType::OBJECT_TYPE_STORE_BUTTON:
	case GameObjectType::OBJECT_TYPE_SHOVEL:
	case GameObjectType::OBJECT_TYPE_WATERING_CAN:
	case GameObjectType::OBJECT_TYPE_FERTILIZER:
	case GameObjectType::OBJECT_TYPE_BUG_SPRAY:
	case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
	case GameObjectType::OBJECT_TYPE_CHOCOLATE:
	case GameObjectType::OBJECT_TYPE_GLOVE:
	case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
	case GameObjectType::OBJECT_TYPE_NEXT_GARDEN:
	case GameObjectType::OBJECT_TYPE_WHEELBARROW:
	case GameObjectType::OBJECT_TYPE_SLOT_MACHINE_HANDLE:
	case GameObjectType::OBJECT_TYPE_TREE_FOOD:
	case GameObjectType::OBJECT_TYPE_STINKY:
	case GameObjectType::OBJECT_TYPE_TREE_OF_WISDOM:
	case GameObjectType::OBJECT_TYPE_COIN:
	case GameObjectType::OBJECT_TYPE_PROJECTILE:
	
	aShowFinger = true;
		break;

	case GameObjectType::OBJECT_TYPE_SEEDPACKET:
	
	aShowFinger = ((SeedPacket*)theHitResult->mObject)->CanPickUp();
		break;

	case GameObjectType::OBJECT_TYPE_SCARY_POT:
	
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL)
	
	{
		
	aShowFinger = true;
	
	}
		else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER)
	
	{
		
	aHideCursor = true;
	
	}
		break;

	case GameObjectType::OBJECT_TYPE_PLANT:
	
	if ((mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST) && !HasLevelAwardDropped())
	
	{
		
	aShowFinger = true;
	
	}
	
	if (((Plant*)theHitResult->mObject)->mState == PlantState::STATE_COBCANNON_READY)
	
	{
		
	aShowFinger = true;
	
	}
		break;

	default:
	
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER)
	
	{
		
	aHideCursor = true;
	
	}
		break;

	}


	if (mChallenge->mBeghouledMouseCapture || aShowDrag)

	{
	
	mApp->SetCursor(Sexy::CURSOR_DRAGGING);

	}
	else if (aShowFinger)

	{
	
	mApp->SetCursor(Sexy::CURSOR_HAND);

	}
	else if (aHideCursor)

	{
	
	mApp->SetCursor(Sexy::CURSOR_NONE);

	}
	else

	{
	
	mApp->SetCursor(Sexy::CURSOR_POINTER);

	}
}

void Board::MouseMove(int x, int y)
{
	Widget::MouseMove(x, y);

	mChallenge->MouseMove(x, y);
}

void Board::MouseDrag(int x, int y)
{
	Widget::MouseDrag(x, y);

	mChallenge->MouseMove(x, y);
}

Zombie* Board::ZombieHitTest(int theMouseX, int theMouseY)
{

	Zombie* aRecord = nullptr;

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead || aZombie->IsDeadOrDying())
			continue;

	
	// ignore zombotany zombies shown during the level intro
	
	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && Zombie::IsZombotany(aZombie->mZombieType))
			continue;

	
	if (aZombie->GetZombieRect().Contains(theMouseX, theMouseY))
	
	{
		
	if (aRecord == nullptr || aZombie->mY > aRecord->mY)
		
	{
			
	aRecord = aZombie;
		
	}
	
	}

	}


	return aRecord;
}

bool Board::IsPlantInGoldWateringCanRange(int theMouseX, int theMouseY, Plant* thePlant)
{
	/*
	Rect aRect = Rect(theMouseX - 70, theMouseY - 80, 160, 160);

	if (GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER) == thePlant)

	{
	
	return aRect.Contains(thePlant->mX + 40, thePlant->mY + 40);

	}

	return false;
	*/


	int aMinX = theMouseX - 70;

	int aMaxX = theMouseX + 90;

	int aMinY = theMouseY - 80;

	int aMaxY = theMouseY + 80;


	if (GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER) == thePlant)

	{
	
	return thePlant->mX + 40 >= aMinX && thePlant->mX + 40 < aMaxX && thePlant->mY + 40 >= aMinY && thePlant->mY + 40 < aMaxY;

	}

	return false;
}

void Board::HighlightPlantsForMouse(int theMouseX, int theMouseY, const HitResult* theHitResult)
{

	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WATERING_CAN && mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_GOLD_WATERINGCAN])

	{
	
	for (Plant* aPlant : mPlants)
	
	{
		
	if (aPlant->mDead)
				continue;
		
	if (IsPlantInGoldWateringCanRange(theMouseX, theMouseY, aPlant))
		
	{
			
	aPlant->mHighlighted = true;
			
	Plant* aFlowerPot = GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
			
	if (aFlowerPot)
			
	{
				
	aFlowerPot->mHighlighted = true;
			
	}
		
	}
	
	}

	}
	else

	{
	
	Plant* aPlant = theHitResult->mObjectType == GameObjectType::OBJECT_TYPE_PLANT ? ToolHitTestHelper(theHitResult) : nullptr;
	
	if (aPlant)
	
	{
		
	aPlant->mHighlighted = true;
		
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
		
	{
			
	Plant* aFlowerPot = GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
			
	if (aFlowerPot)
			
	{
				
	aFlowerPot->mHighlighted = true;
			
	}
		
	}
	
	}

	}
}

void Board::UpdateMousePosition()
{
	SeedType aCursorSeedType = GetSeedTypeInCursor();

	int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;

	int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;
	HitResult aHitResult;
	MouseHitTest(aMouseX, aMouseY, &aHitResult);

	UpdateCursor(&aHitResult);
	UpdateToolTip(&aHitResult);

	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	aPlant->mHighlighted = false;

	}


	if (mApp->IsScaryPotterLevel())

	{
	
	for (GridItem* aGridItem : mGridItems)
	
	{
		
	if (aGridItem->mDead)
				continue;
		
	if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT)
		
	{
			
	aGridItem->mHighlighted = false;
		
	}
	
	}

	
	if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SCARY_POT)
	
	{
			GridItem* aScaryPot = (GridItem*)aHitResult.mObject;
		
	aScaryPot->mHighlighted = true;
		
	return;
	
	}

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
		GridItem* aStinky = mApp->mZenGarden->GetStinky();
	
	if (aStinky)
	
	{
		
	aStinky->mHighlighted = aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_STINKY;
	
	}

	}


	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_SHOVEL ||
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WATERING_CAN ||
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_FERTILIZER ||
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_BUG_SPRAY ||
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PHONOGRAPH ||
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE ||
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_GLOVE ||
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_MONEY_SIGN ||
		(mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEEELBARROW && !mApp->mZenGarden->GetPottedPlantInWheelbarrow()))

	{
		HighlightPlantsForMouse(aMouseX, aMouseY, &aHitResult);
	
	return;

	}


	// coffee bean and wall-nut first aid highlighting

	if (aCursorSeedType == SeedType::SEED_INSTANT_COFFEE)

	{
	
	int aGridX = PlantingPixelToGridX(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);
	
	int aGridY = PlantingPixelToGridY(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);

	
	Plant* aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
	
	if (aPlant && aPlant->mIsAsleep && CanPlantAt(aGridX, aGridY, SeedType::SEED_INSTANT_COFFEE) == PlantingReason::PLANTING_OK)
	
	{
		
	aPlant->mHighlighted = true;
	
	}

	}
	else if (aCursorSeedType == SeedType::SEED_WALLNUT || aCursorSeedType == SeedType::SEED_TALLNUT)

	{
	
	int aGridX = PlantingPixelToGridX(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);
	
	int aGridY = PlantingPixelToGridY(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);

	
	Plant* aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_PUMPKIN);
	
	if (aPlant && aPlant->mSeedType == aCursorSeedType && CanPlantAt(aGridX, aGridY, aCursorSeedType) == PlantingReason::PLANTING_OK)
	
	{
		
	aPlant->mHighlighted = true;
	
	}

	}
	else if (aCursorSeedType == SeedType::SEED_PUMPKINSHELL)

	{
	
	int aGridX = PlantingPixelToGridX(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);
	
	int aGridY = PlantingPixelToGridY(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, aCursorSeedType);

	
	Plant* aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
	
	if (aPlant && aPlant->mSeedType == SeedType::SEED_PUMPKINSHELL && CanPlantAt(aGridX, aGridY, SeedType::SEED_PUMPKINSHELL) == PlantingReason::PLANTING_OK)
	
	{
		
	aPlant->mHighlighted = true;
	
	}

	}
}

void Board::UpdateToolTip(const HitResult* theHitResult)
{

	if (!mApp->mWidgetManager->mMouseIn || !mApp->mActive || mTimeStopCounter > 0 || mApp->GetDialogCount() > 0 || mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)

	{
	
	mToolTip->mVisible = false;
	
	return;

	}


	int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;

	int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;


	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)

	{
	
	if (!mCutScene->mSeedChoosing)
	
	{
		
	mToolTip->mVisible = false;
		
	return;
	
	}

	
	if (mSeedBank->ContainsPoint(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY) ||
		
	mApp->mSeedChooserScreen->mAlmanacButton->IsMouseOver() ||
		
	mApp->mSeedChooserScreen->mStoreButton->IsMouseOver() ||
		
	mApp->mSeedChooserScreen->mImitaterButton->IsMouseOver())
	
	{
		
	mToolTip->mVisible = false;
		
	return;
	
	}

	
	Zombie* aZombie = ZombieHitTest(aMouseX, aMouseY);
	
	if (aZombie == nullptr || aZombie->mFromWave != Zombie::ZOMBIE_WAVE_CUTSCENE)
	
	{
		
	mToolTip->mVisible = false;
		
	return;
	
	}

		std::string aZombieName = std::format("[{}]", GetZombieDefinition(aZombie->mZombieType).mZombieName);
	
	mToolTip->SetTitle(aZombieName);
	
	if (mApp->CanShowAlmanac() && aZombie->mZombieType != ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
	
	{
		
	mToolTip->SetLabel("[CLICK_TO_VIEW]");
	
	}
		else
	
	{
		
	mToolTip->SetLabel("");
	
	}
	
	mToolTip->SetWarningText("");

		Rect aRect = aZombie->GetZombieRect();
	
	mToolTip->mX = aRect.mWidth / 2 + aRect.mX + 5;
	
	mToolTip->mY = aRect.mHeight + aRect.mY - 10;
	
	if (aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE)
	
	{
		
	mToolTip->mY = aZombie->mY;
	
	}

	
	mToolTip->mVisible = true;
	
	mToolTip->mCenter = true;

	
	mToolTip->mMinLeft = IMAGE_SEEDCHOOSER_BACKGROUND->GetWidth();
	
	if (mApp->mSeedChooserScreen->mAlmanacButton->mBtnNoDraw && mApp->mSeedChooserScreen->mStoreButton->mBtnNoDraw)
	
	{
		
	mToolTip->mMaxBottom = 600;
	
	}
		else
	
	{
		
	mToolTip->mMaxBottom = 570;
	
	}
	
	if (!mApp->mSeedChooserScreen->mImitaterButton->mBtnNoDraw)
	
	{
		
	mToolTip->CalculateSize();
		
	if (mX + mToolTip->mX - mToolTip->mWidth / 2 < 524)
		
	{
			
	mToolTip->mMaxBottom = 503;
		
	}
	
	}

	
	return;

	}


	if (!CanInteractWithBoardButtons())

	{
	
	mToolTip->mVisible = false;
	
	return;

	}


	mToolTip->mMinLeft = 0;

	mToolTip->mMaxBottom = BOARD_HEIGHT;

	mToolTip->SetTitle("");

	mToolTip->SetLabel("");

	mToolTip->SetWarningText("");

	mToolTip->mCenter = false;

	if (mChallenge->UpdateToolTip(aMouseX, aMouseY, theHitResult))

	{
	
	return;

	}

	HitResult aLocalHitResult;

	if (theHitResult == nullptr)

	{
		MouseHitTest(aMouseX, aMouseY, &aLocalHitResult);
		theHitResult = &aLocalHitResult;

	}

	switch (theHitResult->mObjectType)

	{
	case GameObjectType::OBJECT_TYPE_SHOVEL:

	{
	
	mToolTip->SetLabel("[SHOVEL_TOOLTIP]");
		Rect aShovelButtonRect = GetShovelButtonRect();
	
	mToolTip->mX = aShovelButtonRect.mX + 35;
	
	mToolTip->mY = aShovelButtonRect.mY + 72;
	
	mToolTip->mCenter = true;
	
	mToolTip->mVisible = true;
	
	return;

	}

	case GameObjectType::OBJECT_TYPE_NEXT_GARDEN:

	{
	
	mToolTip->SetLabel("[NEXT_GARDEN_TOOLTIP]");
		Rect aButtonRect = GetShovelButtonRect();
	
	mToolTip->mX = 599;
	
	mToolTip->mY = aButtonRect.mY + 52;
	
	mToolTip->mCenter = true;
	
	mToolTip->mVisible = true;
	
	return;

	}

	case GameObjectType::OBJECT_TYPE_WATERING_CAN:
	
	mToolTip->SetLabel("[WATERING_CAN_TOOLTIP]");
		break;
	case GameObjectType::OBJECT_TYPE_FERTILIZER:
	
	mToolTip->SetLabel("[FERTILIZER_TOOLTIP]");
		break;
	case GameObjectType::OBJECT_TYPE_BUG_SPRAY:
	
	mToolTip->SetLabel("[BUG_SPRAY_TOOLTIP]");
		break;
	case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
	
	mToolTip->SetLabel("[PHONOGRAPH_TOOLTIP]");
		break;
	case GameObjectType::OBJECT_TYPE_CHOCOLATE:
	
	mToolTip->SetLabel("[CHOCOLATE_TOOLTIP]");
		break;
	case GameObjectType::OBJECT_TYPE_GLOVE:
	
	mToolTip->SetLabel("[GLOVE_TOOLTIP]");
		break;
	case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
	
	mToolTip->SetLabel("[MONEY_SIGN_TOOLTIP]");
		break;
	case GameObjectType::OBJECT_TYPE_WHEELBARROW:
	
	mToolTip->SetLabel("[WHEELBARROW_TOOLTIP]");
		break;
	case GameObjectType::OBJECT_TYPE_TREE_FOOD:
	
	mToolTip->SetLabel("[TREE_FERTILIZER_TOOLTIP]");
		break;
	case GameObjectType::OBJECT_TYPE_SEEDPACKET:
		break;
	default:
	
	mToolTip->mVisible = false;
	
	return;

	}


	if (theHitResult->mObjectType != GameObjectType::OBJECT_TYPE_SEEDPACKET)

	{
		Rect aButtonRect = GetShovelButtonRect();
		GetZenButtonRect(theHitResult->mObjectType, aButtonRect);
		this->mToolTip->mX = aButtonRect.mX + 35;
		this->mToolTip->mY = aButtonRect.mY + 72;
		this->mToolTip->mCenter = true;
		this->mToolTip->mVisible = true;
	
	return;

	}


	SeedPacket* aSeedPacket = (SeedPacket*)theHitResult->mObject;
	SeedType aUseSeedType = aSeedPacket->mPacketType;

	if (aSeedPacket->mPacketType == SeedType::SEED_IMITATER && aSeedPacket->mImitaterType != SeedType::SEED_NONE)

	{
	
	aUseSeedType = aSeedPacket->mImitaterType;

	}


	if (gLawnApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || gLawnApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)

	{
	
	if (aUseSeedType == SeedType::SEED_REPEATER)
	
	{
		
	mToolTip->SetLabel("[BEGHOULED_REPEATER_UPGRADE_TOOLTIP]");
	
	}
		else if (aUseSeedType == SeedType::SEED_FUMESHROOM)
	
	{
		
	mToolTip->SetLabel("[BEGHOULED_FUMESHROOM_UPGRADE_TOOLTIP]");
	
	}
		else if (aUseSeedType == SeedType::SEED_TALLNUT)
	
	{
		
	mToolTip->SetLabel("[BEGHOULED_TALLNUT_UPGRADE_TOOLTIP]");
	
	}
		else if (aUseSeedType == SeedType::SEED_BEGHOULED_BUTTON_SHUFFLE)
	
	{
		
	mToolTip->SetLabel("[BEGHOULED_SHUFFLE_TOOLTIP]");
	
	}
		else if (aUseSeedType == SeedType::SEED_BEGHOULED_BUTTON_CRATER)
	
	{
		
	mToolTip->SetLabel("[BEGHOULED_CRATER_TOOLTIP]");
	
	}

	}
	else if (aUseSeedType == SeedType::SEED_SLOT_MACHINE_SUN)

	{
	
	mToolTip->SetLabel("[SLOT_MACHINE_SUN_TOOLTIP]");

	}
	else if (aUseSeedType == SeedType::SEED_SLOT_MACHINE_DIAMOND)

	{
	
	mToolTip->SetLabel("[SLOT_MACHINE_DIAMOND_TOOLTIP]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIQUARIUM_SNORKLE)

	{
	
	mToolTip->SetLabel("[ZOMBIQUARIUM_SNORKEL_TOOLTIP]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIQUARIUM_TROPHY)

	{
	
	mToolTip->SetLabel("[ZOMBIQUARIUM_TROPHY_TOOLTIP]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_NORMAL)

	{
	
	mToolTip->SetLabel("[ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_TRAFFIC_CONE)

	{
	
	mToolTip->SetLabel("[CONEHEAD_ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_POLEVAULTER)

	{
	
	mToolTip->SetLabel("[POLE_VAULTING_ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_PAIL)

	{
	
	mToolTip->SetLabel("[BUCKETHEAD_ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_LADDER)

	{
	
	mToolTip->SetLabel("[LADDER_ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_DIGGER)

	{
	
	mToolTip->SetLabel("[DIGGER_ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_BUNGEE)

	{
	
	mToolTip->SetLabel("[BUNGEE_ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_FOOTBALL)

	{
	
	mToolTip->SetLabel("[FOOTBALL_ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_BALLOON)

	{
	
	mToolTip->SetLabel("[BALLOON_ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_SCREEN_DOOR)

	{
	
	mToolTip->SetLabel("[SCREEN_DOOR_ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBONI)

	{
	
	mToolTip->SetLabel("[ZOMBONI]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_POGO)

	{
	
	mToolTip->SetLabel("[POGO_ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_DANCER)

	{
	
	mToolTip->SetLabel("[DANCING_ZOMBIE]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_GARGANTUAR)

	{
	
	mToolTip->SetLabel("[GARGANTUAR]");

	}
	else if (aUseSeedType == SeedType::SEED_ZOMBIE_IMP)

	{
	
	mToolTip->SetLabel("[IMP]");

	}
	else

	{
	
	mToolTip->SetLabel(Plant::GetNameString(aSeedPacket->mPacketType, aSeedPacket->mImitaterType));

	}


	int aPlantCost = GetCurrentPlantCost(aSeedPacket->mPacketType, aSeedPacket->mImitaterType);

	if (mApp->mEasyPlantingCheat)

	{
	
	mToolTip->SetWarningText("FREE_PLANTING_CHEAT");

	}
	else if (!aSeedPacket->mActive && (gLawnApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || gLawnApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST))

	{
	
	if (aSeedPacket->mPacketType == SeedType::SEED_BEGHOULED_BUTTON_CRATER)
	
	{
		
	mToolTip->SetWarningText("[BEGHOULED_NO_CRATERS]");
	
	}
		else
	
	{
		
	mToolTip->SetWarningText("[BEGHOULED_SEED_ALREADY_PURCHASED]");
	
	}

	}
	else if (!aSeedPacket->mActive)

	{
	
	mToolTip->SetWarningText("[WAITING_FOR_SEED]");

	}
	else if (!CanTakeSunMoney(aPlantCost) && !HasConveyorBeltSeedBank() && !mApp->IsSlotMachineLevel())

	{
	
	mToolTip->SetWarningText("[NOT_ENOUGH_SUN]");

	}
	else if (aUseSeedType == SeedType::SEED_GATLINGPEA)

	{
	
	if (!PlantingRequirementsMet(aUseSeedType))
	
	{
		
	mToolTip->SetWarningText("[REQUIRES_REPEATER]");
	
	}

	}
	else if (aUseSeedType == SeedType::SEED_WINTERMELON)

	{
	
	if (!PlantingRequirementsMet(aUseSeedType))
	
	{
		
	mToolTip->SetWarningText("[REQUIRES_MELONPULT]");
	
	}

	}
	else if (aUseSeedType == SeedType::SEED_TWINSUNFLOWER)

	{
	
	if (!PlantingRequirementsMet(aUseSeedType))
	
	{
		
	mToolTip->SetWarningText("[REQUIRES_SUNFLOWER]");
	
	}

	}
	else if (aUseSeedType == SeedType::SEED_SPIKEROCK)

	{
	
	if (!PlantingRequirementsMet(aUseSeedType))
	
	{
		
	mToolTip->SetWarningText("[REQUIRES_SPIKEWEED]");
	
	}

	}
	else if (aUseSeedType == SeedType::SEED_COBCANNON)

	{
	
	if (!PlantingRequirementsMet(aUseSeedType))
	
	{
		
	mToolTip->SetWarningText("[REQUIRES_KERNELPULTS]");
	
	}

	}
	else if (aUseSeedType == SeedType::SEED_GOLD_MAGNET)

	{
	
	if (!PlantingRequirementsMet(aUseSeedType))
	
	{
		
	mToolTip->SetWarningText("[REQUIRES_MAGNETSHROOM]");
	
	}

	}
	else if (aUseSeedType == SeedType::SEED_GLOOMSHROOM)

	{
	
	if (!PlantingRequirementsMet(aUseSeedType))
	
	{
		
	mToolTip->SetWarningText("[REQUIRES_FUMESHROOM]");
	
	}

	}
	else if (aUseSeedType == SeedType::SEED_CATTAIL)

	{
	
	if (!PlantingRequirementsMet(aUseSeedType))
	
	{
		
	mToolTip->SetWarningText("[REQUIRES_LILY_PAD]");
	
	}

	}


	mToolTip->mX = (SEED_PACKET_WIDTH - mToolTip->mWidth) / 2 + mSeedBank->mX + aSeedPacket->mOffsetX + aSeedPacket->mX;

	mToolTip->mY = mSeedBank->mY + aSeedPacket->mY + 70;

	mToolTip->mVisible = true;
}

void Board::MouseDownCobcannonFire(int x, int y, int theClickCount)
{

	if (theClickCount >= 0 && y >= 80)

	{
	
	if (mCobCannonCursorDelayCounter > 0 && Distance2D(x, y, mCobCannonMouseX, mCobCannonMouseY) < 100.0f)
	
	{
		
	return;  // misclick guard: ignore clicks within 100px of the crosshair while the 30cs fire delay is active
	
	}

	
	if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_DUPLICATOR)
	
	{
		
	Plant* aCobcannon = mPlants.DataArrayTryToGet(mCursorObject->mCobCannonPlantID);
		
	if (aCobcannon)
		
	{
			
	aCobcannon->CobCannonFire(x, y);
		
	}
	
	}

	}
	ClearCursor();
}

void Board::MouseDownWithPlant(int x, int y, int theClickCount)
{

	if (SDL_getenv("PVZ_MOD_TEST_CARDS") != nullptr)
		std::fprintf(stderr, "[PVZ-MOD] test mousedownwithplant x=%d y=%d count=%d cursor=%d kind=%d type=%d\n",
			x, y, theClickCount, (int)mCursorObject->mCursorType, mCursorObject->mModCardKind, (int)mCursorObject->mType);

	if (theClickCount < 0)

	{
		RefreshSeedPacketFromCursor();
	
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
	
	return;

	}


	if (mApp->IsIZombieLevel())

	{
	
	mChallenge->IZombieMouseDownWithZombie(x, y, theClickCount);
	
	return;

	}

	SeedType aPlantingSeedType = GetSeedTypeInCursor();
	// [PVZ-MOD] 玉米炮双卡：10 = 单格迫击炮，11 = 双格加农炮
	bool aCobMortarCard = aPlantingSeedType == SeedType::SEED_COBCANNON &&
		mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK &&
		mCursorObject->mModCardKind == 10;

	int aGridX = PlantingPixelToGridX(x, y, aPlantingSeedType);

	int aGridY = PlantingPixelToGridY(x, y, aPlantingSeedType);


	if (aGridX < 0 || aGridX >= MAX_GRID_SIZE_X || aGridY < 0 || aGridY > MAX_GRID_SIZE_Y)

	{
		RefreshSeedPacketFromCursor();
	
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
	
	return;

	}


	// [PVZ-MOD] 金盏花产出的特殊卡牌：不走普通种植流�?
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN &&
	
	mCursorObject->mModCardKind != 0)

	{
	
	int aCardKind = mCursorObject->mModCardKind;
	
	if (SDL_getenv("PVZ_MOD_TEST_CARDS") != nullptr)
			std::fprintf(stderr, "[PVZ-MOD] test card planting: kind %d at grid (%d, %d)\n", aCardKind, aGridX, aGridY);
		Coin* aCardCoin = mCoins.DataArrayTryToGet(mCursorObject->mCoinID);
	SeedType aCardSeedType = aCardCoin != nullptr ? aCardCoin->mUsableSeedType : SeedType::SEED_NONE;
	bool aCardMerged = aCardCoin != nullptr && aCardCoin->mModUsableMerged;
	SeedType aCardMergedBase = aCardCoin != nullptr ? aCardCoin->mModUsableMergedBase : SeedType::SEED_NONE;
	bool aCardCobMortar = aCardCoin != nullptr && aCardCoin->mModUsableCobMortar;
	
	mCursorObject->mModCardKind = 0;
	
	mCursorObject->mCoinID = CoinID::COINID_NULL;
	
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_NORMAL;
	
	mCursorObject->mType = SeedType::SEED_NONE;
	
	if (aCardCoin != nullptr)
	
	{
		
	aCardCoin->Die();
	
	}

	
	if (aCardKind == 1)
	
	{
			ModSupportVolley(aGridY);
	
	}
		else if (aCardKind == 2)
	
	{
			ModCobStrike(aGridX, aGridY);
	
	}
		else if (aCardKind == 3)
	
	{
			ModSpawnAshBundle(aGridX, aGridY);
	
	}

	
	
		else if (aCardKind == 4 && aCardSeedType != SeedType::SEED_NONE)
	{
		Plant* aPlanted = AddPlant(aGridX, aGridY, aCardSeedType);
		if (aPlanted != nullptr && aCardMerged)
		{
			aPlanted->mModMerged = true;
			aPlanted->mModMergedBase = aCardMergedBase;
			aPlanted->mModCobMortar = aCardCobMortar;
			aPlanted->InitModCobVisuals();
		}
		std::fprintf(stderr, "[PVZ-MOD] imitater copy card planted seed %d at (%d,%d)\n", (int)aCardSeedType, aGridX, aGridY);
	}
return;

	}


	PlantingReason aReason = CanPlantAt(aGridX, aGridY, aPlantingSeedType);

	if (aReason != PlantingReason::PLANTING_OK)

	{
	
	if (aReason == PlantingReason::PLANTING_ONLY_ON_GRAVES)
	
	{
			DisplayAdvice("[ADVICE_GRAVEBUSTERS_ON_GRAVES]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_GRAVEBUSTERS_ON_GRAVES);
	
	}
		else if (aPlantingSeedType == SeedType::SEED_LILYPAD)
	
	{
		
	if (aReason == PlantingReason::PLANTING_ONLY_IN_POOL)
		
	{
				DisplayAdvice("[ADVICE_LILYPAD_ON_WATER]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_LILYPAD_ON_WATER);
		
	}
	
	}
		else if (aPlantingSeedType == SeedType::SEED_TANGLEKELP)
	
	{
		
	if (aReason == PlantingReason::PLANTING_ONLY_IN_POOL)
		
	{
				DisplayAdvice("[ADVICE_TANGLEKELP_ON_WATER]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_TANGLEKELP_ON_WATER);
		
	}
	
	}
		else if (aPlantingSeedType == SeedType::SEED_SEASHROOM)
	
	{
		
	if (aReason == PlantingReason::PLANTING_ONLY_IN_POOL)
		
	{
				DisplayAdvice("[ADVICE_SEASHROOM_ON_WATER]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_SEASHROOM_ON_WATER);
		
	}
	
	}
		else if (aReason == PlantingReason::PLANTING_ONLY_ON_GROUND)
	
	{
			DisplayAdvice("[ADVICE_POTATO_MINE_ON_LILY]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_POTATOE_MINE_ON_LILY);
	
	}
		else if (aReason == PlantingReason::PLANTING_NOT_PASSED_LINE)
	
	{
			DisplayAdvice("[ADVICE_NOT_PASSED_LINE]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NOT_PASSED_LINE);
	
	}
		else if (aReason == PlantingReason::PLANTING_NEEDS_UPGRADE)
	
	{
			switch (aPlantingSeedType)
		
	{
			case SeedType::SEED_GATLINGPEA:
				DisplayAdvice("[ADVICE_ONLY_ON_REPEATERS]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_REPEATERS);
				break;

			case SeedType::SEED_TWINSUNFLOWER:
				DisplayAdvice("[ADVICE_ONLY_ON_SUNFLOWER]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_SUNFLOWER);
				break;

			case SeedType::SEED_GLOOMSHROOM:
				DisplayAdvice("[ADVICE_ONLY_ON_FUMESHROOM]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_FUMESHROOM);
				break;

			case SeedType::SEED_CATTAIL:
				DisplayAdvice("[ADVICE_ONLY_ON_LILYPAD]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_LILYPAD);
				break;

			case SeedType::SEED_WINTERMELON:
				DisplayAdvice("[ADVICE_ONLY_ON_MELONPULT]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_MELONPULT);
				break;

			case SeedType::SEED_GOLD_MAGNET:
				DisplayAdvice("[ADVICE_ONLY_ON_MAGNETSHROOM]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_MAGNETSHROOM);
				break;

			case SeedType::SEED_SPIKEROCK:
				DisplayAdvice("[ADVICE_ONLY_ON_SPIKEWEED]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_SPIKEWEED);
				break;

			case SeedType::SEED_COBCANNON:
				DisplayAdvice("[ADVICE_ONLY_ON_KERNELPULT]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_ONLY_ON_KERNELPULT);
				break;
			default:
				break;
		
	}
	
	}
		else if (aReason == PlantingReason::PLANTING_NOT_ON_ART)
	
	{
			std::string aSeedName = Plant::GetNameString(mChallenge->GetArtChallengeSeed(aGridX, aGridY), SeedType::SEED_NONE);
			std::string aMessage = PvzpReplaceString("[ADVICE_WRONG_ART_TYPE]", "{SEED}", aSeedName);
			DisplayAdvice(aMessage, MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_WRONG_ART_TYPE);
	
	}
		else if (aReason == PlantingReason::PLANTING_NEEDS_POT)
	
	{
		
	if (mApp->IsFirstTimeAdventureMode() && mLevel == 41)
		
	{
				DisplayAdvice("[ADVICE_PLANT_NEED_POT1]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NEED_POT);
		
	}
			else
		
	{
				DisplayAdvice("[ADVICE_PLANT_NEED_POT2]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NEED_POT);
		
	}
	
	}
		else if (aReason == PlantingReason::PLANTING_NOT_ON_GRAVE)
	
	{
			DisplayAdvice("[ADVICE_PLANT_NOT_ON_GRAVE]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NOT_ON_GRAVE);
	
	}
		else if (aReason == PlantingReason::PLANTING_NOT_ON_CRATER)
	
	{
		
	if (IsPoolSquare(aGridX, aGridY))
		
	{
				DisplayAdvice("[ADVICE_CANT_PLANT_THERE]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_CANT_PLANT_THERE);
		
	}
			else
		
	{
				DisplayAdvice("[ADVICE_PLANT_NOT_ON_CRATER]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NOT_ON_CRATER);
		
	}
	
	}
		else if (aReason == PlantingReason::PLANTING_NOT_ON_WATER)
	
	{
		
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mApp->mZenGarden->mGardenType == GardenType::GARDEN_AQUARIUM)
		
	{
				DisplayAdvice("[ZEN_ONLY_AQUATIC_PLANTS]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_NONE);
		
	}
			else if (aPlantingSeedType == SeedType::SEED_POTATOMINE)
		
	{
				DisplayAdvice("[ADVICE_POTATO_MINE_ON_LILY]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_POTATOE_MINE_ON_LILY);
		
	}
			else
		
	{
				DisplayAdvice("[ADVICE_PLANT_NOT_ON_WATER]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANT_NOT_ON_WATER);
		
	}
	
	}
		else if (aReason == PlantingReason::PLANTING_NEEDS_GROUND)
	
	{
			DisplayAdvice("[ADVICE_PLANTING_NEEDS_GROUND]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANTING_NEEDS_GROUND);
	
	}
		else if (aReason == PlantingReason::PLANTING_NEEDS_SLEEPING)
	
	{
			DisplayAdvice("[ADVICE_PLANTING_NEED_SLEEPING]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PLANTING_NEED_SLEEPING);
	
	}

	
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE || mApp->IsWhackAZombieLevel())
	
	{
			RefreshSeedPacketFromCursor();
		
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
	
	}
	
	return;

	}

	ClearAdvice(AdviceType::ADVICE_PLANTING_NEED_SLEEPING);
	ClearAdvice(AdviceType::ADVICE_CANT_PLANT_THERE);
	ClearAdvice(AdviceType::ADVICE_PLANTING_NEEDS_GROUND);
	ClearAdvice(AdviceType::ADVICE_PLANT_NOT_ON_WATER);
	ClearAdvice(AdviceType::ADVICE_PLANT_NOT_ON_CRATER);
	ClearAdvice(AdviceType::ADVICE_PLANT_NOT_ON_GRAVE);
	ClearAdvice(AdviceType::ADVICE_PLANT_NEED_POT);
	ClearAdvice(AdviceType::ADVICE_PLANT_WRONG_ART_TYPE);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_LILYPAD);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_MAGNETSHROOM);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_FUMESHROOM);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_KERNELPULT);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_SUNFLOWER);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_SPIKEWEED);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_MELONPULT);
	ClearAdvice(AdviceType::ADVICE_PLANT_ONLY_ON_REPEATERS);
	ClearAdvice(AdviceType::ADVICE_PLANT_NOT_PASSED_LINE);
	ClearAdvice(AdviceType::ADVICE_PLANT_GRAVEBUSTERS_ON_GRAVES);
	ClearAdvice(AdviceType::ADVICE_PLANT_LILYPAD_ON_WATER);
	ClearAdvice(AdviceType::ADVICE_PLANT_TANGLEKELP_ON_WATER);
	ClearAdvice(AdviceType::ADVICE_PLANT_SEASHROOM_ON_WATER);
	ClearAdvice(AdviceType::ADVICE_PLANT_POTATOE_MINE_ON_LILY);
	ClearAdvice(AdviceType::ADVICE_SURVIVE_FLAGS);


	if (!mApp->mEasyPlantingCheat && mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK && !HasConveyorBeltSeedBank())

	{
	
	if (!TakeSunMoney(GetCurrentPlantCost(aPlantingSeedType, SeedType::SEED_NONE)))
	
	{
		
	return;
	
	}

	}


	// upgrades and wall-nut first aid replace the original plant

	bool aIsAwake = false;

	int aWakeUpCounter = 0;

	PlantsOnLawn aPlantOnLawn;
	GetPlantsOnLawn(aGridX, aGridY, &aPlantOnLawn);

	Plant* aNormalPlant = aPlantOnLawn.mNormalPlant;

	Plant* aPumpkinPlant = aPlantOnLawn.mPumpkinPlant;

	// [PVZ-MOD] 模仿者种在其它植物上：基底保留，模仿者播放变身动画后消失并掉落复制卡
	const bool aImitaterCursor = mCursorObject != nullptr && mCursorObject->mType == SeedType::SEED_IMITATER;
	if (aImitaterCursor && ModConfig::IMITATER_COPY > 0 &&
		(aNormalPlant == nullptr || aNormalPlant->mSeedType == SeedType::SEED_FLOWERPOT))
	{
		SeedType aChoices[] = { SeedType::SEED_CHERRYBOMB, SeedType::SEED_POTATOMINE, SeedType::SEED_JALAPENO, SeedType::SEED_DOOMSHROOM };
		SeedType aChosen = aChoices[Sexy::Rand(4)];
		if (CanPlantAt(aGridX, aGridY, aChosen) != PlantingReason::PLANTING_OK)
		{
			return;
		}
		Plant* aRandomPlant = AddPlant(aGridX, aGridY, aChosen);
		if (aRandomPlant == nullptr)
		{
			return;
		}
		std::fprintf(stderr, "[PVZ-MOD] imitater empty-cell random plant %d at (%d,%d)\n", (int)aChosen, aGridX, aGridY);
		const bool aFromCard = mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN;
		if (aFromCard)
		{
			if (mSunMoney >= ModConfig::IMITATER_CARD_COST)
				mSunMoney -= ModConfig::IMITATER_CARD_COST;
			Coin* aCard = mCoins.DataArrayTryToGet(mCursorObject->mCoinID);
			if (aCard != nullptr)
				aCard->Die();
			mCursorObject->mCoinID = CoinID::COINID_NULL;
			mCursorObject->mCursorType = CursorType::CURSOR_TYPE_NORMAL;
			mCursorObject->mType = SeedType::SEED_NONE;
			mCursorObject->mModCardKind = 0;
		}
		else
		{
			mSeedBank->mSeedPackets[mCursorObject->mSeedBankIndex].WasPlanted();
			ClearCursor();
		}
		return;
	}

	if ((aPlantingSeedType == SeedType::SEED_IMITATER ||
		(mCursorObject != nullptr && mCursorObject->mType == SeedType::SEED_IMITATER)) &&
		aNormalPlant != nullptr && ModConfig::IMITATER_COPY > 0 &&
		aNormalPlant->mSeedType != SeedType::SEED_IMITATER)
	{
		bool aFromCard = mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN;
		if (aFromCard && mSunMoney < ModConfig::IMITATER_CARD_COST)
		{
			mApp->PlayFoley(FoleyType::FOLEY_BLEEP);
			return;
		}

		SeedType aImitaterTarget = aNormalPlant->mSeedType;
		Plant* aImitater = AddPlant(aGridX, aGridY, SeedType::SEED_IMITATER, aImitaterTarget);
		if (aImitater != nullptr)
		{
			aImitater->mImitaterType = aImitaterTarget;
			aImitater->mStateCountdown = 200;
			// 复制合并后的植物：把合并信息一起记到模仿者身上，掉卡时再带进卡里
			aImitater->mModMerged = aNormalPlant->mModMerged;
			aImitater->mModMergedBase = aNormalPlant->mModMergedBase;
			aImitater->mModCobMortar = aNormalPlant->mModCobMortar;
			std::fprintf(stderr, "[PVZ-MOD] imitater planted on plant %d (merged=%d base=%d) at (%d,%d)\n",
				(int)aImitaterTarget, aNormalPlant->mModMerged ? 1 : 0, (int)aNormalPlant->mModMergedBase, aGridX, aGridY);
		}

		if (aFromCard)
		{
			if (mSunMoney >= ModConfig::IMITATER_CARD_COST)
				mSunMoney -= ModConfig::IMITATER_CARD_COST;
			Coin* aCard = mCoins.DataArrayTryToGet(mCursorObject->mCoinID);
			if (aCard != nullptr)
				aCard->Die();
			mCursorObject->mCoinID = CoinID::COINID_NULL;
			mCursorObject->mCursorType = CursorType::CURSOR_TYPE_NORMAL;
			mCursorObject->mType = SeedType::SEED_NONE;
			mCursorObject->mModCardKind = 0;
		}
		else if (mSeedBank != nullptr && mCursorObject->mSeedBankIndex >= 0 &&
			mCursorObject->mSeedBankIndex < mSeedBank->mNumPackets)
		{
			mSeedBank->mSeedPackets[mCursorObject->mSeedBankIndex].WasPlanted();
			ClearCursor();
		}
		return;
	}

	if (aNormalPlant && aNormalPlant->IsUpgradableTo(aPlantingSeedType))

	{
	
	if (aPlantingSeedType == SeedType::SEED_GLOOMSHROOM)
	
	{
		
	aIsAwake = !aNormalPlant->mIsAsleep;
		
	aWakeUpCounter = aNormalPlant->mWakeUpCounter;
	
	}
	
	// [PVZ-MOD] 紫卡合并：记下基底类型，新植物初始化后会继承�?	
	if (ModConfig::PURPLE_CARD_MERGE > 0)
	
	{
		
	// [PVZ-MOD] 如果基底本身也是合并植物，继承它的有效基底（例如 双发(合并三线) → 机枪）。
	mModPendingMergeBase = (aNormalPlant->mModMerged && aNormalPlant->mModMergedBase != SeedType::SEED_NONE)
		? aNormalPlant->mModMergedBase
		: aNormalPlant->mSeedType;
			std::fprintf(stderr, "[PVZ-MOD] purple card merge: %d planted on base %d (effective %d)\n",
				(int)aPlantingSeedType, (int)aNormalPlant->mSeedType, (int)mModPendingMergeBase);
	
	}
	
	aNormalPlant->Die();

	}

	if ((aPlantingSeedType == SeedType::SEED_WALLNUT || aPlantingSeedType == SeedType::SEED_TALLNUT) && aNormalPlant)

	{
	
	if (aNormalPlant->mSeedType == aPlantingSeedType)
	
	{
		
	aNormalPlant->Die();
	
	}

	}

	if (aPlantingSeedType == SeedType::SEED_PUMPKINSHELL && aPumpkinPlant)

	{
	
	if (aPumpkinPlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
	
	{
		
	aPumpkinPlant->Die();
	
	}

	}

	if (aPlantingSeedType == SeedType::SEED_COBCANNON && !aCobMortarCard && aGridX + 1 < MAX_GRID_SIZE_X)

	{
	
	// [PVZ-MOD] 双格加农炮落地时清掉右格植物；最右列只能落成单格迫击�?	
	Plant* aRightPlant = GetTopPlantAt(aGridX + 1, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
	
	if (aRightPlant)
	
	{
		
	aRightPlant->Die();
	
	}

	}

	if (aPlantingSeedType == SeedType::SEED_CATTAIL)

	{
	
	if (aPlantOnLawn.mUnderPlant)
	
	{
		
	aPlantOnLawn.mUnderPlant->Die();
	
	}
	
	if (aNormalPlant)
	
	{
		
	aNormalPlant->Die();
	
	}

	}



	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE)

	{
	
	mApp->mZenGarden->MovePlant(mPlants.DataArrayTryToGet(mCursorObject->mGlovePlantID), aGridX, aGridY);

	}
	else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW)

	{
	
	mApp->mZenGarden->MouseDownWithFullWheelBarrow(x, y);

	}
	else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN)

	{
		Coin* aCoin = mCoins.DataArrayTryToGet(mCursorObject->mCoinID);
		if (aCoin != nullptr && aCoin->mModCardKind == 4 && aCoin->mModCardCost > 0)
		{
			if (mSunMoney < aCoin->mModCardCost)
			{
				mApp->PlayFoley(FoleyType::FOLEY_BLEEP);
				return;
			}
			mSunMoney -= aCoin->mModCardCost;
		}
	Plant* aUsablePlant = AddPlant(aGridX, aGridY, mCursorObject->mType, mCursorObject->mImitaterType);
	if (aCoin != nullptr && aCoin->mModUsableMerged && aUsablePlant != nullptr)
	{
		aUsablePlant->mModMerged = true;
		aUsablePlant->mModMergedBase = aCoin->mModUsableMergedBase;
		aUsablePlant->mModCobMortar = aCoin->mModUsableCobMortar;
		if (aUsablePlant->mSeedType == SeedType::SEED_COBCANNON)
			aUsablePlant->InitModCobVisuals();
		std::fprintf(stderr, "[PVZ-MOD] imitater card planted merged plant seed %d base %d\n",
			(int)aUsablePlant->mSeedType, (int)aCoin->mModUsableMergedBase);
	}
	if (mCursorObject->mType == SeedType::SEED_COBCANNON && !(aCoin != nullptr && aCoin->mModUsableCobMortar) && aGridX + 1 < MAX_GRID_SIZE_X)
	{
		Plant* aRightPlant = GetTopPlantAt(aGridX + 1, aGridY, PlantPriority::TOPPLANT_ANY);
		if (aRightPlant != nullptr)
			aRightPlant->Die();
	}
	
	mCursorObject->mCoinID = CoinID::COINID_NULL;
	
	if (aCoin != nullptr)
		aCoin->Die();

	}
	else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK)

	{
	
	Plant* aPlant = AddPlant(aGridX, aGridY, mCursorObject->mType, mCursorObject->mImitaterType);
	if (aPlantingSeedType == SeedType::SEED_COBCANNON)
	{
		// [PVZ-MOD] 按卡面设置形态；迫击炮单格、加农炮双格
		aPlant->mModCobMortar = aCobMortarCard;
		if (aCobMortarCard)
		{
			aPlant->mStateCountdown = ModConfig::COBCANNON_MORTAR_ARM_TIME;
			aPlant->mPlantHealth = aPlant->mPlantMaxHealth = ModConfig::COBCANNON_PLANT_HEALTH;
			aPlant->InitModCobVisuals();
		}
		else
		{
			aPlant->mStateCountdown = 500;
		}
	}
	
	if (aIsAwake)
	
	{
		
	aPlant->SetSleeping(false);
	
	}
		else
	
	{
		
	aPlant->mWakeUpCounter = aWakeUpCounter;
	
	}

	
	mSeedBank->mSeedPackets[mCursorObject->mSeedBankIndex].WasPlanted();

	}
	else

	{
		PVZP_ASSERT(false);

	}


	// Column levels plant a whole column at once

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN)

	{
	
	for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)
	
	{
		
	if (aRow == aGridY || CanPlantAt(aGridX, aRow, aPlantingSeedType) != PlantingReason::PLANTING_OK)
				continue;

		
	if (aPlantingSeedType == SeedType::SEED_WALLNUT || aPlantingSeedType == SeedType::SEED_TALLNUT)
		
	{
			
	aNormalPlant = GetTopPlantAt(aGridX, aRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
			
	if (aNormalPlant && aNormalPlant->mSeedType == aPlantingSeedType)
			
	{
				
	aNormalPlant->Die();
			
	}
		
	}
		
	if (aPlantingSeedType == SeedType::SEED_PUMPKINSHELL)
		
	{
			
	aPumpkinPlant = GetTopPlantAt(aGridX, aRow, PlantPriority::TOPPLANT_ONLY_PUMPKIN);
			
	if (aPumpkinPlant && aPumpkinPlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
			
	{
				
	aPumpkinPlant->Die();
			
	}
		
	}
		
	AddPlant(aGridX, aRow, mCursorObject->mType, mCursorObject->mImitaterType);
	
	}

	}


	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER)

	{
	
	SetTutorialState(mPlants.mSize >= 2 ? TutorialState::TUTORIAL_LEVEL_1_COMPLETED : TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER);

	}
	else if (mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER)

	{
	
	int aSunFlowersCount = CountSunFlowers();
	
	if (aPlantingSeedType == SeedType::SEED_SUNFLOWER && aSunFlowersCount == 2)
	
	{
			DisplayAdvice("[ADVICE_MORE_SUNFLOWERS]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2, AdviceType::ADVICE_NONE);
		
	if (!mSeedBank->mSeedPackets[1].CanPickUp())
		
	{
			
	SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER);
		
	}
			else
		
	{
			
	SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
		
	}
	
	}
		else if (aSunFlowersCount >= 3)
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_COMPLETED);
	
	}
		else if (!mSeedBank->mSeedPackets[1].CanPickUp())
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER);
	
	}
		else
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
	
	}

	}
	else if (mTutorialState == TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER)

	{
	
	if (CountSunFlowers() >= 3)
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_MORESUN_COMPLETED);
			DisplayAdvice("[ADVICE_PLANT_SUNFLOWER5]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER, AdviceType::ADVICE_PLANT_SUNFLOWER5);
		
	mTutorialTimer = -1;
	
	}
		else if (!mSeedBank->mSeedPackets[1].CanPickUp())
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER);
	
	}
		else
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER);
	
	}

	}


	if (mApp->IsWallnutBowlingLevel())

	{
	
	mApp->PlaySample(Sexy::SOUND_BOWLING);

	}

	ClearCursor();
}

Plant* Board::ToolHitTestHelper(const HitResult* theHitResult)
{

	Plant* aPlant = (Plant*)theHitResult->mObject;

	return (aPlant->mSeedType != SeedType::SEED_GRAVEBUSTER || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) ? aPlant : nullptr;
}

Plant* Board::ToolHitTest(int theX, int theY)
{
	HitResult aHitResult;
	MouseHitTest(theX, theY, &aHitResult);

	if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_PLANT)

	{
	
	return ToolHitTestHelper(&aHitResult);

	}

	return nullptr;
}

void Board::TutorialArrowShow(int theX, int theY)
{
	TutorialArrowRemove();
	PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(theX, theY, MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0), ParticleEffect::PARTICLE_SEED_PACKET_PICK);

	mTutorialParticleID = mApp->ParticleGetID(aParticle);
}

void Board::TutorialArrowRemove()
{

	mApp->RemoveParticle(mTutorialParticleID);

	mTutorialParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
}

void Board::MouseDownWithTool(int x, int y, int theClickCount, CursorType theCursorType)
{

	if (theClickCount < 0)

	{
		ClearCursor();
	
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
	
	return;

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	mApp->mZenGarden->MouseDownWithTool(x, y, theCursorType);
	
	return;

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)

	{
	
	mChallenge->TreeOfWisdomTool(x, y);
	
	return;

	}


	Plant* aPlant = ToolHitTest(x, y);

	if (aPlant == nullptr)

	{
	
	mApp->PlayFoley(FoleyType::FOLEY_DROP);

	}
	else if (theCursorType == CursorType::CURSOR_TYPE_SHOVEL)

	{
	
	mApp->PlayFoley(FoleyType::FOLEY_USE_SHOVEL);
	
	mPlantsShoveled++;
	
	aPlant->Die();

	
	if (aPlant->mSeedType == SeedType::SEED_CATTAIL && GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_PUMPKIN))
	
	{
			NewPlant(aPlant->mPlantCol, aPlant->mRow, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	
	}
	
	if (mTutorialState == TutorialState::TUTORIAL_SHOVEL_DIG || mTutorialState == TutorialState::TUTORIAL_SHOVEL_KEEP_DIGGING)
	
	{
		
	SetTutorialState(CountPlantByType(SeedType::SEED_PEASHOOTER) == 0 ? TutorialState::TUTORIAL_SHOVEL_COMPLETED : TutorialState::TUTORIAL_SHOVEL_KEEP_DIGGING);
	
	}

	}

	ClearCursor();
}

Plant* Board::SpecialPlantHitTest(int x, int y)
{

	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	if (aPlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
	
	{
		
	float aMinDist = GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION) ? 25 : 0;
		
	float aDistance = Distance2D(x, y, aPlant->mX + 40, aPlant->mY + 40);
		
	if (aDistance >= aMinDist && aDistance <= 50 && y > aPlant->mY + 25)
		
	{
			
	return aPlant;
		
	}
	
	}
		else if (Plant::IsFlying(aPlant->mSeedType))
	
	{
		
	if (Distance2D(x, y, aPlant->mX + 40, aPlant->mY) < 15)
		
	{
			
	return aPlant;
		
	}
	
	}

	}

	return nullptr;
}

bool Board::MouseHitTestPlant(int x, int y, HitResult* theHitResult)
{

	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_COBCANNON_TARGET || mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER)
	
	return false;


	Plant* aPlant;

	aPlant = SpecialPlantHitTest(x, y);

	if (aPlant)

	{
		theHitResult->mObject = aPlant;
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_PLANT;
	
	return true;

	}


	int aGridX = PixelToGridX(x, y);

	int aGridY = PixelToGridY(x, y);

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER);
	
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WATERING_CAN && (!aPlant || !mApp->mZenGarden->PlantCanBeWatered(aPlant)))
	
	{
		
	Plant* aTopPlant = GetTopPlantAt(PixelToGridX(x - 30, y - 20), PixelToGridY(x - 30, y - 20), PlantPriority::TOPPLANT_ZEN_TOOL_ORDER);
		
	if (aTopPlant && mApp->mZenGarden->PlantCanBeWatered(aTopPlant))
		
	{
			
	aPlant = aTopPlant;
		
	}
	
	}

	}
	else

	{
	
	aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_DIGGING_ORDER);
	
	if (aPlant && (aPlant->mSeedType == SeedType::SEED_LILYPAD || aPlant->mSeedType == SeedType::SEED_FLOWERPOT))
	
	{
		
	if (GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_PUMPKIN))
		
	{
			
	return false;
		
	}
	
	}

	}


	if (aPlant == nullptr)

	{
	
	return false;

	}

	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE && !mApp->mZenGarden->PlantCanHaveChocolate(aPlant))

	{
		theHitResult->mObject = nullptr;
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
	
	return false;

	}

	theHitResult->mObject = aPlant;
	theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_PLANT;

	return true;
}

bool Board::MouseHitTest(int x, int y, HitResult* theHitResult)
{

	if (mBoardFadeOutCounter >= 0 || IsScaryPotterDaveTalking())

	{
		theHitResult->mObject = nullptr;
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
	
	return false;

	}


	if (mMenuButton->IsMouseOver() && CanInteractWithBoardButtons())

	{
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_MENU_BUTTON;
	
	return true;

	}
	else if (mStoreButton && mStoreButton->IsMouseOver() && CanInteractWithBoardButtons())

	{
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_STORE_BUTTON;
	
	return true;

	}

	Rect aShovelButtonRect = GetShovelButtonRect();

	if (mSeedBank->MouseHitTest(x, y, theHitResult))

	{
	
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL ||
		
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_COBCANNON_TARGET ||
		
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER)
		
	return true;

	}

	if (mShowShovel && aShovelButtonRect.Contains(x, y) && CanInteractWithBoardButtons())

	{
		theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_SHOVEL;
	
	return true;

	}


	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL || mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER)

	{
		Coin* aTopCoin = nullptr;
	
	for (Coin* aCoin : mCoins)
	
	{
		
	if (aCoin->mDead)
				continue;
			HitResult aHitResultCoin;
		
	if (aCoin->MouseHitTest(x, y, &aHitResultCoin))
		
	{
			
	aCoin = (Coin*)aHitResultCoin.mObject;
			
	if (aTopCoin == nullptr || aCoin->mRenderOrder >= aTopCoin->mRenderOrder)
			
	{
					theHitResult->mObjectType = aHitResultCoin.mObjectType;
					theHitResult->mObject = aCoin;
				
	aTopCoin = aCoin;
			
	}
		
	}
	
	}
	
	if (aTopCoin)
	
	{
		
	return true;
	
	}

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	bool canClick = false;
	
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE && !mApp->mZenGarden->IsStinkyHighOnChocolate())
	
	{
			canClick = true;
	
	}
		else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL && mApp->mZenGarden->IsStinkySleeping())
	
	{
			canClick = true;
	
	}

		GridItem* aStinky = mApp->mZenGarden->GetStinky();
	
	if (canClick && aStinky)
	
	{
			Rect aStinkyRect(aStinky->mPosX - 6, aStinky->mPosY - 10, 84, 90);
		
	if (aStinkyRect.Contains(x, y))
		
	{
				theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_STINKY;
			
	return true;
		
	}
	
	}

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)

	{
	
	if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_TREE_FOOD && mChallenge->TreeOfWisdomHitTest(x, y, theHitResult))
	
	{
		
	return true;
	
	}

	}

	if ((mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM) && CanInteractWithBoardButtons())

	{
	
	for (int i = static_cast<int>(GameObjectType::OBJECT_TYPE_WATERING_CAN); i <= static_cast<int>(GameObjectType::OBJECT_TYPE_NEXT_GARDEN); i++)
	
	{
			GameObjectType aTool = static_cast<GameObjectType>(i);
		
	if (CanUseGameObject(aTool) && (aTool != GameObjectType::OBJECT_TYPE_TREE_FOOD || mChallenge->TreeOfWisdomCanFeed()))
		
	{
				Rect aButtonRect = GetShovelButtonRect();
			
	if (aTool == GameObjectType::OBJECT_TYPE_NEXT_GARDEN)
			
	{
				
	aButtonRect.mX = 564;
			
	}
				else
			
	{
					GetZenButtonRect(aTool, aButtonRect);
			
	}

			
	if (aButtonRect.Contains(x, y))
			
	{
					theHitResult->mObjectType = (GameObjectType)aTool;
				
	return true;
			
	}
		
	}
	
	}

	}


	if (MouseHitTestPlant(x, y, theHitResult))
	
	return true;


	if (mApp->IsScaryPotterLevel() &&
	
	mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL &&
	
	mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_SCARY_POTTER_MALLETING &&
	
	mApp->mGameScene == GameScenes::SCENE_PLAYING &&
	
	mApp->GetDialog(Dialogs::DIALOG_GAME_OVER) == nullptr &&
	
	mApp->GetDialog(Dialogs::DIALOG_CONTINUE) == nullptr)

	{
		GridItem* aScaryPot = GetGridItemAt(GridItemType::GRIDITEM_SCARY_POT, PixelToGridX(x, y), PixelToGridY(x, y));
	
	if (aScaryPot)
	
	{
			theHitResult->mObject = aScaryPot;
			theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_SCARY_POT;
		
	return true;
	
	}

	}


	if (mApp->IsSlotMachineLevel())

	{
		Rect aSlotMachineHandleRect = mChallenge->SlotMachineGetHandleRect();
	
	if (aSlotMachineHandleRect.Contains(x, y) && mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_NORMAL && !HasLevelAwardDropped())
	
	{
			theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_SLOT_MACHINE_HANDLE;
		
	return true;
	
	}

	}

	theHitResult->mObject = nullptr;
	theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;

	return false;
}

void Board::PickUpTool(GameObjectType theObjectType)
{

	if (mPaused || (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mCutScene->IsInShovelTutorial()))
	
	return;

	switch (theObjectType)

	{
	case GameObjectType::OBJECT_TYPE_SHOVEL:
	
	if (mTutorialState == TutorialState::TUTORIAL_SHOVEL_PICKUP)
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_SHOVEL_DIG);
	
	}
	
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_SHOVEL;
	
	mApp->PlayFoley(FoleyType::FOLEY_SHOVEL);
		break;

	case GameObjectType::OBJECT_TYPE_WATERING_CAN:
	
	if (mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_PICKUP_WATER)
	
	{
		
	mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_WATER_PLANT;
			DisplayAdvice("[ADVICE_ZEN_GARDEN_WATER_PLANT]", MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG, AdviceType::ADVICE_NONE);
			TutorialArrowRemove();
	
	}
	
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_WATERING_CAN;
	
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
		break;

	case GameObjectType::OBJECT_TYPE_FERTILIZER:
	
	if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FERTILIZER] > PURCHASE_COUNT_OFFSET)
	
	{
		
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_FERTILIZER;
		
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
	
	}
		else
	
	{
		
	mApp->PlaySample(Sexy::SOUND_BUZZER);
	
	}
		break;

	case GameObjectType::OBJECT_TYPE_BUG_SPRAY:
	
	if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_BUG_SPRAY] > PURCHASE_COUNT_OFFSET)
	
	{
		
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_BUG_SPRAY;
		
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
	
	}
		else
	
	{
		
	mApp->PlaySample(Sexy::SOUND_BUZZER);
	
	}
		break;

	case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
	
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_PHONOGRAPH;
	
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
		break;

	case GameObjectType::OBJECT_TYPE_CHOCOLATE:
	
	if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_CHOCOLATE] > PURCHASE_COUNT_OFFSET)
	
	{
		
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_CHOCOLATE;
		
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
	
	}
		else
	
	{
		
	mApp->PlaySample(Sexy::SOUND_BUZZER);
	
	}
		break;

	case GameObjectType::OBJECT_TYPE_GLOVE:
	
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_GLOVE;
	
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
		break;

	case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
	
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_MONEY_SIGN;
	
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
		break;

	case GameObjectType::OBJECT_TYPE_WHEELBARROW:
	
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_WHEEELBARROW;
	
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
		break;

	case GameObjectType::OBJECT_TYPE_TREE_FOOD:
	
	if (mChallenge->TreeOfWisdomCanFeed())
	
	{
		
	if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_FOOD] > PURCHASE_COUNT_OFFSET)
		
	{
			
	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_TREE_FOOD;
			
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
		
	}
			else
		
	{
			
	mApp->PlaySample(Sexy::SOUND_BUZZER);
		
	}
	
	}
		break;

	default:
		PVZP_ASSERT(false);
		break;

	}


	mCursorObject->mType = SeedType::SEED_NONE;
}

void Board::MouseDown(int x, int y, int theClickCount)
{
	UpdateMousePosition();
	Widget::MouseDown(x, y, theClickCount);

	mIgnoreMouseUp = !CanInteractWithBoardButtons();

	if (mTimeStopCounter > 0)
	
	return;

	HitResult aHitResult;
	MouseHitTest(x, y, &aHitResult);

	if (mChallenge->MouseDown(x, y, theClickCount, &aHitResult))
	
	return;


	if (mMenuButton->IsMouseOver() && CanInteractWithBoardButtons() && theClickCount > 0)

	{
	
	mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);

	}
	else if (mStoreButton && mStoreButton->IsMouseOver() && CanInteractWithBoardButtons() && theClickCount > 0)

	{
	
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	
	{
		
	mApp->PlaySample(Sexy::SOUND_TAP);
	
	}
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND || mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
	
	{
		
	mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
	
	}

	}


	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && mApp->mSeedChooserScreen)

	{
	
	mApp->mSeedChooserScreen->CancelLawnView();

	}

	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)

	{
	
	mCutScene->ZombieWonClick();
	
	return;

	}

	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)

	{
	
	mCutScene->MouseDown(x, y);

	}


	if (mApp->mCheatKeys && !mApp->IsScaryPotterLevel() && mNextSurvivalStageCounter > 0)

	{
	
	mNextSurvivalStageCounter = 2;
	
	for (int i = 0; i < MAX_GRID_SIZE_Y; i++)
	
	{
		
	mIceTimer[i] = std::min(mIceTimer[i], 2);
	
	}

	}

	CursorType aCursor = mCursorObject->mCursorType;


	if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_NONE)

	{
	
	if (aCursor == CURSOR_TYPE_COBCANNON_TARGET)
	
	{
			MouseDownCobcannonFire(x, y, theClickCount);
			UpdateCursor();
		
	return;
	
	}

	}
	else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_COIN && theClickCount >= 0)

	{
		Coin* aCoin = (Coin*)aHitResult.mObject;
	
	if (aCoin->mBoard)
	
	{
		
	aCoin->MouseDown(x, y, theClickCount);
	
	}
		UpdateCursor();
	
	return;

	}


	if (aCursor == CursorType::CURSOR_TYPE_SHOVEL ||
	
	aCursor == CursorType::CURSOR_TYPE_WATERING_CAN ||
	
	aCursor == CursorType::CURSOR_TYPE_FERTILIZER ||
	
	aCursor == CursorType::CURSOR_TYPE_BUG_SPRAY ||
	
	aCursor == CursorType::CURSOR_TYPE_PHONOGRAPH ||
	
	aCursor == CursorType::CURSOR_TYPE_CHOCOLATE ||
	
	aCursor == CursorType::CURSOR_TYPE_GLOVE ||
	
	aCursor == CursorType::CURSOR_TYPE_MONEY_SIGN ||
	
	aCursor == CursorType::CURSOR_TYPE_WHEEELBARROW ||
	
	aCursor == CursorType::CURSOR_TYPE_TREE_FOOD)

	{
		MouseDownWithTool(x, y, theClickCount, aCursor);

	}
	else if (IsPlantInCursor())

	{
		MouseDownWithPlant(x, y, theClickCount);

	}
	else

	{
		switch (aHitResult.mObjectType)
	
	{
		case GameObjectType::OBJECT_TYPE_SEEDPACKET:
		
	if (!mPaused)
		
	{
				((SeedPacket*)aHitResult.mObject)->MouseDown(x, y, theClickCount);
		
	}
			break;
		case GameObjectType::OBJECT_TYPE_NEXT_GARDEN:
		
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
		
	{
			
	mApp->mZenGarden->GotoNextGarden();
		
	}
			else if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
		
	{
			
	mChallenge->TreeOfWisdomNextGarden();
		
	}
		
	mApp->PlaySample(Sexy::SOUND_TAP);
			break;
		case GameObjectType::OBJECT_TYPE_SHOVEL:
		case GameObjectType::OBJECT_TYPE_WATERING_CAN:
		case GameObjectType::OBJECT_TYPE_FERTILIZER:
		case GameObjectType::OBJECT_TYPE_BUG_SPRAY:
		case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
		case GameObjectType::OBJECT_TYPE_CHOCOLATE:
		case GameObjectType::OBJECT_TYPE_GLOVE:
		case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
		case GameObjectType::OBJECT_TYPE_WHEELBARROW:
		case GameObjectType::OBJECT_TYPE_TREE_FOOD:
			PickUpTool(aHitResult.mObjectType);
			break;
		case GameObjectType::OBJECT_TYPE_PLANT:
			((Plant*)aHitResult.mObject)->MouseDown(x, y, theClickCount);
			break;
		default:
			break;
	
	}

	}

	UpdateCursor();
}

void Board::ClearCursor()
{

	if (mAdvice->mDuration > 0)

	{
	
	if (mHelpIndex == AdviceType::ADVICE_PLANT_GRAVEBUSTERS_ON_GRAVES ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_LILYPAD_ON_WATER ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_TANGLEKELP_ON_WATER ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_SEASHROOM_ON_WATER ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_POTATOE_MINE_ON_LILY ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_WRONG_ART_TYPE ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_NEED_POT ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_NOT_PASSED_LINE ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_REPEATERS ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_MELONPULT ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_SUNFLOWER ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_SPIKEWEED ||
		
	mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_KERNELPULT)
	
	{
			ClearAdvice(mHelpIndex);
	
	}

	}


	mCursorObject->mType = SeedType::SEED_NONE;

	mCursorObject->mCursorType = CursorType::CURSOR_TYPE_NORMAL;

	mCursorObject->mSeedBankIndex = -1;

	mCursorObject->mModCardKind = 0;

	mCursorObject->mCoinID = CoinID::COINID_NULL;

	mCursorObject->mDuplicatorPlantID = PlantID::PLANTID_NULL;

	mCursorObject->mCobCannonPlantID = PlantID::PLANTID_NULL;

	mCursorObject->mGlovePlantID = PlantID::PLANTID_NULL;

	mApp->SetCursor(CURSOR_POINTER);

	mChallenge->ClearCursor();


	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER)

	{
	
	SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER);

	}
	else if (mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER || mTutorialState == TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER)

	{
	
	if (!mSeedBank->mSeedPackets[1].CanPickUp())
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER);
	
	}
		else
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
	
	}

	}
	else if (mTutorialState == TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER || mTutorialState == TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER)

	{
	
	if (!mSeedBank->mSeedPackets[1].CanPickUp())
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER);
	
	}
		else
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER);
	
	}

	}
	else if (mTutorialState == TutorialState::TUTORIAL_SHOVEL_DIG)

	{
	
	SetTutorialState(TutorialState::TUTORIAL_SHOVEL_PICKUP);

	}
}

bool Board::CanInteractWithBoardButtons()
{

	// during the process of obtaining a reward, should not interaction with the menu.

	if (mBoardFadeOutCounter >= 0)
	
	return false;


	if (mPaused || mApp->GetDialogCount() > 0)
	
	return false;


	if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL &&
	
	mCursorObject->mCursorType != CursorType::CURSOR_TYPE_HAMMER &&
	
	mCursorObject->mCursorType != CursorType::CURSOR_TYPE_COBCANNON_TARGET)
	
	return false;


	if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING)
	
	return false;


	return mApp->mGameMode == GameMode::GAMEMODE_UPSELL || mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF;
}

void Board::MouseUp(int x, int y, int theClickCount)
{
	Widget::MouseUp(x, y, theClickCount);

	if (mIgnoreMouseUp)

	{
	
	mIgnoreMouseUp = false;
	
	return;

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED && mChallenge->MouseUp(x, y) && theClickCount > 0)
	
	return;


	if (CanInteractWithBoardButtons() && theClickCount > 0)

	{
	
	if (mMenuButton->IsMouseOver() && !mApp->GetDialog(Dialogs::DIALOG_GAME_OVER) && !mApp->GetDialog(Dialogs::DIALOG_LEVEL_COMPLETE))
	
	{
		
	mMenuButton->mIsOver = false;
		
	mMenuButton->mIsDown = false;
			UpdateCursor();
			ClearCursor();
		
	if (mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_COMPLETED)
		
	{
			
	mApp->FinishZenGardenToturial();
		
	}
			else if (mApp->mGameMode != GAMEMODE_CHALLENGE_ZEN_GARDEN && mApp->mGameMode != GAMEMODE_TREE_OF_WISDOM && mApp->mGameMode != GAMEMODE_UPSELL)
		
	{
			
	mApp->PlaySample(Sexy::SOUND_PAUSE);
			
	mApp->DoNewOptions(false);
		
	}
			else
		
	{
			
	mApp->mBoardResult = BoardResult::BOARDRESULT_QUIT;
			
	mApp->DoBackToMain();
		
	}
	
	}
		else if(mStoreButton && mStoreButton->IsMouseOver())
	
	{
		
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
		
	{
				ClearAdviceImmediately();
			
	mApp->mZenGarden->OpenStore();
		
	}
			else if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
		
	{
			
	mChallenge->TreeOfWisdomOpenStore();
		
	}
			else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
		
	{
			
	mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT;
			
	mStoreButton->mBtnNoDraw = true;
			
	mStoreButton->mDisabled = true;
			
	mZombieCountDown = 10;
			
	mZombieCountDownStart = 10;
		
	}
			else if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)
		
	{
			
	mApp->DoBackToMain();
		
	}
	
	}

	}
}

void Board::ShowCoinBank(int theDuration)
{

	mCoinBankFadeCount = theDuration;
}

void Board::Pause(bool thePause)
{

	if (mPaused == thePause)
	
	return;


	mPaused = thePause;

	if (thePause && mApp->mPlayerInfo->mCoins > 0)

	{
		ShowCoinBank();

	}


	if (!thePause || mApp->mGameScene != GameScenes::SCENE_LEVEL_INTRO)

	{
	
	mApp->mSoundSystem->GamePause(thePause);
	
	mApp->mMusic->GameMusicPause(thePause);

	}


	if (thePause && NeedSaveGame())

	{
		TryToSaveGame();

	}
}

int Board::GetGraveStonesCount()
{

	int aCount = 0;


	for (GridItem* aGridItem : mGridItems)

	{
	
	if (aGridItem->mDead)
			continue;
	
	if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE)
	
	{
		
	aCount++;
	
	}

	}


	return aCount;
}

void Board::PickSpecialGraveStone()
{
	GridItem* aPicks[MAX_GRAVE_STONES];

	int aPickCount = 0;

	for (GridItem* aGridItem : mGridItems)

	{
	
	if (aGridItem->mDead)
			continue;
	
	if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE)
	
	{
			PVZP_ASSERT(aPickCount < MAX_GRAVE_STONES);
		
	aPicks[aPickCount] = aGridItem;
		
	aPickCount++;
	
	}

	}


	if (aPickCount > 0)

	{
		PvzpPickFromArray(aPicks, aPickCount)->mGridItemState = GridItemState::GRIDITEM_STATE_GRAVESTONE_SPECIAL;

	}
}

void Board::SpawnZombiesFromPool()
{

	if (mIceTrapCounter > 0)
	
	return;


	int aCount, aZombiePoints;

	if (mLevel == 21 || mLevel == 22 || mLevel == 31 || mLevel == 32)

	{
	
	aCount = 2;
	
	aZombiePoints = 3;

	}
	else if (mLevel == 23 || mLevel == 24 || mLevel == 25 || mLevel == 33 || mLevel == 34 || mLevel == 35)

	{
	
	aCount = 3;
	
	aZombiePoints = 5;

	}
	else

	{
	
	aCount = 3;
	
	aZombiePoints = 7;

	}


	int aGridArrayCount = 0;
	PvzpWeightedGridArray aGridArray[MAX_POOL_GRID_SIZE];

	for (int aGridX = 5; aGridX < MAX_GRID_SIZE_X; aGridX++)

	{
	
	for (int aGridY = 2; aGridY <= 3; aGridY++)
	
	{
		
	aGridArray[aGridArrayCount].mX = aGridX;
		
	aGridArray[aGridArrayCount].mY = aGridY;
		
	aGridArray[aGridArrayCount].mWeight = 10000;
		
	aGridArrayCount++;
			PVZP_ASSERT(aGridArrayCount <= MAX_POOL_GRID_SIZE);
	
	}

	}


	aGridArrayCount = std::max(aGridArrayCount, 0);

	for (int i = 0; i < aCount; i++)

	{
		PvzpWeightedGridArray* aGrid = PvzpPickFromWeightedGridArray(aGridArray, aGridArrayCount);
	
	aGrid->mWeight = 0;

	
	ZombieType aZombieType = PickGraveRisingZombieType();
	
	Zombie* aZombie = AddZombieInRow(aZombieType, aGrid->mY, mCurrentWave);
	
	if (aZombie == nullptr)
	
	{
		
	return;
	
	}

	
	aZombie->RiseFromGrave(aGrid->mX, aGrid->mY);
	
	aZombiePoints -= GetZombieDefinition(aZombieType).mZombieValue;
	
	aZombiePoints = std::max(aZombiePoints, 1);

	}
}

void Board::SetupBungeeDrop(BungeeDropGrid* theBungeeDropGrid)
{
	theBungeeDropGrid->mGridArrayCount = 0;

	for (int aGridX = 4; aGridX < MAX_GRID_SIZE_X; aGridX++)

	{
	
	for (int aGridY = 0; aGridY <= 4; aGridY++)
	
	{
		
	int aCount = theBungeeDropGrid->mGridArrayCount;
			theBungeeDropGrid->mGridArray[aCount].mX = aGridX;
			theBungeeDropGrid->mGridArray[aCount].mY = aGridY;
			theBungeeDropGrid->mGridArray[aCount].mWeight = 10000;
			theBungeeDropGrid->mGridArrayCount++;
			PVZP_ASSERT(static_cast<size_t>(theBungeeDropGrid->mGridArrayCount) <= LENGTH(theBungeeDropGrid->mGridArray));
	
	}

	}
}

void Board::BungeeDropZombie(BungeeDropGrid* theBungeeDropGrid, ZombieType theZombieType)
{
	// [PVZ-MOD] vanilla bungee only drops plain/armored normal zombies; other types leave the
	// dropped zombie stuck in mid-air and the bungee animation broken.
	ZombieType aDropType = theZombieType;
	if (aDropType != ZombieType::ZOMBIE_NORMAL && aDropType != ZombieType::ZOMBIE_TRAFFIC_CONE && aDropType != ZombieType::ZOMBIE_PAIL)
	{
		int aPick = Sexy::Rand(3);
		aDropType = aPick == 0 ? ZombieType::ZOMBIE_NORMAL : (aPick == 1 ? ZombieType::ZOMBIE_TRAFFIC_CONE : ZombieType::ZOMBIE_PAIL);
		std::fprintf(stderr, "[PVZ-MOD] bungee drop type %d -> %d\n", (int)theZombieType, (int)aDropType);
	}
	PvzpWeightedGridArray* aGrid = PvzpPickFromWeightedGridArray(theBungeeDropGrid->mGridArray, theBungeeDropGrid->mGridArrayCount);

	aGrid->mWeight = 1;


	Zombie* aBungeeZombie = AddZombie(ZombieType::ZOMBIE_BUNGEE, mCurrentWave);

	Zombie* aZombie = AddZombie(aDropType, mCurrentWave);
	PVZP_ASSERT(aBungeeZombie && aZombie);


	aBungeeZombie->BungeeDropZombie(aZombie, aGrid->mX, aGrid->mY);
}

void Board::SpawnZombiesFromSky()
{

	if (mIceTrapCounter > 0)
	
	return;


	int aCount, aZombiePoints;

	if (mLevel == 41 || mLevel == 42)

	{
	
	aCount = 2;
	
	aZombiePoints = 3;

	}
	else if (mLevel == 43 || mLevel == 44 || mLevel == 45)

	{
	
	aCount = 3;
	
	aZombiePoints = 5;

	}
	else

	{
	
	aCount = 3;
	
	aZombiePoints = 7;

	}

	BungeeDropGrid aBungeeDropGrid;

	SetupBungeeDrop(&aBungeeDropGrid);

	aCount = std::min(aCount, aBungeeDropGrid.mGridArrayCount);


	if (aBungeeDropGrid.mGridArrayCount == 0 || aCount <= 0)
	
	return;


	for (int i = 0; i < aCount; i++)

	{
	
	ZombieType aZombieType = PickGraveRisingZombieType();
		BungeeDropZombie(&aBungeeDropGrid, aZombieType);
	
	aZombiePoints -= GetZombieDefinition(aZombieType).mZombieValue;
	
	aZombiePoints = std::max(aZombiePoints, 1);

	}
}

void Board::SpawnZombiesFromGraves()
{

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2)
	
	return;


	if (StageHasRoof())

	{
		SpawnZombiesFromSky();

	}
	else if (StageHasPool())

	{
		SpawnZombiesFromPool();
	
	return;

	}

//
	int aZombiePoints = GetGraveStonesCount();

	for (GridItem* aGridItem : mGridItems)

	{
	
	if (aGridItem->mDead)
			continue;
	
	if (aGridItem->mGridItemType != GridItemType::GRIDITEM_GRAVESTONE || aGridItem->mGridItemCounter < 100)
	
	{
			continue;
	
	}
	
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER && Rand(mNumWaves) > mCurrentWave)
	
	{
			continue;
	
	}

	
	ZombieType aZombieType = PickGraveRisingZombieType();
	
	Zombie* aZombie = AddZombie(aZombieType, mCurrentWave);
	
	if (aZombie == nullptr)
	
	{
		
	return;
	
	}

	
	aZombie->RiseFromGrave(aGridItem->mGridX, aGridItem->mGridY);
		/*
	
	aZombiePoints -= GetZombieDefinition(aZombieType).mZombieValue;
	
	if (aZombieType < 1)
	
	{
		
	aZombiePoints = 1;
	
	}
		*/

	}
}

int Board::TotalZombiesHealthInWave(int theWaveIndex)
{

	int aTotalHealth = 0;

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (aZombie->mFromWave == theWaveIndex && !aZombie->mMindControlled && !aZombie->IsDeadOrDying() &&
		
	aZombie->mZombieType != ZombieType::ZOMBIE_BUNGEE && aZombie->mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
	
	{
		
	aTotalHealth += aZombie->mBodyHealth + aZombie->mHelmHealth + aZombie->mShieldHealth * 0.2f + aZombie->mFlyingHealth;
	
	}

	}

	return aTotalHealth;
}

void Board::SpawnZombieWave()
{

	mChallenge->SpawnZombieWave();

	if (mApp->IsBungeeBlitzLevel())

	{
		BungeeDropGrid aBungeeDropGrid;
	
	SetupBungeeDrop(&aBungeeDropGrid);
	
	for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++)
	
	{
		
	ZombieType aZombieType = mZombiesInWave[mCurrentWave][i];
		
	if (aZombieType == ZombieType::ZOMBIE_INVALID)
				break;

		
	if (aZombieType == ZombieType::ZOMBIE_BUNGEE || aZombieType == ZombieType::ZOMBIE_ZAMBONI)
		
	{
			
	AddZombie(aZombieType, mCurrentWave);
		
	}
			else
		
	{
				BungeeDropZombie(&aBungeeDropGrid, aZombieType);
		
	}
	
	}

	}
	else

	{
		PVZP_ASSERT(mCurrentWave >= 0 && mCurrentWave < MAX_ZOMBIE_WAVES && mCurrentWave < mNumWaves);
	
	for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++)
	
	{
		
	ZombieType aZombieType = mZombiesInWave[mCurrentWave][i];
		
	if (aZombieType == ZombieType::ZOMBIE_INVALID)
				break;

		
	if (aZombieType == ZombieType::ZOMBIE_BOBSLED && !CanAddBobSled())
		
	{
			
	for (int i = 0; i < MAX_ZOMBIE_FOLLOWERS; i++)
			
	{
				
	AddZombie(ZombieType::ZOMBIE_NORMAL, mCurrentWave);  // spawn 4 normal zombies instead of the bobsled team
			
	}
		
	}
			else
		
	{
			
	AddZombie(aZombieType, mCurrentWave);
		
	}
	
	}

	}


	if (mCurrentWave == mNumWaves - 1 && !mApp->IsContinuousChallenge())

	{
	
	mRiseFromGraveCounter = 200;

	}

	if (IsFlagWave(mCurrentWave))

	{
	
	mFlagRaiseCounter = FLAG_RAISE_TIME;

	}

	if (mLevel == 60 && mCurrentWave == 10)
	{
		Zombie* aBoss = AddZombie(ZombieType::ZOMBIE_BOSS, mCurrentWave);
		if (aBoss != nullptr)
		{
			aBoss->mBodyHealth *= 3;
			aBoss->mBodyMaxHealth *= 3;
			std::fprintf(stderr, "[PVZ-MOD] 6-10 boss spawned with 3x health\n");
		}
	}

	mCurrentWave++;

	mTotalSpawnedWaves++;
}

void Board::UpdateGameObjects()
{

	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	aPlant->Update();

	}


	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	aZombie->Update();

	}


	for (Projectile* aProjectile : mProjectiles)

	{
	
	if (aProjectile->mDead)
			continue;
	
	aProjectile->Update();

	}


	for (Coin* aCoin : mCoins)

	{
	
	if (aCoin->mDead)
			continue;
	
	aCoin->Update();

	
	// [PVZ-MOD] 阳光自动收集：出现一段时间后自动收走（等价于玩家点了一下）
	
	if (ModConfig::AUTO_COLLECT_SUN > 0 && aCoin->IsSun() && !aCoin->mIsBeingCollected &&
		
	aCoin->mCoinAge >= ModConfig::AUTO_COLLECT_SUN_DELAY)
	
	{
		
	static int sAutoCollectedSunCount = 0;
		
	if (sAutoCollectedSunCount < 8)
		
	{
				++sAutoCollectedSunCount;
				std::fprintf(stderr, "[PVZ-MOD] auto collected sun coin #%d\n", sAutoCollectedSunCount);
		
	}
		
	aCoin->MouseDown(static_cast<int>(aCoin->mPosX), static_cast<int>(aCoin->mPosY), 0);
	
	}

	}


	for (LawnMower* aLawnMower : mLawnMowers)

	{
	
	if (aLawnMower->mDead)
			continue;
	
	aLawnMower->Update();

	}


	mCursorPreview->Update();

	mCursorObject->Update();


	for (int i = 0; i < mSeedBank->mNumPackets; i++)

	{
	
	mSeedBank->mSeedPackets[i].Update();

	}
}

void Board::StopAllZombieSounds()
{

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	aZombie->StopZombieSound();

	}
}

int Board::GetSurvivalFlagsCompleted()
{

	int aWavesPerFlag = GetNumWavesPerFlag();

	int aFlagsCompleted = mChallenge->mSurvivalStage * GetNumWavesPerSurvivalStage() / aWavesPerFlag;

	int aCurrentWave = mCurrentWave;

	if (IsFlagWave(aCurrentWave - 1) && mBoardFadeOutCounter < 0 && !mNextSurvivalStageCounter)

	{
	
	aCurrentWave -= 1;

	}

	return aCurrentWave / aWavesPerFlag + aFlagsCompleted;
}

void Board::SurvivalSaveScore()
{

	if (!mApp->IsSurvivalMode())
	
	return;

	uint32_t aFlagsCompleted = GetSurvivalFlagsCompleted();
	uint32_t& aFlagsRecord = mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()];

	if (aFlagsCompleted > aFlagsRecord)

	{
	
	aFlagsRecord = aFlagsCompleted;
	
	mApp->WriteCurrentUserConfig();

	}
}

void Board::PuzzleSaveStreak()
{

	if (!mApp->IsEndlessIZombie(mApp->mGameMode) && !mApp->IsEndlessScaryPotter(mApp->mGameMode))
	
	return;

	uint32_t aStreak = mChallenge->mSurvivalStage + 1;
	uint32_t& aRecord = mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()];

	if (aStreak > aRecord)

	{
	
	aRecord = aStreak;
	
	mApp->WriteCurrentUserConfig();

	}
}

void Board::ZombiesWon(Zombie* theZombie)
{

	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
	
	return;

	ClearAdvice(AdviceType::ADVICE_NONE);

	mApp->mBoardResult = BoardResult::BOARDRESULT_LOST;


	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (aZombie == theZombie)
			continue;

	
	if (aZombie->GetZombieRect().mX < -50 ||
		
	aZombie->mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
		
	aZombie->mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
	
	{
		
	if ((aZombie->mZombieType == ZombieType::ZOMBIE_GARGANTUAR || aZombie->mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR) &&
			
	aZombie->IsDeadOrDying() && aZombie->mPosX < 140)
		
	{
			
	aZombie->DieNoLoot();
		
	}
	
	}

	}
	SurvivalSaveScore();

	std::string aGameOverMsg;

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)

	{
	
	aGameOverMsg = "[ZOMBIQUARIUM_DEATH_MESSAGE]";

	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)

	{
		std::string aFlagStr = mApp->Pluralize(GetSurvivalFlagsCompleted(), "[ONE_FLAG]", "[COUNT_FLAGS]");
	
	aGameOverMsg = PvzpReplaceString("[LAST_STAND_DEATH_MESSAGE]", "{FLAGS}", aFlagStr);

	}
	else if (mApp->IsEndlessIZombie(mApp->mGameMode) || mApp->IsEndlessScaryPotter(mApp->mGameMode))

	{
	
	aGameOverMsg = PvzpReplaceNumberString("[ENDLESS_PUZZLE_DEATH_MESSAGE]", "{STREAK}", mChallenge->mSurvivalStage);

	}
	else if (mApp->IsIZombieLevel())

	{
	
	aGameOverMsg = "[I_ZOMBIE_DEATH_MESSAGE]";

	}
	else

	{
	
	mApp->mGameScene = GameScenes::SCENE_ZOMBIES_WON;
	
	if (theZombie)  // theZombie can be null when game over is triggered without a zombie
	
	{
			theZombie->WalkIntoHouse();
	
	}

		ClearAdvice(AdviceType::ADVICE_NONE);
	
	mCutScene->StartZombiesWon();
		FreezeEffectsForCutscene(true);
		TutorialArrowRemove();
		UpdateCursor();
	
	return;

	}

	GameOverDialog* aGameOverDialog = new GameOverDialog(aGameOverMsg, true);

	mApp->AddDialog(Dialogs::DIALOG_GAME_OVER, aGameOverDialog);

	mApp->mWidgetManager->SetFocus(aGameOverDialog);


	mApp->mMusic->StopAllMusic();
	StopAllZombieSounds();

	mApp->PlaySample(Sexy::SOUND_LOSEMUSIC);

	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIES_WON, true);
	Reanimation* aReanim = mApp->AddReanimation(-BOARD_OFFSET, 0, MakeRenderOrder(RenderLayer::RENDER_LAYER_SCREEN_FADE, 0, 0), ReanimationType::REANIM_ZOMBIES_WON);

	aReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;

	aReanim->GetTrackInstanceByName("fullscreen")->mTrackColor = Color::Black;

	aReanim->SetFramesForLayer("anim_screen");
}

bool Board::IsFinalScaryPotterStage()
{

	if (!mApp->IsScaryPotterLevel())
	
	return false;


	if (mApp->IsAdventureMode())

	{
	
	return mChallenge->mSurvivalStage == 2;

	}


	return !mApp->IsEndlessScaryPotter(mApp->mGameMode);
}

bool Board::IsFinalSurvivalStage()
{

	if (!mApp->IsSurvivalMode())
	
	return false;


	int aFlags = GetNumWavesPerSurvivalStage() * (mChallenge->mSurvivalStage + 1) / GetNumWavesPerFlag();

	if (mApp->IsSurvivalNormal(mApp->mGameMode))

	{
	
	return aFlags >= 5;

	}

	if (mApp->IsSurvivalHard(mApp->mGameMode))

	{
	
	return aFlags >= 10;

	}


	return false;
}

bool Board::IsLastStandFinalStage()
{

	return mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND && mChallenge->mSurvivalStage == LAST_STAND_FLAGS - 1;
}

bool Board::IsSurvivalStageWithRepick()
{

	return mApp->IsSurvivalMode() && !IsFinalSurvivalStage();
}

bool Board::IsLastStandStageWithRepick()
{

	return mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND && !IsLastStandFinalStage();
}

bool Board::HasLevelAwardDropped()
{

	return mLevelAwardSpawned || mNextSurvivalStageCounter > 0 || mBoardFadeOutCounter >= 0;
}

void Board::UpdateSunSpawning()
{

	if (StageIsNight() ||
		HasLevelAwardDropped() ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE ||
	
	mApp->mGameMode == GameMode::GAMEMODE_UPSELL ||
	
	mApp->mGameMode == GameMode::GAMEMODE_INTRO ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
	
	mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND ||
	
	mApp->IsIZombieLevel() ||
	
	mApp->IsScaryPotterLevel() ||
	
	mApp->IsSquirrelLevel() ||
		HasConveyorBeltSeedBank() ||
	
	mTutorialState == TutorialState::TUTORIAL_SLOT_MACHINE_PULL)
	
	return;


	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER || mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER)

	{
	
	if (mPlants.mSize == 0)
	
	{
		
	return;
	
	}

	}


	mSunCountDown--;

	if (mSunCountDown != 0)
	
	return;


	mNumSunsFallen++;

	mSunCountDown = std::min(SUN_COUNTDOWN_MAX, SUN_COUNTDOWN + mNumSunsFallen * 10) + Rand(SUN_COUNTDOWN_RANGE);
	CoinType aSunType = mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_SUNNY_DAY ? CoinType::COIN_LARGESUN : CoinType::COIN_SUN;

	AddCoin(RandRangeInt(100, 649), 60, aSunType, CoinMotion::COIN_MOTION_FROM_SKY);
}

void Board::NextWaveComing()
{

	if (mCurrentWave + 1 == mNumWaves)

	{
	
	if (!IsSurvivalStageWithRepick() && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_LAST_STAND && !mApp->IsContinuousChallenge())
	
	{
		
	mApp->AddReanimation(0, 30, MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0), ReanimationType::REANIM_FINAL_WAVE);
		
	mFinalWaveSoundCounter = 60;
	
	}

	}


	if (mCurrentWave == 0)

	{
	
	mApp->PlaySample(Sexy::SOUND_AWOOGA);

	}
	else if (mApp->IsWhackAZombieLevel() ? (mCurrentWave == mNumWaves - 1) : IsFlagWave(mCurrentWave))

	{
	
	mApp->PlaySample(Sexy::SOUND_SIREN);

	}
}

void Board::UpdateZombieSpawning()
{

	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL || mApp->mGameMode == GameMode::GAMEMODE_INTRO)
	
	return;


	if (mFinalWaveSoundCounter > 0)

	{
	
	mFinalWaveSoundCounter--;
	
	if (mFinalWaveSoundCounter == 0)
	
	{
		
	mApp->PlaySample(Sexy::SOUND_FINALWAVE);
	
	}

	}


	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER ||
	
	mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER ||
	
	mTutorialState == TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER ||
	
	mTutorialState == TutorialState::TUTORIAL_SLOT_MACHINE_PULL)
	
	return;


	if (HasLevelAwardDropped())
	
	return;


	if (mRiseFromGraveCounter > 0)

	{
	
	mRiseFromGraveCounter--;
	
	if (mRiseFromGraveCounter == 0)
	
	{
			SpawnZombiesFromGraves();
	
	}

	}


	if (mHugeWaveCountDown > 0)

	{
	
	mHugeWaveCountDown--;
	
	if (mHugeWaveCountDown == 0)
	
	{
			ClearAdvice(AdviceType::ADVICE_HUGE_WAVE);
			NextWaveComing();
		
	mZombieCountDown = 1;
	
	}
		else
	
	{
		
	if (mHugeWaveCountDown == 725)
		
	{
			
	mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
		
	}
			else
		
	{
			
	if (mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_DAY_GRASSWALK ||
				
	mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES ||
				
	mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST ||
				
	mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF)
			
	{
				
	if (mHugeWaveCountDown == 400)
				
	{
					
	mApp->mMusic->StartBurst();
				
	}
			
	}
				else if (mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS)
			
	{
				
	if (mHugeWaveCountDown == 700)
				
	{
					
	mApp->mMusic->StartBurst();
				
	}
			
	}
			
	return;
		
	}
	
	}

	}


	if (mChallenge->UpdateZombieSpawning())
	
	return;


	if (mCurrentWave == mNumWaves)

	{
	
	if (IsFinalSurvivalStage())
	
	{
		
	return;
	
	}
	
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
	
	{
		
	return;
	
	}
	
	if (!mApp->IsSurvivalMode() && !mApp->IsContinuousChallenge())
	
	{
		
	return;
	
	}

	}


	mZombieCountDown--;

	if (mCurrentWave == mNumWaves && mApp->IsSurvivalMode())

	{
	
	if (mZombieCountDown == 0)
	
	{
			FadeOutLevel();
	
	}
	
	return;

	}


	if (mZombieCountDown > 200 && mZombieCountDownStart - mZombieCountDown > 400 && TotalZombiesHealthInWave(mCurrentWave - 1) <= mZombieHealthToNextWave)

	{
	
	mZombieCountDown = 200;

	}

	if (mZombieCountDown == 5)

	{
	
	if (IsFlagWave(mCurrentWave))
	
	{
			ClearAdviceImmediately();
			DisplayAdviceAgain("[ADVICE_HUGE_WAVE]", MessageStyle::MESSAGE_STYLE_HUGE_WAVE, AdviceType::ADVICE_HUGE_WAVE);
		
	mHugeWaveCountDown = 750;
		
	return;
	
	}
		NextWaveComing();

	}

	if (mZombieCountDown == 0)

	{
		SpawnZombieWave();
	
	mZombieHealthWaveStart = TotalZombiesHealthInWave(mCurrentWave - 1);

	
	if (mCurrentWave == mNumWaves && mApp->IsSurvivalMode())
	
	{
		
	mZombieHealthToNextWave = 0;
		
	mZombieCountDown = ZOMBIE_COUNTDOWN_BEFORE_REPICK + 1;
	
	}
		else if (IsFlagWave(mCurrentWave) && !(mApp->IsWallnutBowlingLevel() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND))
	
	{
		
	mZombieHealthToNextWave = 0;
		
	mZombieCountDown = ZOMBIE_COUNTDOWN_BEFORE_FLAG;
	
	}
		else
	
	{
		
	mZombieHealthToNextWave = RandRangeFloat(0.5f, 0.65f) * mZombieHealthWaveStart;
		
	if (mApp->IsAdventureMode() && mLevel == 50)
		
	{
			
	mZombieCountDown = 1800;
		
	}
		else if (mApp->IsLittleTroubleLevel() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
		
	{
			
	mZombieCountDown = 750;
		
	}
			else
		
	{
			
	mZombieCountDown = ZOMBIE_COUNTDOWN + Rand(ZOMBIE_COUNTDOWN_RANGE);
		
	}
	
	}
	
	mZombieCountDownStart = mZombieCountDown;

	}
}

void Board::UpdateIce()
{

	for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)

	{
	
	if (mIceTimer[aRow])
	
	{
		
	mIceTimer[aRow]--;
			PvzpParticleSystem* aParticleIce = mApp->ParticleTryToGet(mIceParticleID[aRow]);
		
	if (mIceTimer[aRow] == 0)
		
	{
			
	mIceMinX[aRow] = BOARD_ICE_START;
			
	if (aParticleIce)
			
	{
				
	aParticleIce->ParticleSystemDie();
			
	}
		
	}
			else
		
	{
			
	float aPosX = mIceMinX[aRow];
			
	float aPosY = GridToPixelY(8, aRow);
			
	if (aParticleIce)
			
	{
				
	aParticleIce->SystemMove(aPosX, aPosY);
			
	}
				else
			
	{
				
	int aRenderPosition = MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, aRow, 3);
				
	aParticleIce = mApp->AddPvzpParticle(aPosX, aPosY, aRenderPosition, ParticleEffect::PARTICLE_ICE_SPARKLE);
				
	mIceParticleID[aRow] = mApp->ParticleGetID(aParticleIce);
			
	}
		
	}

		
	int anAlpha = std::clamp(mIceTimer[aRow] / 10, 0, 255);
		
	aParticleIce->OverrideColor(nullptr, Color(255, 255, 255, anAlpha));
	
	}

	}
}

void Board::UpdateProgressMeter()
{

	if (mApp->IsFinalBossLevel())

	{
	
	Zombie* aBoss = GetBossZombie();
	
	if (aBoss && !aBoss->IsDeadOrDying())
	
	{
		
	mProgressMeterWidth = 150 * (aBoss->mBodyMaxHealth - aBoss->mBodyHealth) / aBoss->mBodyMaxHealth;
	
	}
		else
	
	{
		
	mProgressMeterWidth = 150;
	
	}

	}
	else if (mCurrentWave != 0)

	{
	
	if (mFlagRaiseCounter > 0)
		
	mFlagRaiseCounter--;

	
	int aTotalWidth = 150;  // total meter length distributed across the waves
	
	int aNumWavesPerFlag = GetNumWavesPerFlag();
	
	bool aHasFlags = ProgressMeterHasFlags();  // flag waves occupy extra meter length when flags are drawn
	
	if (aHasFlags)
	
	{
		
	aTotalWidth -= 12 * mNumWaves / aNumWavesPerFlag;
	
	}

	
	int aWaveLength = aTotalWidth / (mNumWaves - 1);
	
	int aCurrentWaveLength = (mCurrentWave - 1) * aTotalWidth / (mNumWaves - 1);
	
	int aNextWaveLength = mCurrentWave * aTotalWidth / (mNumWaves - 1);
	
	if (aHasFlags)
	
	{
		
	int anExtraLength = mCurrentWave / aNumWavesPerFlag * 12;  // add back the flag length of completed flag waves
		
	aCurrentWaveLength += anExtraLength;
		
	aNextWaveLength += anExtraLength;
	
	}

	
	float aFraction = (mZombieCountDownStart - mZombieCountDown) / static_cast<float>(mZombieCountDownStart);
	
	if (mZombieHealthToNextWave != -1)
	
	{
		
	int aHealthCurrent = TotalZombiesHealthInWave(mCurrentWave - 1);
		
	// damage that must be dealt to this wave to trigger the next wave
		
	int aDamageTarget = mZombieHealthWaveStart - mZombieHealthToNextWave;
		
	if (aDamageTarget < 1)
		
	{
			
	aDamageTarget = 1;
		
	}
		
	// health fraction = damage dealt to this wave / damage needed to trigger the next wave
		
	float aHealthFraction = (aDamageTarget - aHealthCurrent + mZombieHealthToNextWave) / static_cast<float>(aDamageTarget);
		
	aFraction = std::max(aHealthFraction, aFraction);
	
	}

	
	int aLength = std::clamp(aCurrentWaveLength + FloatRoundToInt((aNextWaveLength - aCurrentWaveLength) * aFraction), 1, 150);
	
	int aDelta = aLength - mProgressMeterWidth;
	
	// adjust every 20cs, or every 5cs when more than a wave length behind
	
	if ((aDelta > aWaveLength && (mMainCounter % 5 == 0)) || (aDelta > 0 && (mMainCounter % 20 == 0)))
	
	{
		
	mProgressMeterWidth++;
	
	}

	}
}

void Board::UpdateTutorial()
{

	if (mTutorialTimer > 0)
	
	mTutorialTimer--;


	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER && mTutorialTimer == 0)

	{
		DisplayAdvice("[ADVICE_CLICK_PEASHOOTER]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_NONE);
		TutorialArrowShow(mSeedBank->mX + mSeedBank->mSeedPackets[0].mX, mSeedBank->mY + mSeedBank->mSeedPackets[0].mY);
	
	mTutorialTimer = -1;

	}
	else if (mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER ||
	
	mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER ||
	
	mTutorialState == TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER)

	{
	
	if (mTutorialTimer == 0)
	
	{
			DisplayAdvice("[ADVICE_PLANT_SUNFLOWER2]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2, AdviceType::ADVICE_NONE);
		
	mTutorialTimer = -1;
	
	}
		else if (mZombieCountDown == 750 && mCurrentWave == 0)
	
	{
			DisplayAdvice("[ADVICE_PLANT_SUNFLOWER3]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2, AdviceType::ADVICE_NONE);
	
	}

	}
	else if (mTutorialState == TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER ||
	
	mTutorialState == TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER ||
	
	mTutorialState == TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER)

	{
	
	if (mTutorialTimer == 0)
	
	{
			DisplayAdvice("[ADVICE_PLANT_SUNFLOWER5]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER, AdviceType::ADVICE_PLANT_SUNFLOWER5);
		
	mTutorialTimer = -1;
	
	}

	}


	if (mApp->IsFirstTimeAdventureMode() && mLevel >= 3 && mLevel != 5 && mLevel <= 7 && mTutorialState == TutorialState::TUTORIAL_OFF &&
	
	mCurrentWave >= 5 && !gShownMoreSunTutorial && mSeedBank->mSeedPackets[1].CanPickUp() && CountPlantByType(SeedType::SEED_SUNFLOWER) < 3)

	{
		PVZP_ASSERT(!ChooseSeedsOnCurrentLevel());
		DisplayAdvice("[ADVICE_PLANT_SUNFLOWER4]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER_STAY, AdviceType::ADVICE_NONE);
		gShownMoreSunTutorial = true;
	
	SetTutorialState(TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER);
	
	mTutorialTimer = 500;

	}
}

void Board::SetTutorialState(TutorialState theTutorialState)
{
	switch (theTutorialState)

	{
	case TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER:
	
	if (mPlants.mSize == 0)
	
	{
		
	float aPosX = mSeedBank->mX + mSeedBank->mSeedPackets[0].mX;
		
	float aPosY = mSeedBank->mY + mSeedBank->mSeedPackets[0].mY;
			TutorialArrowShow(aPosX, aPosY);
			DisplayAdvice("[ADVICE_CLICK_SEED_PACKET]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_NONE);
	
	}
		else
	
	{
			DisplayAdvice("[ADVICE_ENOUGH_SUN]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_NONE);
		
	mTutorialTimer = 400;
	
	}
		break;

	case TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER:
	
	mTutorialTimer = -1;
		TutorialArrowRemove();
	
	if (mPlants.mSize == 0)
	
	{
			DisplayAdvice("[ADVICE_CLICK_ON_GRASS]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_NONE);
	
	}
		else
	
	{
			ClearAdvice(AdviceType::ADVICE_NONE);
	
	}
		break;

	case TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER:
		DisplayAdvice("[ADVICE_PLANTED_PEASHOOTER]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY, AdviceType::ADVICE_NONE);
	
	mSunCountDown = 400;
		break;

	case TutorialState::TUTORIAL_LEVEL_1_COMPLETED:
		DisplayAdvice("[ADVICE_ZOMBIE_ONSLAUGHT]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1, AdviceType::ADVICE_NONE);
	
	mZombieCountDown = 99;
	
	mZombieCountDownStart = mZombieCountDown;
		break;

	case TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER:
	case TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER:
		TutorialArrowShow(mSeedBank->mX + mSeedBank->mSeedPackets[1].mX, mSeedBank->mY + mSeedBank->mSeedPackets[1].mY);
		break;

	case TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER:
	case TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER:
	case TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER:
	case TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER:
		TutorialArrowRemove();
		break;

	case TutorialState::TUTORIAL_LEVEL_2_COMPLETED:
	
	if (mCurrentWave == 0)
	
	{
		
	mZombieCountDown = 999;
		
	mZombieCountDownStart = mZombieCountDown;
	
	}
		break;

	case TutorialState::TUTORIAL_SLOT_MACHINE_PULL:
		DisplayAdvice("[ADVICE_SLOT_MACHINE_PULL]", MessageStyle::MESSAGE_STYLE_SLOT_MACHINE, AdviceType::ADVICE_SLOT_MACHINE_PULL);
		break;

	case TutorialState::TUTORIAL_SLOT_MACHINE_COMPLETED:
		ClearAdvice(AdviceType::ADVICE_SLOT_MACHINE_PULL);
		break;

	case TutorialState::TUTORIAL_SHOVEL_PICKUP:

	{
		DisplayAdvice("[ADVICE_CLICK_SHOVEL]", MessageStyle::MESSAGE_STYLE_HINT_STAY, AdviceType::ADVICE_NONE);
		Rect aShovelButtonRect = GetShovelButtonRect();
	
	int aPosX = aShovelButtonRect.mX + aShovelButtonRect.mWidth / 2 - 25;
	
	int aPosY = aShovelButtonRect.mY + aShovelButtonRect.mHeight - 65;
		TutorialArrowShow(aPosX, aPosY);
		break;

	}

	case TutorialState::TUTORIAL_SHOVEL_DIG:
		DisplayAdvice("[ADVICE_CLICK_PLANT]", MessageStyle::MESSAGE_STYLE_HINT_STAY, AdviceType::ADVICE_NONE);
		TutorialArrowRemove();
		break;

	case TutorialState::TUTORIAL_SHOVEL_KEEP_DIGGING:
		DisplayAdvice("[ADVICE_KEEP_DIGGING]", MessageStyle::MESSAGE_STYLE_HINT_STAY, AdviceType::ADVICE_NONE);
		break;

	case TutorialState::TUTORIAL_SHOVEL_COMPLETED:
		ClearAdvice(AdviceType::ADVICE_NONE);
	
	mCutScene->mCutsceneTime = 1500;
	
	mCutScene->mCrazyDaveDialogStart = 2410;
		break;

	default:
		break;

	}


	mTutorialState = theTutorialState;
}

void Board::UpdateGame()
{
	UpdateGameObjects();

	if (StageHasFog() && mFogBlownCountDown > 0)

	{
	
	float aMaxFogOffset = 1065.0f - LeftFogColumn() * 80.0f;
	
	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
	
	{
		
	mFogOffset = PvzpAnimateCurveFloat(200, 0, mFogBlownCountDown, aMaxFogOffset, 0, PvzpCurves::CURVE_EASE_OUT);
	
	}
		else if (mFogBlownCountDown < 2000)
	
	{
		
	mFogOffset = PvzpAnimateCurveFloat(2000, 0, mFogBlownCountDown, aMaxFogOffset, 0, PvzpCurves::CURVE_EASE_OUT);
	
	}
		else if (mFogOffset < aMaxFogOffset)
	
	{
		
	mFogOffset = PvzpAnimateCurveFloat(-5, aMaxFogOffset, mFogOffset * 1.1f, 0, aMaxFogOffset, PvzpCurves::CURVE_LINEAR);
	
	}

	}


	if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mCutScene->ShouldRunUpsellBoard())
	
	return;


	mMainCounter++;
	UpdateSunSpawning();
	UpdateZombieSpawning();
	UpdateIce();

	if (mIceTrapCounter > 0)

	{
	
	mIceTrapCounter--;
	
	if (mIceTrapCounter == 0)
	
	{
			PvzpParticleSystem* aPoolSparklyParticle = mApp->ParticleTryToGet(mPoolSparklyParticleID);
		
	if (aPoolSparklyParticle)
		
	{
			
	aPoolSparklyParticle->mDontUpdate = false;
		
	}
	
	}

	}


	if (mFogBlownCountDown > 0)

	{
	
	mFogBlownCountDown--;

	}


	if (mMainCounter == 1 && mApp->IsFirstTimeAdventureMode())

	{
	
	if (mLevel == 1)
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER);
	
	}
		else if (mLevel == 2)
	
	{
		
	SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
			DisplayAdvice("[ADVICE_PLANT_SUNFLOWER1]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2, AdviceType::ADVICE_NONE);
		
	mTutorialTimer = 500;
	
	}

	}

	UpdateProgressMeter();
}

void Board::UpdateModDebugPanel()
{

	if (ModConfig::DEBUG_PANEL <= 0)
	
	return;


	if (mModDebugInvincible)

	{
	
	for (Plant* aPlant : mPlants)
	
	{
		
	if (!aPlant->mDead && aPlant->mPlantMaxHealth > 0)
			
	aPlant->mPlantHealth = aPlant->mPlantMaxHealth;
	
	}

	}


	if (mModDebugInstantReload && mSeedBank != nullptr)

	{
	
	for (int i = 0; i < mSeedBank->mNumPackets && i < SEEDBANK_MAX; ++i)
	
	{
		
	SeedPacket& aPacket = mSeedBank->mSeedPackets[i];
		
	if (aPacket.mRefreshing)
		
	{
			
	aPacket.mRefreshCounter = 0;
			
	aPacket.mRefreshing = false;
			
	aPacket.mActive = true;
		
	}
	
	}

	}
}

void Board::DrawModDebugPanel(Graphics* g)
{

	static const char* sZombieNames[] = {
		"NORMAL", "FLAG", "CONE", "POLEVAULT", "PAIL", "NEWSPAPER", "DOOR", "FOOTBALL"

	};

	int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;

	int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;

	int aGridX = PixelToGridX(aMouseX, aMouseY);

	int aGridY = PixelToGridY(aMouseX, aMouseY);

	g->SetColor(Color(0, 0, 0, 190));
	g->FillRect(Rect(6, 246, 400, 160));

	char aLine[256];
	PvzpDrawString(g, "DEBUG PANEL  (F1 hide)", 12, 250, Sexy::FONT_HOUSEOFTERROR16, Color(255, 230, 80), DrawStringJustification::DS_ALIGN_LEFT);

	std::snprintf(aLine, sizeof(aLine), "Sun %d  Lvl %d  Plants %d  Zombies %d",
	
	mSunMoney, mLevel, (int)mPlants.mSize, (int)mZombies.mSize);
	PvzpDrawString(g, aLine, 12, 266, Sexy::FONT_HOUSEOFTERROR16, Color::White, DrawStringJustification::DS_ALIGN_LEFT);


	if (aGridX >= 0 && aGridX < MAX_GRID_SIZE_X && aGridY >= 0 && aGridY < MAX_GRID_SIZE_Y)

	{
		std::snprintf(aLine, sizeof(aLine), "Mouse (%d,%d)  cell (%d,%d)", aMouseX, aMouseY, aGridX, aGridY);
		PvzpDrawString(g, aLine, 12, 282, Sexy::FONT_HOUSEOFTERROR16, Color(180, 230, 255), DrawStringJustification::DS_ALIGN_LEFT);

	
	Plant* aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ANY);
	
	if (aPlant != nullptr)
	
	{
		
	const char* aName = GetPlantDefinition(aPlant->mSeedType).mPlantName;
			std::snprintf(aLine, sizeof(aLine), "Plant: %s  hp %d/%d", aName, aPlant->mPlantHealth, aPlant->mPlantMaxHealth);
	
	}
		else
	
	{
			std::snprintf(aLine, sizeof(aLine), "Plant: (empty)");
	
	}
		PvzpDrawString(g, aLine, 12, 298, Sexy::FONT_HOUSEOFTERROR16, Color(180, 255, 180), DrawStringJustification::DS_ALIGN_LEFT);

	}
	else

	{
		std::snprintf(aLine, sizeof(aLine), "Mouse (%d,%d)  outside lawn", aMouseX, aMouseY);
		PvzpDrawString(g, aLine, 12, 282, Sexy::FONT_HOUSEOFTERROR16, Color(180, 230, 255), DrawStringJustification::DS_ALIGN_LEFT);
		std::snprintf(aLine, sizeof(aLine), "Plant: -");
		PvzpDrawString(g, aLine, 12, 298, Sexy::FONT_HOUSEOFTERROR16, Color(180, 255, 180), DrawStringJustification::DS_ALIGN_LEFT);

	}

	std::snprintf(aLine, sizeof(aLine), "Spawn: %s  (F4 next)", sZombieNames[mModDebugSpawnType % 8]);
	PvzpDrawString(g, aLine, 12, 314, Sexy::FONT_HOUSEOFTERROR16, Color(255, 220, 160), DrawStringJustification::DS_ALIGN_LEFT);

	std::snprintf(aLine, sizeof(aLine), "Instant reload: %s   Invincible: %s",
	
	mModDebugInstantReload ? "ON" : "OFF", mModDebugInvincible ? "ON" : "OFF");
	PvzpDrawString(g, aLine, 12, 330, Sexy::FONT_HOUSEOFTERROR16, Color(255, 220, 160), DrawStringJustification::DS_ALIGN_LEFT);

	PvzpDrawString(g, "F2 +1000 sun   F3 spawn   F5 clear zombies", 12, 346, Sexy::FONT_HOUSEOFTERROR16, Color(220, 220, 220), DrawStringJustification::DS_ALIGN_LEFT);
	PvzpDrawString(g, "F6 reload   F7 invincible   F8 win", 12, 362, Sexy::FONT_HOUSEOFTERROR16, Color(220, 220, 220), DrawStringJustification::DS_ALIGN_LEFT);
}

void Board::Update()
{

	UpdateModDebugPanel();


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_BIGCABBAGE=1 �?200 帧让第一株卷心菜投手投大卷心�?
	if (SDL_getenv("PVZ_MOD_TEST_BIGCABBAGE") != nullptr)

	{
	
	static int sBigCabbageFrame = 0;
		++sBigCabbageFrame;
	
	if (sBigCabbageFrame == 200)
	
	{
		
	for (Plant* aPlant : mPlants)
		
	{
			
	if (aPlant != nullptr && !aPlant->mDead && aPlant->mSeedType == SeedType::SEED_CABBAGEPULT)
			
	{
					std::fprintf(stderr, "[PVZ-MOD] test big cabbage trigger\n");
					ModFireBigCabbage(aPlant);
					break;
			
	}
		
	}
	
	}

	}


	// 改版调试：自动发射阳光弹（自动化测试用，正常游戏不触发）

	if (SDL_getenv("PVZ_MOD_AUTO_SUNSHOT") != nullptr)

	{
	
	static Board* sAutoBoard = nullptr;
	
	static int sAutoFrames = 0;
	
	if (sAutoBoard != this) { sAutoBoard = this; sAutoFrames = 0; }
	
	if (++sAutoFrames % 90 == 0 && mSunMoney >= ModConfig::SUNFLOWER_SUNSHOT_COST)
	
	{
		
	for (Plant* aPlant : mPlants)
		
	{
			
	if (!aPlant->mDead && aPlant->mSeedType == SeedType::SEED_SUNFLOWER)
			
	{
					ModFireSunflowerSunShot(aPlant);
					break;
			
	}
		
	}
	
	}

	}

	
	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_LILYPAD=1 时自动结束选卡界面（泳池关测试用）

	if ((SDL_getenv("PVZ_MOD_TEST_LILYPAD") != nullptr || SDL_getenv("PVZ_MOD_TEST_TANGLEKELP") != nullptr) &&
	
	mCutScene != nullptr && mCutScene->mSeedChoosing)

	{
	
	mCutScene->EndSeedChooser();
		std::fprintf(stderr, "[PVZ-MOD] test lilypad: seed chooser skipped\n");

	}


	// [PVZ-MOD] 改版测试：PVZ_MOD_TEST_SQUASH=1 开打后把第 3 张卡换成窝瓜（验证砸完回卡）

	if (SDL_getenv("PVZ_MOD_TEST_SQUASH") != nullptr)

	{
	
	static bool sSquashTestPacketDone = false;
	
	if (!sSquashTestPacketDone && mSeedBank->mNumPackets >= 1 && mMainCounter > 30)
	
	{
			sSquashTestPacketDone = true;
		
	int aIndex = mSeedBank->mNumPackets - 1;
		
	SeedPacket& aPacket = mSeedBank->mSeedPackets[aIndex];
		
	aPacket.SetPacketType(SeedType::SEED_SQUASH);
		
	aPacket.WasPlanted();
			std::fprintf(stderr, "[PVZ-MOD] squash test: packet #%d of %d -> squash (cooling, refresh time %d)\n",
			
	aIndex + 1, mSeedBank->mNumPackets, aPacket.mRefreshTime);
	
	}

	}


	// [PVZ-MOD] 改版测试：墓碑被吞掉之后，在回血地砖那一格放一株受伤的向日葵，观察回血

	if (SDL_getenv("PVZ_MOD_TEST_GRAVEBUSTER") != nullptr && mMainCounter > 700)

	{
	
	static bool sHealTestPlanted = false;
	
	if (!sHealTestPlanted && GetGraveStoneAt(3, 2) == nullptr)
	
	{
			sHealTestPlanted = true;
		
	Plant* aTestPlant = AddPlant(3, 2, SeedType::SEED_SUNFLOWER);
		
	if (aTestPlant != nullptr)
		
	{
			
	aTestPlant->mPlantHealth = 100;
				std::fprintf(stderr, "[PVZ-MOD] grave buster test: sunflower on the heal tile at 100/%d hp\n",
				
	aTestPlant->mPlantMaxHealth);
		
	}
	
	}

	}

	PvzpHesitationBracket aHesitation("Board::Update");

	Widget::Update();
	MarkDirty();


	mBoardUpdateCounter++;

	mCutScene->Update();
	UpdateMousePosition();

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	mApp->mZenGarden->ZenGardenUpdate();

	}

	if (IsScaryPotterDaveTalking())

	{
	
	mApp->UpdateCrazyDave();

	}


	if (mPaused)

	{
	
	mChallenge->Update();
	
	mCursorPreview->mVisible = false;
	
	mCursorObject->mVisible = false;
	
	return;

	}

	// [PVZ-MOD] 隐藏突袭：暂停结束后才推进计时与刷怪
	ModUpdateHiddenAmbush();


	bool aDisabled = !CanInteractWithBoardButtons() || mIgnoreMouseUp;

	if (!mMenuButton->mBtnNoDraw)

	{
	
	mMenuButton->mDisabled = aDisabled;

	}

	mMenuButton->Update();

	if (mStoreButton)

	{
	
	mStoreButton->mDisabled = aDisabled;
	
	mStoreButton->Update();

	}


	mApp->mEffectSystem->Update();

	mAdvice->Update();
	UpdateTutorial();


	if (mCobCannonCursorDelayCounter > 0)

	{
	
	mCobCannonCursorDelayCounter--;

	}

	if (mOutOfMoneyCounter > 0)

	{
	
	mOutOfMoneyCounter--;

	}

	if (mShakeCounter > 0)

	{
	
	mShakeCounter--;
	
	if (mShakeCounter == 0)
	
	{
		
	mX = 0;
		
	mY = 0;
	
	}
		else
	
	{
		
	if (!Rand(3))
		
	{
			
	mShakeAmountX = -mShakeAmountX;
		
	}
		
	mX = PvzpAnimateCurve(12, 0, mShakeCounter, 0, mShakeAmountX, PvzpCurves::CURVE_BOUNCE);
		
	mY = PvzpAnimateCurve(12, 0, mShakeCounter, 0, mShakeAmountY, PvzpCurves::CURVE_BOUNCE);
	
	}

	}

	if (mCoinBankFadeCount > 0 && mApp->GetDialog(Dialogs::DIALOG_PURCHASE_PACKET_SLOT) == nullptr)

	{
	
	mCoinBankFadeCount--;

	}
	UpdateLayers();


	if (mTimeStopCounter > 0)
	
	return;


	mEffectCounter++;

	if (StageHasPool() && !mIceTrapCounter && mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON && !mCutScene->IsSurvivalRepick())

	{
	
	mApp->mPoolEffect->mPoolCounter++;

	}

	if (mBackground == BackgroundType::BACKGROUND_3_POOL && mPoolSparklyParticleID == ParticleSystemID::PARTICLESYSTEMID_NULL)

	{
	
	int aRenderPosition = MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, 2, 0);
		PvzpParticleSystem* aPoolParticle = mApp->AddPvzpParticle(450, 295, aRenderPosition, ParticleEffect::PARTICLE_POOL_SPARKLY);
	
	mPoolSparklyParticleID = mApp->ParticleGetID(aPoolParticle);

	}

	UpdateGridItems();
	UpdateFwoosh();
	UpdateGame();
	UpdateFog();

	mChallenge->Update();
	UpdateLevelEndSequence();

	mPrevMouseX = mApp->mWidgetManager->mLastMouseX;

	mPrevMouseY = mApp->mWidgetManager->mLastMouseY;
}

void Board::UpdateLayers()
{

	if (mWidgetManager)

	{
	
	mWidgetManager->MarkAllDirty();

	
	for (DialogList::iterator anIter = mApp->mDialogList.begin(); anIter != mApp->mDialogList.end(); ++anIter)
	
	{
			Dialog* aDialog = *anIter;
		
	mWidgetManager->BringToFront(aDialog);
		
	aDialog->MarkDirty();
	
	}

	}
}

bool Board::RowCanHaveZombies(int theRow)
{

	if (theRow < 0 || theRow >= MAX_GRID_SIZE_Y)
	
	return false;


	return (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED && theRow <= 4) || mPlantRow[theRow] != PlantRowType::PLANTROW_DIRT;
}

int Board::GetIceZPos(int theRow)
{

	return MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, theRow, 2);
}

void Board::DrawIce(Graphics* g, int theGridY)
{

	int aPosY = GridToPixelY(8, theGridY) + 20;

	int aHeight = Sexy::IMAGE_ICE->GetHeight();

	int aWidth = Sexy::IMAGE_ICE->GetWidth();

	int anAlpha = std::clamp(255 * mIceTimer[theGridY] / 10, 0, 255);

	if (anAlpha < 255)

	{
		g->SetColorizeImages(true);
		g->SetColor(Color(255, 255, 255, anAlpha));

	}


	int aBeginningX = mIceMinX[theGridY] + 13, aDeltaX;

	for (int aPosX = aBeginningX; aPosX < BOARD_WIDTH; aPosX += aDeltaX)

	{
	
	if (aPosX == aBeginningX)
	
	{
		
	aDeltaX = (BOARD_WIDTH - aBeginningX) % aWidth;
		
	if (!aDeltaX) aDeltaX = aWidth;
	
	}
		else aDeltaX = aWidth;
		Rect aRepeatSrcRect(aWidth - aDeltaX, 0, aDeltaX, aHeight);
		Rect aRepeatDstRect(aPosX, aPosY, aDeltaX, aHeight);
		g->DrawImage(Sexy::IMAGE_ICE, aRepeatDstRect, aRepeatSrcRect);

	}
	g->DrawImage(Sexy::IMAGE_ICE_CAP, mIceMinX[theGridY], aPosY);
	g->SetColorizeImages(false);
}

void Board::DrawBackdrop(Graphics* g)
{
	Image* aBgImage = nullptr;
	switch (mBackground)

	{
	case BackgroundType::BACKGROUND_1_DAY:			
	aBgImage = Sexy::IMAGE_BACKGROUND1;						break;
	case BackgroundType::BACKGROUND_2_NIGHT:		
	aBgImage = Sexy::IMAGE_BACKGROUND2;						break;
	case BackgroundType::BACKGROUND_3_POOL:			
	aBgImage = Sexy::IMAGE_BACKGROUND3;						break;
	case BackgroundType::BACKGROUND_4_FOG:			
	aBgImage = Sexy::IMAGE_BACKGROUND4;						break;
	case BackgroundType::BACKGROUND_5_ROOF:			
	aBgImage = Sexy::IMAGE_BACKGROUND5;						break;
	case BackgroundType::BACKGROUND_6_BOSS:			
	aBgImage = Sexy::IMAGE_BACKGROUND6BOSS;					break;
	case BackgroundType::BACKGROUND_MUSHROOM_GARDEN:
	aBgImage = Sexy::IMAGE_BACKGROUND_MUSHROOMGARDEN;		break;
	case BackgroundType::BACKGROUND_GREENHOUSE:		
	aBgImage = Sexy::IMAGE_BACKGROUND_GREENHOUSE;			break;
	case BackgroundType::BACKGROUND_ZOMBIQUARIUM:	
	aBgImage = Sexy::IMAGE_AQUARIUM1;						break;
	case BackgroundType::BACKGROUND_TREEOFWISDOM:	
	aBgImage = nullptr;										break;
	default:											PVZP_ASSERT(false);											break;

	}


	if (mLevel == 1 && mApp->IsFirstTimeAdventureMode())

	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND1UNSODDED, -BOARD_OFFSET, 0);
	
	int aWidth = PvzpAnimateCurve(0, 1000, mSodPosition, 0, Sexy::IMAGE_SOD1ROW->GetWidth(), PvzpCurves::CURVE_LINEAR);
		Rect aSrcRect(0, 0, aWidth, Sexy::IMAGE_SOD1ROW->GetHeight());
		g->DrawImage(Sexy::IMAGE_SOD1ROW, 239 - BOARD_OFFSET, 265, aSrcRect);

	}
	else if (((mLevel == 2 || mLevel == 3) && mApp->IsFirstTimeAdventureMode()) || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RESODDED)

	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND1UNSODDED, -BOARD_OFFSET, 0);
		g->DrawImage(Sexy::IMAGE_SOD1ROW, 239 - BOARD_OFFSET, 265);
	
	int aWidth = PvzpAnimateCurve(0, 1000, mSodPosition, 0, Sexy::IMAGE_SOD3ROW->GetWidth(), PvzpCurves::CURVE_LINEAR);
		Rect aSrcRect(0, 0, aWidth, Sexy::IMAGE_SOD3ROW->GetHeight());
		g->DrawImage(Sexy::IMAGE_SOD3ROW, 235 - BOARD_OFFSET, 149, aSrcRect);

	}
	else if (mLevel == 4 && mApp->IsFirstTimeAdventureMode())

	{
		g->DrawImage(Sexy::IMAGE_BACKGROUND1UNSODDED, -BOARD_OFFSET, 0);
		g->DrawImage(Sexy::IMAGE_SOD3ROW, 235 - BOARD_OFFSET, 149);
	
	int aWidth = PvzpAnimateCurve(0, 1000, mSodPosition, 0, 773, PvzpCurves::CURVE_LINEAR);
		Rect aSrcRect(232, 0, aWidth, Sexy::IMAGE_BACKGROUND1->GetHeight());
		g->DrawImage(Sexy::IMAGE_BACKGROUND1, 232 - BOARD_OFFSET, 0, aSrcRect);

	}
	else if (aBgImage)

	{
	
	if (aBgImage == Sexy::IMAGE_BACKGROUND_MUSHROOMGARDEN || aBgImage == Sexy::IMAGE_BACKGROUND_GREENHOUSE || aBgImage == Sexy::IMAGE_AQUARIUM1)
	
	{
			g->DrawImage(aBgImage, 0, 0);
	
	}
		else
	
	{
			g->DrawImage(aBgImage, -BOARD_OFFSET, 0);
	
	}

	}


	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)

	{
		DrawHouseDoorBottom(g);

	}

	if (StageHasPool())

	{
	
	mApp->mPoolEffect->PoolEffectDraw(g, StageIsNight());

	}

	if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER)

	{
		Graphics aClipG(*g);
	
	aClipG.SetColorizeImages(true);
	
	aClipG.SetColor(GetFlashingColor(mMainCounter, 75));
	
	aClipG.DrawImage(Sexy::IMAGE_SOD1ROW, 239 - BOARD_OFFSET, 265);
	
	aClipG.SetColorizeImages(false);

	}

	mChallenge->DrawBackdrop(g);

	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && StageHasGraveStones())

	{
		g->DrawImage(Sexy::IMAGE_NIGHT_GRAVE_GRAPHIC, 1092, 40);

	}
}

bool RenderItemSortFunc(const RenderItem& theItem1, const RenderItem& theItem2)
{

	if (theItem1.mZPos == theItem2.mZPos)

	{
	
	return theItem1.mGameObject < theItem2.mGameObject;

	}


	return theItem1.mZPos < theItem2.mZPos;
}

void Board::AddBossRenderItem(RenderItem* theRenderList, int& theCurRenderItem, Zombie* theBossZombie)
{
	PVZP_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);

	int aBackLegRow = 1;

	int aFrontLegRow = 3;

	int aBackArmRow = 4;

	if (theBossZombie->IsDeadOrDying())

	{
	
	aBackArmRow = 1;

	}
	else if (theBossZombie->mZombiePhase == ZombiePhase::PHASE_BOSS_STOMPING)

	{
		Reanimation* aBossReanim = mApp->ReanimationTryToGet(theBossZombie->mBodyReanimID);
	
	if (aBossReanim->mAnimTime > 0.25f && aBossReanim->mAnimTime < 0.75f)
	
	{
		
	if (theBossZombie->mTargetRow == 1)
		
	{
			
	aBackLegRow = 2;
		
	}
			else if (theBossZombie->mTargetRow == 3)
		
	{
			
	aFrontLegRow = 4;
		
	}
	
	}

	}

	RenderItem* aItem = &theRenderList[theCurRenderItem];

	aItem->mRenderObjectType = RenderObjectType::RENDER_ITEM_BOSS_PART;

	aItem->mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_BOSS, aBackLegRow, 2);

	aItem->mBossPart = BossPart::BOSS_PART_BACK_LEG;
	theCurRenderItem++;

	aItem = &theRenderList[theCurRenderItem];

	aItem->mRenderObjectType = RenderObjectType::RENDER_ITEM_BOSS_PART;

	aItem->mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_BOSS, aFrontLegRow, 2);

	aItem->mBossPart = BossPart::BOSS_PART_FRONT_LEG;
	theCurRenderItem++;

	aItem = &theRenderList[theCurRenderItem];

	aItem->mRenderObjectType = RenderObjectType::RENDER_ITEM_BOSS_PART;

	aItem->mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_BOSS, 4, 2);

	aItem->mBossPart = BossPart::BOSS_PART_MAIN;
	theCurRenderItem++;

	aItem = &theRenderList[theCurRenderItem];

	aItem->mRenderObjectType = RenderObjectType::RENDER_ITEM_BOSS_PART;

	aItem->mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_BOSS, aBackArmRow, 3);

	aItem->mBossPart = BossPart::BOSS_PART_BACK_ARM;
	theCurRenderItem++;

	Reanimation* aBallReanim = mApp->ReanimationTryToGet(theBossZombie->mBossFireBallReanimID);

	if (aBallReanim)

	{
		RenderItem* aItem = &theRenderList[theCurRenderItem];
	
	aItem->mRenderObjectType = RenderObjectType::RENDER_ITEM_BOSS_PART;
	
	aItem->mZPos = aBallReanim->mRenderOrder;
	
	aItem->mBossPart = BossPart::BOSS_PART_FIREBALL;
		theCurRenderItem++;

	}
}

/*
[[maybe_unused]]
static inline void AddGameObjectRenderItem(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)
{
	PVZP_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];

	aRenderItem.mRenderObjectType = theRenderObjectType;

	aRenderItem.mZPos = theGameObject->mRenderOrder;

	aRenderItem.mGameObject = theGameObject;
	theCurRenderItem++;
}
*/

static inline void AddGameObjectRenderItemCursorPreview(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)
{
	PVZP_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];

	aRenderItem.mRenderObjectType = theRenderObjectType;

	aRenderItem.mZPos = theGameObject->mRenderOrder;

	aRenderItem.mGameObject = theGameObject;

	aRenderItem.mCursorPreview = (CursorPreview*)theGameObject;

	theCurRenderItem++;
}

static inline void AddGameObjectRenderItemPlant(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)
{
	PVZP_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];

	aRenderItem.mRenderObjectType = theRenderObjectType;

	aRenderItem.mZPos = theGameObject->mRenderOrder;

	aRenderItem.mGameObject = theGameObject;

	aRenderItem.mPlant = (Plant*)theGameObject;

	theCurRenderItem++;
}

static inline void AddGameObjectRenderItemZombie(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)
{
	PVZP_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];

	aRenderItem.mRenderObjectType = theRenderObjectType;

	aRenderItem.mZPos = theGameObject->mRenderOrder;

	aRenderItem.mGameObject = theGameObject;

	aRenderItem.mZombie = (Zombie*)theGameObject;
	theCurRenderItem++;
}

static inline void AddGameObjectRenderItemProjectile(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)
{
	PVZP_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];

	aRenderItem.mRenderObjectType = theRenderObjectType;

	aRenderItem.mZPos = theGameObject->mRenderOrder;

	aRenderItem.mGameObject = theGameObject;

	aRenderItem.mProjectile = (Projectile*)theGameObject;
	theCurRenderItem++;
}

static inline void AddGameObjectRenderItemCoin(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, GameObject* theGameObject)
{
	PVZP_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];

	aRenderItem.mRenderObjectType = theRenderObjectType;

	aRenderItem.mZPos = theGameObject->mRenderOrder;

	aRenderItem.mGameObject = theGameObject;

	aRenderItem.mCoin = (Coin*)theGameObject;
	theCurRenderItem++;
}

static inline void AddUIRenderItem(RenderItem* theRenderList, int& theCurRenderItem, RenderObjectType theRenderObjectType, int thePosZ)
{
	PVZP_ASSERT(theCurRenderItem < MAX_RENDER_ITEMS);
	RenderItem& aRenderItem = theRenderList[theCurRenderItem];

	aRenderItem.mRenderObjectType = theRenderObjectType;

	aRenderItem.mZPos = thePosZ;

	aRenderItem.mGameObject = nullptr;
	theCurRenderItem++;
}

void Board::DrawGameObjects(Graphics* g)
{
	RenderItem aRenderList[MAX_RENDER_ITEMS];

	int aRenderItemCount = 0;


	{
	
	for (Plant* aPlant : mPlants)
	
	{
		
	if (aPlant->mDead)
				continue;
		
	if (aPlant->mOnBungeeState == PlantOnBungeeState::NOT_ON_BUNGEE)
		
	{
			
	AddGameObjectRenderItemPlant(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_PLANT, aPlant);

			
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && aPlant->mPottedPlantIndex != -1)
			
	{
					RenderItem& aRenderItem = aRenderList[aRenderItemCount];
				
	aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_PLANT_OVERLAY;
				
	aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, 0, mY);
				
	aRenderItem.mPlant = aPlant;
				
	aRenderItemCount++;
			
	}

			
	if ((aPlant->mSeedType == SeedType::SEED_MAGNETSHROOM || aPlant->mSeedType == SeedType::SEED_GOLD_MAGNET) && aPlant->DrawMagnetItemsOnTop())
			
	{
					RenderItem& aRenderItem = aRenderList[aRenderItemCount];
				
	aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_PLANT_MAGNET_ITEMS;
				
	aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, -1);
				
	aRenderItem.mPlant = aPlant;
				
	aRenderItemCount++;
			
	}
		
	}
	
	}

	}

	{
	
	for (Coin* aCoin : mCoins)
	
	{
		
	if (aCoin->mDead)
				continue;
		
	AddGameObjectRenderItemCoin(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_COIN, aCoin);
	
	}

	}

	{
	
	for (Zombie* aZombie : mZombies)
	
	{
		
	if (aZombie->mDead)
				continue;
		
	if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
		
	{
			
	AddBossRenderItem(aRenderList, aRenderItemCount, aZombie);
		
	}
			else
		
	{
			
	AddGameObjectRenderItemZombie(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_ZOMBIE, aZombie);

			
	if (aZombie->HasShadow())
			
	{
					RenderItem& aRenderItem = aRenderList[aRenderItemCount];
				
	aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_ZOMBIE_SHADOW;
				
	aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, aZombie->mRow, 3);
				
	aRenderItem.mZombie = aZombie;
				
	aRenderItemCount++;
			
	}

			
	if (aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE)
			
	{
					RenderItem& aRenderItem = aRenderList[aRenderItemCount];
				
	aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_ZOMBIE_BUNGEE_TARGET;
				
	aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, aZombie->mRow, 1);
				
	aRenderItem.mZombie = aZombie;
				
	aRenderItemCount++;
			
	}
		
	}
	
	}

	}

	{
	
	for (Projectile* aProjectile : mProjectiles)
	
	{
		
	if (aProjectile->mDead)
				continue;
		
	AddGameObjectRenderItemProjectile(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_PROJECTILE, aProjectile);

			RenderItem& aRenderItem = aRenderList[aRenderItemCount];
		
	aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_PROJECTILE_SHADOW;
		
	aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, aProjectile->mRow, 3);
		
	aRenderItem.mProjectile = aProjectile;
		
	aRenderItemCount++;
	
	}

	}

	{
	
	for (LawnMower* aLawnMower : mLawnMowers)
	
	{
		
	if (aLawnMower->mDead)
				continue;
			RenderItem& aRenderItem = aRenderList[aRenderItemCount];
		
	aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_MOWER;
		
	aRenderItem.mZPos = aLawnMower->mRenderOrder;
		
	aRenderItem.mMower = aLawnMower;
		
	aRenderItemCount++;
	
	}

	}

	{
	
	for (PvzpParticleSystem* aParticle : mApp->mEffectSystem->mParticleHolder->mParticleSystems)
	
	{
		
	if (aParticle->mDead)
				continue;
		
	if (!aParticle->mIsAttachment)
		
	{
				RenderItem& aRenderItem = aRenderList[aRenderItemCount];
			
	aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_PARTICLE;
			
	aRenderItem.mZPos = aParticle->mRenderOrder;
			
	aRenderItem.mParticleSytem = aParticle;
			
	aRenderItemCount++;
		
	}
	
	}

	}

	{
	
	for (Reanimation* aReanimation : mApp->mEffectSystem->mReanimationHolder->mReanimations)
	
	{
		
	if (aReanimation->mDead)
				continue;
		
	if (!aReanimation->mIsAttachment)
		
	{
				RenderItem& aRenderItem = aRenderList[aRenderItemCount];
			
	aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_REANIMATION;
			
	aRenderItem.mZPos = aReanimation->mRenderOrder;
			
	aRenderItem.mReanimation = aReanimation;
			
	aRenderItemCount++;
		
	}
	
	}

	}

	{
	
	for (GridItem* aGridItem : mGridItems)
	
	{
		
	if (aGridItem->mDead)
				continue;
			RenderItem& aRenderItem = aRenderList[aRenderItemCount];
		
	aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_GRID_ITEM;
		
	aRenderItem.mZPos = aGridItem->mRenderOrder;
		
	aRenderItem.mGridItem = aGridItem;
		
	aRenderItemCount++;

		
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && aGridItem->mGridItemType == GridItemType::GRIDITEM_STINKY)
		
	{
				RenderItem& aRenderItem = aRenderList[aRenderItemCount];
			
	aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_GRID_ITEM_OVERLAY;
			
	aRenderItem.mZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, 0, aGridItem->mPosY - 30.0f);
			
	aRenderItem.mGridItem = aGridItem;
			
	aRenderItemCount++;
		
	}
	
	}

	}

	for (int i = 0; i < MAX_GRID_SIZE_Y; i++)

	{
	
	if (mIceTimer[i])
	
	{
			RenderItem& aRenderItem = aRenderList[aRenderItemCount];
		
	aRenderItem.mRenderObjectType = RenderObjectType::RENDER_ITEM_ICE;
		
	aRenderItem.mBoardGridY = i;
		
	aRenderItem.mZPos = GetIceZPos(i);
		
	aRenderItemCount++;
	
	}

	}

	{
	
	int aZPos;
	
	if (mTimeStopCounter > 0)
	
	{
		
	aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
	
	}
		else if (mApp->mGameScene == GameScenes::SCENE_PLAYING || mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
	
	{
		
	aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_BOTTOM, 0, 1);
	
	}
		else if (mCutScene->IsAfterSeedChooser() || mCutScene->IsInShovelTutorial() || mHelpIndex == AdviceType::ADVICE_CLICK_TO_CONTINUE)
	
	{
		
	aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_BOTTOM, 0, 1);
	
	}
		else
	
	{
		
	aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
	
	}

	
	AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_BACKDROP, MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_BOTTOM, 0, 0));
	
	AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_BOTTOM_UI, aZPos);
	
	AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_COIN_BANK, MakeRenderOrder(RenderLayer::RENDER_LAYER_COIN_BANK, 0, 0));
	
	AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_TOP_UI, MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_TOP, 0, 0));
	
	AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_SCREEN_FADE, MakeRenderOrder(RenderLayer::RENDER_LAYER_SCREEN_FADE, 0, 0));

	}

	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)

	{
	
	int aZPos;
	
	if (StageHasRoof())
	
	{
		
	aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, 0, 4);
	
	}
		else
	
	{
		
	aZPos = MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, 3, 2);
	
	}
	
	AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_DOOR_MASK, aZPos);

	}

	if (StageHasFog())

	{
	
	AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_FOG, MakeRenderOrder(RenderLayer::RENDER_LAYER_FOG, 0, 0));

	}

	if (mApp->IsStormyNightLevel() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS)

	{
	
	AddUIRenderItem(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_STORM, MakeRenderOrder(RenderLayer::RENDER_LAYER_FOG, 0, 3));

	}

	AddGameObjectRenderItemCursorPreview(aRenderList, aRenderItemCount, RenderObjectType::RENDER_ITEM_CURSOR_PREVIEW, mCursorPreview.get());

	std::sort(aRenderList, aRenderList + aRenderItemCount, RenderItemSortFunc);


	for (int i = 0; i < aRenderItemCount; i++)

	{
		RenderItem& aRenderItem = aRenderList[i];
		switch (aRenderItem.mRenderObjectType)
	
	{
		case RenderObjectType::RENDER_ITEM_PLANT:
	
	{
		
	Plant* aPlant = aRenderItem.mPlant;
		
	if (aPlant->BeginDraw(g))
		
	{
			
	aPlant->Draw(g);
			
	aPlant->EndDraw(g);
		
	}
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_PLANT_OVERLAY:
	
	{
		
	Plant* aPlant = aRenderItem.mPlant;
		
	if (aPlant->BeginDraw(g))
		
	{
			
	mApp->mZenGarden->DrawPlantOverlay(g, aPlant);
			
	aPlant->EndDraw(g);
		
	}
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_PLANT_MAGNET_ITEMS:
	
	{
		
	Plant* aPlant = aRenderItem.mPlant;
		
	if (aPlant->BeginDraw(g))
		
	{
			
	aPlant->DrawMagnetItems(g);
			
	aPlant->EndDraw(g);
		
	}
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_MOWER:
	
	{
			LawnMower* aLawnMower = aRenderItem.mMower;
		
	aLawnMower->Draw(g);
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_ZOMBIE:
	
	{
		
	Zombie* aZombie = aRenderItem.mZombie;
		
	if (aZombie->BeginDraw(g))
		
	{
			
	aZombie->Draw(g);
			
	aZombie->EndDraw(g);
		
	}
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_ZOMBIE_SHADOW:
	
	{
		
	Zombie* aZombie = aRenderItem.mZombie;
		
	if (aZombie->BeginDraw(g))
		
	{
			
	aZombie->DrawShadow(g);
			
	aZombie->EndDraw(g);
		
	}
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_ZOMBIE_BUNGEE_TARGET:
	
	{
		
	Zombie* aZombie = aRenderItem.mZombie;
		
	aZombie->DrawBungeeTarget(g);
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_BOSS_PART:
	
	{
		
	Zombie* aBossZombie = GetBossZombie();
		
	if (aBossZombie && aBossZombie->BeginDraw(g))
		
	{
			
	aBossZombie->DrawBossPart(g, aRenderItem.mBossPart);
			
	aBossZombie->EndDraw(g);
		
	}
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_COIN:
	
	{
			Coin* aCoin = aRenderItem.mCoin;
		
	if (aCoin->BeginDraw(g))
		
	{
			
	aCoin->Draw(g);
			
	aCoin->EndDraw(g);
		
	}
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_PROJECTILE:
	
	{
			Projectile* aProjectile = aRenderItem.mProjectile;
		
	if (aProjectile->BeginDraw(g))
		
	{
			
	aProjectile->Draw(g);
			
	aProjectile->EndDraw(g);
		
	}
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_PROJECTILE_SHADOW:
	
	{
			Projectile* aProjectile = aRenderItem.mProjectile;
		
	if (aProjectile->BeginDraw(g))
		
	{
			
	aProjectile->DrawShadow(g);
			
	aProjectile->EndDraw(g);
		
	}
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_CURSOR_PREVIEW:
	
	{
			CursorPreview* aCursorPreview = aRenderItem.mCursorPreview;
		
	if (aCursorPreview->BeginDraw(g))
		
	{
			
	aCursorPreview->Draw(g);
			
	aCursorPreview->EndDraw(g);
		
	}
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_GRID_ITEM:
	
	{
			GridItem* aGridItem = aRenderItem.mGridItem;
		
	aGridItem->DrawGridItem(g);
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_GRID_ITEM_OVERLAY:
	
	{
			GridItem* aGridItem = aRenderItem.mGridItem;
		
	aGridItem->DrawGridItemOverlay(g);
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_ICE:
			DrawIce(g, aRenderItem.mBoardGridY);
			break;

		case RenderObjectType::RENDER_ITEM_PARTICLE:
	
	{
			PvzpParticleSystem* aParticle = aRenderItem.mParticleSytem;
		
	aParticle->Draw(g);
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_REANIMATION:
	
	{
			Reanimation* aReanimation = aRenderItem.mReanimation;
		
	aReanimation->Draw(g);
			break;
	
	}

		case RenderObjectType::RENDER_ITEM_COIN_BANK:
			DrawUICoinBank(g);
			break;

		case RenderObjectType::RENDER_ITEM_BACKDROP:
			DrawBackdrop(g);
			break;

		case RenderObjectType::RENDER_ITEM_DOOR_MASK:
			DrawHouseDoorTop(g);
			break;

		case RenderObjectType::RENDER_ITEM_BOTTOM_UI:
			DrawUIBottom(g);
			break;

		case RenderObjectType::RENDER_ITEM_TOP_UI:
			DrawUITop(g);
			break;

		case RenderObjectType::RENDER_ITEM_FOG:
			DrawFog(g);
			break;

		case RenderObjectType::RENDER_ITEM_STORM:
		
	mChallenge->DrawWeather(g);
			break;

		case RenderObjectType::RENDER_ITEM_SCREEN_FADE:
			DrawFadeOut(g);
			break;

		default:
			PVZP_ASSERT(false);
			break;
	
	}

	}

}

bool Board::HasProgressMeter()
{

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
	
	mApp->IsFinalBossLevel() ||
	
	mApp->IsSlotMachineLevel() ||
	
	mApp->IsSquirrelLevel() ||
	
	mApp->IsIZombieLevel())
	
	return true;


	if (mProgressMeterWidth == 0)
	
	return false;


	if (mApp->IsContinuousChallenge() ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
	
	mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
	
	mApp->IsScaryPotterLevel())
	
	return false;


	return true;
}

bool Board::ProgressMeterHasFlags()
{

	if (mApp->IsFirstTimeAdventureMode() && mLevel == 1)
	
	return false;


	if (mApp->IsWhackAZombieLevel() ||
	
	mApp->IsFinalBossLevel() ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
	
	mApp->IsSlotMachineLevel() ||
	
	mApp->IsSquirrelLevel() ||
	
	mApp->IsIZombieLevel())
	
	return false;


	return true;
}

void Board::DrawProgressMeter(Graphics* g)
{

	if (!HasProgressMeter())
	
	return;

	g->DrawImageCel(Sexy::IMAGE_FLAGMETER, 600, 575, 0);

	int aCelWidth = Sexy::IMAGE_FLAGMETER->GetCelWidth();

	int aCelHeight = Sexy::IMAGE_FLAGMETER->GetCelHeight();

	int aClipWidth = PvzpAnimateCurve(0, PROGRESS_METER_COUNTER, mProgressMeterWidth, 0, 143, PvzpCurves::CURVE_LINEAR);
	Rect aSrcRect(aCelWidth - aClipWidth - 7, aCelHeight, aClipWidth, aCelHeight);
	Rect aDstRect(aCelWidth - aClipWidth + 593, 575, aClipWidth, aCelHeight);
	g->DrawImage(Sexy::IMAGE_FLAGMETER, aDstRect, aSrcRect);


	// Draw mode-specific text or flags on the meter

	int aPosX = aCelWidth / 2 + 600;
	Color aColor(224, 187, 98);

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)

	{
		std::string aMatchStr = std::format("{}/{} {}", mChallenge->mChallengeScore, 75, PvzpStringTranslate("[MATCHES]"));
		PvzpDrawString(g, aMatchStr, aPosX, 589, Sexy::FONT_DWARVENTODCRAFT12, aColor, DrawStringJustification::DS_ALIGN_CENTER);

	}
	else if (mApp->IsSquirrelLevel())

	{
		std::string aMatchStr = std::format("{}/{} {}", mChallenge->mChallengeScore, 7, PvzpStringTranslate("[SQUIRRELS]"));
		PvzpDrawString(g, aMatchStr, aPosX, 589, Sexy::FONT_DWARVENTODCRAFT12, aColor, DrawStringJustification::DS_ALIGN_CENTER);

	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_SLOT_MACHINE)

	{
	
	int aSunMoney = std::clamp(mSunMoney, 0, 2000);
		std::string aMatchStr = std::format("{}/{} {}", aSunMoney, 2000, PvzpStringTranslate("[SUN]"));
		PvzpDrawString(g, aMatchStr, aPosX, 589, Sexy::FONT_DWARVENTODCRAFT12, aColor, DrawStringJustification::DS_ALIGN_CENTER);

	}
	else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)

	{
	
	int aSunMoney = std::clamp(mSunMoney, 0, 1000);
		std::string aMatchStr = std::format("{}/{} {}", aSunMoney, 1000, PvzpStringTranslate("[SUN]"));
		PvzpDrawString(g, aMatchStr, aPosX, 589, Sexy::FONT_DWARVENTODCRAFT12, aColor, DrawStringJustification::DS_ALIGN_CENTER);

	}
	else if (mApp->IsIZombieLevel())

	{
		std::string aMatchStr = std::format("{}/{} {}", mChallenge->mChallengeScore, 5, PvzpStringTranslate("[BRAINS]"));
		PvzpDrawString(g, aMatchStr, aPosX, 589, Sexy::FONT_DWARVENTODCRAFT12, aColor, DrawStringJustification::DS_ALIGN_CENTER);

	}
	else if (ProgressMeterHasFlags())

	{
	
	int aNumWavesPerFlag = GetNumWavesPerFlag();
	
	int aNumFlagWaves = mNumWaves / aNumWavesPerFlag;
	
	int aFlagsPosEnd = 590 + aCelWidth;
	
	for (int aFlagWave = 1; aFlagWave <= aNumFlagWaves; aFlagWave++)
	
	{
		
	int aHeight = 0;
		
	int aTotalWavesAtFlag = aFlagWave * aNumWavesPerFlag;
		
	if (aTotalWavesAtFlag < mCurrentWave)
		
	{
			
	aHeight = 14;
		
	}
			else if (aTotalWavesAtFlag == mCurrentWave)
		
	{
			
	aHeight = PvzpAnimateCurve(100, 0, mFlagRaiseCounter, 0, 14, PvzpCurves::CURVE_LINEAR);
		
	}
		
	int aPosX = PvzpAnimateCurve(0, mNumWaves, aTotalWavesAtFlag, aFlagsPosEnd, 606, PvzpCurves::CURVE_LINEAR);
			g->DrawImageCel(Sexy::IMAGE_FLAGMETERPARTS, aPosX, 571, 1, 0);
			g->DrawImageCel(Sexy::IMAGE_FLAGMETERPARTS, aPosX, 572 - aHeight, 2, 0);
	
	}

	}

	g->DrawImage(Sexy::IMAGE_FLAGMETERLEVELPROGRESS, 638, 589);

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM ||
	
	mApp->IsSquirrelLevel() ||
	
	mApp->IsSlotMachineLevel() ||
	
	mApp->IsIZombieLevel() ||
	
	mApp->IsFinalBossLevel())
	
	return;

	int aHeadProgress = PvzpAnimateCurve(0, 150, mProgressMeterWidth, 0, 135, CURVE_LINEAR);
	g->DrawImageCel(Sexy::IMAGE_FLAGMETERPARTS, aCelWidth - aHeadProgress + 580, 572, 0, 0);
}

void Board::DrawHouseDoorBottom(Graphics* g)
{
	switch (mBackground)

	{
	case BackgroundType::BACKGROUND_1_DAY:		g->DrawImage(Sexy::IMAGE_BACKGROUND1_GAMEOVER_INTERIOR_OVERLAY, -126, 225);		break;
	case BackgroundType::BACKGROUND_2_NIGHT:	g->DrawImage(Sexy::IMAGE_BACKGROUND2_GAMEOVER_INTERIOR_OVERLAY, -125, 196);		break;
	case BackgroundType::BACKGROUND_3_POOL:		g->DrawImage(Sexy::IMAGE_BACKGROUND3_GAMEOVER_INTERIOR_OVERLAY, -171, 241);		break;
	case BackgroundType::BACKGROUND_4_FOG:		g->DrawImage(Sexy::IMAGE_BACKGROUND4_GAMEOVER_INTERIOR_OVERLAY, -172, 246);		break;
	default:																													break;

	}
}

void Board::DrawHouseDoorTop(Graphics* g)
{
	switch (mBackground)

	{
	case BackgroundType::BACKGROUND_1_DAY:		g->DrawImage(Sexy::IMAGE_BACKGROUND1_GAMEOVER_MASK, -130, 202);		break;
	case BackgroundType::BACKGROUND_2_NIGHT:	g->DrawImage(Sexy::IMAGE_BACKGROUND2_GAMEOVER_MASK, -128, 207);		break;
	case BackgroundType::BACKGROUND_3_POOL:		g->DrawImage(Sexy::IMAGE_BACKGROUND3_GAMEOVER_MASK, -172, 234);		break;
	case BackgroundType::BACKGROUND_4_FOG:		g->DrawImage(Sexy::IMAGE_BACKGROUND4_GAMEOVER_MASK, -173, 133);		break;
	case BackgroundType::BACKGROUND_5_ROOF:		g->DrawImage(Sexy::IMAGE_BACKGROUND5_GAMEOVER_MASK, -220, 81);		break;
	case BackgroundType::BACKGROUND_6_BOSS:		g->DrawImage(Sexy::IMAGE_BACKGROUND6_GAMEOVER_MASK, -220, 81);		break;
	default:																										break;

	}
}

void Board::DrawLevel(Graphics* g)
{
	std::string aLevelStr;

	if (mApp->IsAdventureMode())

	{
	
	aLevelStr = mLevel == 60 ? (std::string(PvzpStringTranslate("[SURVIVAL_ROOF_NORMAL]")) + " 第 1 轮") : (std::string(PvzpStringTranslate("[LEVEL]")) + " " + mApp->GetStageString(mLevel));

	}
	else

	{
	
	aLevelStr = mApp->GetCurrentChallengeDef().mChallengeName;
	
	if (mApp->IsSurvivalMode() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)
	
	{
		
	int aFlags = GetSurvivalFlagsCompleted();
		
	if (aFlags > 0)
		
	{
				std::string aFlagStr = mApp->Pluralize(aFlags, "[ONE_FLAG]", "[COUNT_FLAGS]");
				std::string aCompletedStr = PvzpReplaceString("[FLAGS_COMPLETED]", "{FLAGS}", aFlagStr);
			
	aLevelStr = std::format("{} - {}", PvzpStringTranslate(aLevelStr), aCompletedStr);
		
	}
	
	}
		else if (mApp->IsEndlessIZombie(mApp->mGameMode) || mApp->IsEndlessScaryPotter(mApp->mGameMode))
	
	{
		
	int aStreak = mChallenge->mSurvivalStage;
		
	if (mNextSurvivalStageCounter > 0)
		
	{
			
	aStreak++;
		
	}
		
	if (aStreak > 0)
		
	{
				std::string aStreakStr = PvzpReplaceNumberString("[ENDLESS_STREAK]", "{STREAK}", aStreak);
			
	aLevelStr = std::format("{} - {}", PvzpStringTranslate(aLevelStr), aStreakStr);
		
	}
	
	}

	}


	int aPosX = 780;

	int aPosY = 595;

	if (HasProgressMeter())

	{
	
	aPosX = 593;

	}

	if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING)

	{
	
	aPosY += PvzpAnimateCurve(50, 0, mChallenge->mChallengeStateCounter, 0, 50, PvzpCurves::CURVE_EASE_IN_OUT);

	}
	PvzpDrawString(g, aLevelStr, aPosX, aPosY, Sexy::FONT_HOUSEOFTERROR16, Color(224, 187, 98), DrawStringJustification::DS_ALIGN_RIGHT);
}

void Board::DrawZenWheelBarrowButton(Graphics* g, int theOffsetY)
{
	Rect aButtonRect = GetShovelButtonRect();
	GetZenButtonRect(GameObjectType::OBJECT_TYPE_WHEELBARROW, aButtonRect);
	PottedPlant* aPlant = mApp->mZenGarden->GetPottedPlantInWheelbarrow();

	if (aPlant && mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW)

	{
	
	if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING)
	
	{
			g->DrawImage(Sexy::IMAGE_ZEN_WHEELBARROW, aButtonRect.mX - 7, aButtonRect.mY + theOffsetY - 3);
	
	}
		else
	
	{
			g->DrawImage(Sexy::IMAGE_ZEN_WHEELBARROW, aButtonRect.mX - 7, aButtonRect.mY + theOffsetY + 4);
	
	}

	
	if (aPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL)
	
	{
		
	mApp->mZenGarden->DrawPottedPlant(g, aButtonRect.mX + 23, aButtonRect.mY + theOffsetY - 8, aPlant, 0.6f, true);
	
	}
		else if (aPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM)
	
	{
		
	mApp->mZenGarden->DrawPottedPlant(g, aButtonRect.mX + 28, aButtonRect.mY + theOffsetY + 2, aPlant, 0.5f, true);
	
	}
		else
	
	{
		
	mApp->mZenGarden->DrawPottedPlant(g, aButtonRect.mX + 34, aButtonRect.mY + theOffsetY + 12, aPlant, 0.4f, true);
	
	}

	}
	else

	{
		g->DrawImage(Sexy::IMAGE_ZEN_WHEELBARROW, aButtonRect.mX - 7, aButtonRect.mY + theOffsetY - 3);

	}
}

void Board::DrawZenButtons(Graphics* g)
{

	int aOffsetY = 0;

	if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING)

	{
	
	aOffsetY = PvzpAnimateCurve(50, 0, mChallenge->mChallengeStateCounter, 0, -72, PvzpCurves::CURVE_EASE_IN_OUT);

	}


	for (GameObjectType aTool = GameObjectType::OBJECT_TYPE_WATERING_CAN; aTool <= GameObjectType::OBJECT_TYPE_NEXT_GARDEN; aTool = (GameObjectType)(aTool + 1))

	{
	
	if (!CanUseGameObject(aTool))
			continue;

		Rect aButtonRect = GetShovelButtonRect();
	
	if (aTool == GameObjectType::OBJECT_TYPE_NEXT_GARDEN)
	
	{
		
	aButtonRect.mX = 564;
		
	if (!mMenuButton->mBtnNoDraw)
		
	{
				g->DrawImage(Sexy::IMAGE_ZEN_NEXTGARDEN, aButtonRect.mX + 2, aButtonRect.mY + aOffsetY);
		
	}
	
	}
		else
	
	{
			GetZenButtonRect(aTool, aButtonRect);
			g->DrawImage(Sexy::IMAGE_SHOVELBANK, aButtonRect.mX, aButtonRect.mY + aOffsetY);
		
	if (static_cast<int>(mCursorObject->mCursorType) == static_cast<int>(CursorType::CURSOR_TYPE_WATERING_CAN) + static_cast<int>(aTool) - 6)
		
	{
				continue;  // skip drawing a tool currently held by the cursor
		
	}

			switch (aTool)
		
	{
			case GameObjectType::OBJECT_TYPE_WATERING_CAN:
			
	if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_GOLD_WATERINGCAN])
			
	{
					g->DrawImage(Sexy::IMAGE_WATERINGCANGOLD, aButtonRect.mX - 2, aButtonRect.mY + aOffsetY - 6);
			
	}
				else
			
	{
					g->DrawImage(Sexy::IMAGE_WATERINGCAN, aButtonRect.mX - 2, aButtonRect.mY + aOffsetY - 6);
			
	}
				break;
			case GameObjectType::OBJECT_TYPE_FERTILIZER:
		
	{
				uint32_t aPurchase = mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FERTILIZER];
			
	int aCharges = aPurchase > PURCHASE_COUNT_OFFSET ? aPurchase - PURCHASE_COUNT_OFFSET : 0;
			
	if (aCharges == 0)
			
	{
					g->SetColorizeImages(true);
					g->SetColor(Color(96, 96, 96));
			
	}
				else if (mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_FERTILIZE_PLANTS)
			
	{
					g->SetColorizeImages(true);
					g->SetColor(GetFlashingColor(mMainCounter, 75));
			
	}
				g->DrawImage(Sexy::IMAGE_FERTILIZER, aButtonRect.mX - 6, aButtonRect.mY + aOffsetY - 7);
				g->SetColorizeImages(false);

				std::string aChargeString = std::format("x{}", aCharges);
				PvzpDrawString(g, aChargeString, aButtonRect.mX + 64, aButtonRect.mY + aOffsetY + 65, Sexy::FONT_HOUSEOFTERROR16, Color::White, DS_ALIGN_RIGHT);
				break;
		
	}
			case GameObjectType::OBJECT_TYPE_BUG_SPRAY:
		
	{
				uint32_t aPurchase = mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_BUG_SPRAY];
			
	int aCharges = aPurchase > PURCHASE_COUNT_OFFSET ? aPurchase - PURCHASE_COUNT_OFFSET : 0;
			
	if (aCharges == 0)
			
	{
					g->SetColorizeImages(true);
					g->SetColor(Color(128, 128, 128));
			
	}
				g->DrawImage(Sexy::IMAGE_BUG_SPRAY, aButtonRect.mX, aButtonRect.mY + aOffsetY - 1);
				g->SetColorizeImages(false);

				std::string aChargeString = std::format("x{}", aCharges);
				PvzpDrawString(g, aChargeString, aButtonRect.mX + 64, aButtonRect.mY + aOffsetY + 65, Sexy::FONT_HOUSEOFTERROR16, Color::White, DS_ALIGN_RIGHT);
				break;
		
	}
			case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
				g->DrawImage(Sexy::IMAGE_PHONOGRAPH, aButtonRect.mX + 2, aButtonRect.mY + aOffsetY + 2);
				break;
			case GameObjectType::OBJECT_TYPE_CHOCOLATE:
		
	{
				uint32_t aPurchase = mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_CHOCOLATE];
			
	int aCharges = aPurchase > PURCHASE_COUNT_OFFSET ? aPurchase - PURCHASE_COUNT_OFFSET : 0;
			
	if (aCharges == 0)
			
	{
					g->SetColorizeImages(true);
					g->SetColor(Color(128, 128, 128));
			
	}
				g->DrawImage(Sexy::IMAGE_CHOCOLATE, aButtonRect.mX + 6, aButtonRect.mY + aOffsetY + 4);
				g->SetColorizeImages(false);

				std::string aChargeString = std::format("x{}", aCharges);
				PvzpDrawString(g, aChargeString, aButtonRect.mX + 64, aButtonRect.mY + aOffsetY + 65, Sexy::FONT_HOUSEOFTERROR16, Color::White, DS_ALIGN_RIGHT);
				break;
		
	}
			case GameObjectType::OBJECT_TYPE_GLOVE:
			
	if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE &&
				
	mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW)
			
	{
					g->DrawImage(Sexy::IMAGE_ZEN_GARDENGLOVE, aButtonRect.mX - 6, aButtonRect.mY + aOffsetY - 4);
			
	}
				break;
			case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
				g->DrawImage(Sexy::IMAGE_ZEN_MONEYSIGN, aButtonRect.mX - 5, aButtonRect.mY + aOffsetY - 4);
				break;
			case GameObjectType::OBJECT_TYPE_WHEELBARROW:
				DrawZenWheelBarrowButton(g, aOffsetY);
				break;
			case GameObjectType::OBJECT_TYPE_TREE_FOOD:
		
	{
				uint32_t aPurchase = mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_FOOD];
			
	int aCharges = aPurchase > PURCHASE_COUNT_OFFSET ? aPurchase - PURCHASE_COUNT_OFFSET : 0;
			
	if (aCharges == 0)
			
	{
					g->SetColorizeImages(true);
					g->SetColor(Color(128, 128, 128));
			
	}
			
	if (!mChallenge->TreeOfWisdomCanFeed())
			
	{
					g->SetColorizeImages(true);
					g->SetColor(Color(128, 128, 128));
			
	}
				g->DrawImage(Sexy::IMAGE_TREEFOOD, aButtonRect.mX - 6, aButtonRect.mY + aOffsetY - 7);
				g->SetColorizeImages(false);

				std::string aChargeString = std::format("x{}", aCharges);
				PvzpDrawString(g, aChargeString, aButtonRect.mX + 64, aButtonRect.mY + aOffsetY + 65, Sexy::FONT_HOUSEOFTERROR16, Color::White, DS_ALIGN_RIGHT);
				break;
		
	}
			default:
				break;
		
	}
	
	}

	}
}

void Board::DrawShovel(Graphics* g)
{

	if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM)

	{
	
	if (mShowShovel)
	
	{
			Rect aShovelRect = GetShovelButtonRect();
			g->DrawImage(Sexy::IMAGE_SHOVELBANK, aShovelRect.mX, aShovelRect.mY);

		
	if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_SHOVEL)
		
	{
			
	if (mChallenge->mChallengeState == (ChallengeState)15)
			
	{
					g->SetColorizeImages(true);
					g->SetColor(GetFlashingColor(mMainCounter, 75));
			
	}
				g->DrawImage(Sexy::IMAGE_SHOVEL, aShovelRect.mX - 7, aShovelRect.mY - 3);
				g->SetColorizeImages(false);
		
	}
	
	}

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)

	{
		DrawZenButtons(g);

	}
}

void Board::DrawDebugText(Graphics* g)
{
	std::string aText;

	switch (mDebugTextMode)

	{
	case DebugTextMode::DEBUG_TEXT_NONE:
		break;

	case DebugTextMode::DEBUG_TEXT_ZOMBIE_SPAWN:

	{
	
	int aTime = mZombieCountDownStart - mZombieCountDown;
	
	float aCountDownFraction = static_cast<float>(aTime) / static_cast<float>(mZombieCountDownStart);

	
	aText += std::format("ZOMBIE SPAWNING DEBUG\n");
	
	aText += std::format("CurrentWave: {} of {}\n", mCurrentWave, mNumWaves);
	
	aText += std::format("TimeSinseLastSpawn: {} {}\n", aTime, aTime > 400 ? "" : "(too soon)");
	
	aText += std::format("ZombieCountDown: {}/{} ({:.0f}%)\n", mZombieCountDown, mZombieCountDownStart, aCountDownFraction);

	
	if (mZombieHealthToNextWave != -1)
	
	{
		
	int aTotalHealth = TotalZombiesHealthInWave(mCurrentWave - 1);
		
	int aHealthRange = std::max(mZombieHealthWaveStart - mZombieHealthToNextWave, 1);
		
	float aHealthFraction = static_cast<float>(mZombieHealthToNextWave - aTotalHealth + aHealthRange) / static_cast<float>(aHealthRange);
		
	aText += std::format("ZombieHealth: CurZombieHealth {} trigger {} ({:.0f}%)\n", aTotalHealth, mZombieHealthToNextWave, aHealthFraction * 100);
	
	}
		else
	
	{
		
	aText += std::format("ZombieHealth: before first wave\n");
	
	}

	
	if (mHugeWaveCountDown > 0)
	
	{
		
	aText += std::format("HugeWaveCountDown: {}\n", mHugeWaveCountDown);
	
	}

	
	Zombie* aBossZombie = GetBossZombie();
	
	if (aBossZombie)
	
	{
		
	aText += std::format("\nSpawn: {}\n", aBossZombie->mSummonCounter);
		
	aText += std::format("Stomp: {}\n", aBossZombie->mBossStompCounter);
		
	aText += std::format("Bungee: {}\n", aBossZombie->mBossBungeeCounter);
		
	aText += std::format("Head: {}\n", aBossZombie->mBossHeadCounter);
		
	aText += std::format("Health: {} of {}\n", aBossZombie->mBodyHealth, aBossZombie->mBodyMaxHealth);
	
	}

		break;

	}

	case DebugTextMode::DEBUG_TEXT_MUSIC:

	{
	
	aText += std::format("MUSIC DEBUG\n");
	
	aText += std::format("CurrentWave: {} of {}\n", mCurrentWave, mNumWaves);

	
	if (mApp->mMusic->mCurMusicFileMain == MusicFile::MUSIC_FILE_NONE)
	
	{
		
	aText += std::format("No music");
	
	}
		else
	
	{
		
	aText += std::format("Music Burst: ");

		
	if (mApp->mMusic->mMusicBurstState == MusicBurstState::MUSIC_BURST_OFF)
		
	{
			
	aText += std::format("Off");
		
	}
			else if (mApp->mMusic->mMusicBurstState == MusicBurstState::MUSIC_BURST_STARTING)
		
	{
			
	aText += std::format("Starting {}/{}", mApp->mMusic->mBurstStateCounter, 400);
		
	}
			else if (mApp->mMusic->mMusicBurstState == MusicBurstState::MUSIC_BURST_ON)
		
	{
			
	aText += std::format("On at least until {}/{}", mApp->mMusic->mBurstStateCounter, 800);
		
	}
			else if (mApp->mMusic->mMusicBurstState == MusicBurstState::MUSIC_BURST_FINISHING)
		
	{
			
	aText += std::format("Finishing {}/{}", mApp->mMusic->mBurstStateCounter, 400);
		
	}

		
	if (mApp->mMusic->mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_OFF)
		
	{
			
	aText += std::format(", Drums off");
		
	}
			else if (mApp->mMusic->mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_ON_QUEUED)
		
	{
			
	aText += std::format(", Drums queued on");
		
	}
			else if (mApp->mMusic->mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_ON)
		
	{
			
	aText += std::format(", Drums on");
		
	}
			else if (mApp->mMusic->mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_OFF_QUEUED)
		
	{
			
	aText += std::format(", Drums queued off");
		
	}
			else if (mApp->mMusic->mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_FADING)
		
	{
			
	aText += std::format(", Drums fading off {}/{}", mApp->mMusic->mDrumsStateCounter, 50);
		
	}
		
	aText += std::format("\n");
	
	}

		break;

	}

	case DebugTextMode::DEBUG_TEXT_MEMORY:
	
	aText += std::format("MEMORY DEBUG\n");
	
	aText += std::format("attachments {}\n", mApp->mEffectSystem->mAttachmentHolder->mAttachments.mSize);
	
	aText += std::format("emitters {}\n", mApp->mEffectSystem->mParticleHolder->mEmitters.mSize);
	
	aText += std::format("particles {}\n", mApp->mEffectSystem->mParticleHolder->mParticles.mSize);
	
	aText += std::format("particle systems {}\n", mApp->mEffectSystem->mParticleHolder->mParticleSystems.mSize);
	
	aText += std::format("trails {}\n", mApp->mEffectSystem->mTrailHolder->mTrails.mSize);
	
	aText += std::format("reanimation {}\n", mApp->mEffectSystem->mReanimationHolder->mReanimations.mSize);
	
	aText += std::format("zombies {}\n", mZombies.mSize);
	
	aText += std::format("plants {}\n", mPlants.mSize);
	
	aText += std::format("projectiles {}\n", mProjectiles.mSize);
	
	aText += std::format("coins {}\n", mCoins.mSize);
	
	aText += std::format("lawn mowers {}\n", mLawnMowers.mSize);
	
	aText += std::format("grid items {}\n", mGridItems.mSize);
		break;

	case DebugTextMode::DEBUG_TEXT_COLLISION:
	
	aText += std::format("COLLISION DEBUG\n");
		break;

	default:
		PVZP_ASSERT(false);
		break;

	}

	g->SetFont(FONT_PICO129);

	if (!aText.empty())

	{
		g->SetColor(Color::Black);
		g->DrawStringWordWrapped(aText, 10, 89);
		g->DrawStringWordWrapped(aText, 11, 91);
		g->DrawStringWordWrapped(aText, 9, 90);
		g->DrawStringWordWrapped(aText, 11, 90);
		g->SetColor(Color(255, 255, 255));
		g->DrawStringWordWrapped(aText, 10, 90);

	}
}

void Board::DrawDebugObjectRects(Graphics* g)
{

	if (mDebugTextMode != DebugTextMode::DEBUG_TEXT_COLLISION)
	
	return;


	{
	
	for (Plant* aPlant : mPlants)
	
	{
		
	if (aPlant->mDead)
				continue;
			Rect aRect = aPlant->GetPlantRect();
			g->SetColor(Color(0, 255, 0));
			g->DrawRect(aRect);

			Rect aAttackRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
		
	if (aAttackRect.mWidth < BOARD_WIDTH)
		
	{
				g->SetColor(Color(255, 0, 0));
				g->DrawRect(aAttackRect);
		
	}

			Rect aSecondaryRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_SECONDARY);
		
	if (aSecondaryRect.mWidth < BOARD_WIDTH)
		
	{
				g->SetColor(Color(255, 0, 128));
				g->DrawRect(aSecondaryRect);
		
	}
	
	}

	}

	{
	
	for (Zombie* aZombie : mZombies)
	
	{
		
	if (aZombie->mDead)
				continue;
		
	if (!aZombie->IsDeadOrDying())
		
	{
				Rect aRect = aZombie->GetZombieRect();
				g->SetColor(Color(0, 255, 0));
				g->DrawRect(aRect);

				Rect aAttackRect = aZombie->GetZombieAttackRect();
				g->SetColor(Color(255, 0, 0));
				g->DrawRect(aAttackRect);
		
	}
	
	}

	}

	{
	
	for (LawnMower* aLawnMower : mLawnMowers)
	
	{
		
	if (aLawnMower->mDead)
				continue;
			Rect aAttackRect = aLawnMower->GetLawnMowerAttackRect();
			g->SetColor(Color(255, 0, 0));
			g->DrawRect(aAttackRect);
	
	}

	}

	{
	
	for (Projectile* aProjectile : mProjectiles)
	
	{
		
	if (aProjectile->mDead)
				continue;
			g->SetColor(Color(255, 0, 0));
			Rect aDamageRect = aProjectile->GetProjectileRect();
			g->DrawRect(aDamageRect);
	
	}

	}
}

void Board::DrawFadeOut(Graphics* g)
{

	if (mBoardFadeOutCounter < 0 || IsSurvivalStageWithRepick())
	
	return;


	int anAlpha = PvzpAnimateCurve(200, 0, mBoardFadeOutCounter, 0, 255, PvzpCurves::CURVE_LINEAR);

	if (mLevel == 9 || mLevel == 19 || mLevel == 29 || mLevel == 39 || mLevel == 49)

	{
		g->SetColor(Color(0, 0, 0, anAlpha));

	}
	else

	{
		g->SetColor(Color(255, 255, 255, anAlpha));

	}
	g->FillRect(0, 0, mWidth, mHeight);
}

void Board::DrawTopRightUI(Graphics* g)
{

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	if (mChallenge->mChallengeState == STATECHALLENGE_ZEN_FADING)
	
	{
		
	mMenuButton->mY = PvzpAnimateCurve(50, 0, mChallenge->mChallengeStateCounter, -10, -50, PvzpCurves::CURVE_EASE_IN_OUT);
		
	mStoreButton->mX = PvzpAnimateCurve(50, 0, mChallenge->mChallengeStateCounter, 678, 800, PvzpCurves::CURVE_EASE_IN_OUT);
	
	}
		else
	
	{
		
	mMenuButton->mY = -10;
		
	mStoreButton->mX = 678;
	
	}

	}


	if (mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_COMPLETED)

	{
		g->SetColorizeImages(true);
		g->SetColor(GetFlashingColor(mMainCounter, 75));

	}

	mMenuButton->Draw(g);
	g->SetColorizeImages(false);


	if (mStoreButton && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_LAST_STAND)

	{
	
	if (mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_VISIT_STORE)
	
	{
			g->SetColorizeImages(true);
			g->SetColor(GetFlashingColor(mMainCounter, 75));
	
	}
	
	mStoreButton->Draw(g);
		g->SetColorizeImages(false);

	}
}

void Board::DrawUIBottom(Graphics* g)
{

	if (mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)

	{
	
	int aWaveTime = std::abs(static_cast<int>((mMainCounter / 8) % 22) - 11);
		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		g->DrawImageCel(Sexy::IMAGE_WAVESIDE, 0, 40, aWaveTime);
		g->DrawImageCel(Sexy::IMAGE_WAVECENTER, 160, 40, aWaveTime);
		g->DrawImageCel(Sexy::IMAGE_WAVECENTER, 320, 40, aWaveTime);
		g->DrawImageCel(Sexy::IMAGE_WAVECENTER, 480, 40, aWaveTime);
	
	//PvzpDrawImageCelScaled(g, Sexy::IMAGE_WAVESIDE, 800, 40, 0, aWaveTime, -1.0f, 1.0f);
		PvzpDrawImageCelScaled(
			g, Sexy::IMAGE_WAVESIDE, 800, 40, aWaveTime % Sexy::IMAGE_WAVESIDE->mNumCols,
		
	aWaveTime / Sexy::IMAGE_WAVESIDE->mNumCols, -1.0f, 1.0f
		);
		g->SetDrawMode(Graphics::DRAWMODE_NORMAL);

	}


	if (mBackground == BackgroundType::BACKGROUND_GREENHOUSE || mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)

	{
		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		g->DrawImage(
			IMAGE_BACKGROUND_GREENHOUSE_OVERLAY,
			Rect(0, 0, BOARD_WIDTH, BOARD_HEIGHT),
			Rect(0, 0, IMAGE_BACKGROUND_GREENHOUSE_OVERLAY->mWidth, IMAGE_BACKGROUND_GREENHOUSE_OVERLAY->mHeight)
		);
		g->SetDrawMode(Graphics::DRAWMODE_NORMAL);

	}


	if (mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON)

	{
	
	if (mSeedBank->BeginDraw(g))
	
	{
		
	mSeedBank->Draw(g);
		
	mSeedBank->EndDraw(g);
	
	}

	
	if (mAdvice->mMessageStyle == MessageStyle::MESSAGE_STYLE_SLOT_MACHINE)
	
	{
		
	mAdvice->Draw(g);
	
	}

	}

	DrawShovel(g);

	if (!StageHasFog())

	{
		DrawTopRightUI(g);

	}
}

void Board::DrawUICoinBank(Graphics* g)
{

	if (mApp->mGameScene != GameScenes::SCENE_PLAYING && mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF)
	
	return;


	if (mCoinBankFadeCount <= 0)
	
	return;


	int aPosX = 57;

	int aPosY = 599 - Sexy::IMAGE_COINBANK->GetHeight();

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF)

	{
	
	aPosX = 450 - mX;

	}

	g->SetColorizeImages(true);

	int anAlpha = std::clamp(255 * mCoinBankFadeCount / 15, 0, 255);
	g->SetColor(Color(255, 255, 255, anAlpha));
	g->DrawImage(Sexy::IMAGE_COINBANK, aPosX, aPosY);

	g->SetColor(Color(180, 255, 90, anAlpha));
	g->SetFont(Sexy::FONT_CONTINUUMBOLD14);
	std::string aCoinLabel = mApp->GetMoneyString(mApp->mPlayerInfo->mCoins);
	g->DrawString(aCoinLabel, aPosX + 116 - Sexy::FONT_CONTINUUMBOLD14->StringWidth(aCoinLabel), aPosY + 24);
	g->SetColorizeImages(false);
}

void Board::ClearFogAroundPlant(Plant* thePlant, int theSize)
{

	//int aFogFadeOutSpeed = mFogBlownCountDown >= 2000 ? 40 : mFogBlownCountDown > 0 ? 2 : 6;

	int aFogFadeOutSpeed = 6;

	if (mFogBlownCountDown > 0 && mFogBlownCountDown < 2000)

	{
	
	aFogFadeOutSpeed = 2;

	}
	else if (mFogBlownCountDown > 0)

	{
	
	aFogFadeOutSpeed = 40;

	}


	int aLeft = LeftFogColumn();

	int aFogOffsetX = (mFogOffset + 50) / 100;

	int aStartX = thePlant->mPlantCol - theSize - aFogOffsetX;

	int aEndX = thePlant->mPlantCol + theSize - aFogOffsetX;

	aStartX = std::max(aStartX, aLeft);

	aEndX = std::min(aEndX, MAX_GRID_SIZE_X - 1);


	int aStartY = thePlant->mRow - theSize;

	int aEndY = thePlant->mRow + theSize;

	aStartY = std::max(aStartY, 0);

	aEndY = std::min(aEndY, MAX_GRID_SIZE_Y);


	for (int x = aStartX; x <= aEndX; x++)

	{
	
	for (int y = aStartY; y <= aEndY; y++)
	
	{
		
	int aDistX = abs(x + aFogOffsetX - thePlant->mPlantCol);
		
	int aDistY = abs(y - thePlant->mRow);
		
	if (theSize == 4)
		
	{
			
	if (aDistX > 3 || aDistY > 2)
			
	{
					continue;
			
	}
			
	if (aDistX + aDistY == 5)
			
	{
					continue;
			
	}
		
	}
			else if (aDistX + aDistY > theSize)
		
	{
				continue;
		
	}

		
	mGridCelFog[x][y] = std::max(mGridCelFog[x][y] - aFogFadeOutSpeed, 0);
	
	}

	}
}

void Board::UpdateFog()
{

	if (!StageHasFog())
	
	return;


	//int aFogFadeInSpeed = mFogBlownCountDown >= 2000 ? 20 : mFogBlownCountDown > 0 ? 1 : 3;

	int aFogFadeInSpeed = 3;

	if (mFogBlownCountDown > 0 && mFogBlownCountDown < 2000)

	{
	
	aFogFadeInSpeed = 1;

	}
	else if (mFogBlownCountDown > 0)

	{
	
	aFogFadeInSpeed = 20;

	}


	int aLeft = LeftFogColumn();

	for (int x = aLeft; x < MAX_GRID_SIZE_X; x++)

	{
	
	for (int y = 0; y < MAX_GRID_SIZE_Y + 1; y++)
	
	{
		
	int aFogMax = x == aLeft ? 200 : 255;
		
	mGridCelFog[x][y] = std::min(mGridCelFog[x][y] + aFogFadeInSpeed, aFogMax);
	
	}

	}


	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	if (aPlant->NotOnGround())
			continue;

	
	if (aPlant->mSeedType == SeedType::SEED_PLANTERN)
	
	{
			ClearFogAroundPlant(aPlant, 4);
	
	}
		else if (aPlant->mSeedType == SeedType::SEED_TORCHWOOD)
	
	{
			ClearFogAroundPlant(aPlant, 1);
	
	}

	}
}

void Board::DrawFog(Graphics* g)
{

	bool aIs3DAccelerated = mApp->Is3DAccelerated();
	Image* aImageFog = aIs3DAccelerated ? Sexy::IMAGE_FOG : Sexy::IMAGE_FOG_SOFTWARE;

	// the fog animation uses 900- and 500-frame periods; mod by their lcm (4500) to avoid float precision loss on large counters

	constexpr uint32_t FOG_ANIM_PERIOD = 4500;

	float aTime = static_cast<float>(mMainCounter % FOG_ANIM_PERIOD) * PI * 2;
	g->SetColorizeImages(true);

	for (int x = 0; x < MAX_GRID_SIZE_X; x++)

	{
	
	for (int y = 0; y < MAX_GRID_SIZE_Y + 1; y++)
	
	{
		
	int aFadeAmount = mGridCelFog[x][y];
		
	if (aFadeAmount == 0)
				continue;

		
	// fog shape of the cell; the extra row 6 reuses row 0's shape
		
	int aCelLook = mGridCelLook[x][y % MAX_GRID_SIZE_Y];
		
	int aCelCol = aCelLook % 8;
		
	float aPosX = x * 80 + mFogOffset - 15;
		
	float aPosY = y * 85 + 20;
		
	float aPhaseX = 6 * PI * x / MAX_GRID_SIZE_X;
		
	float aPhaseY = 6 * PI * y / (MAX_GRID_SIZE_Y + 1);
		
	float aMotion = 13 + 4 * sin(aTime / 900 + aPhaseY) + 8 * sin(aTime / 500 + aPhaseX);

		
	int aColorVariant = 255 - aCelLook * 1.5 - aMotion * 1.5;
		
	int aLightnessVariant = 255 - aCelLook - aMotion;
		
	if (!aIs3DAccelerated)
		
	{
			
	aPosX += 10;
			
	aPosY += 3;
			
	aCelCol = aCelLook % Sexy::IMAGE_FOG_SOFTWARE->mNumCols;
			
	aColorVariant = 255;
			
	aLightnessVariant = 255;
		
	}

			g->SetColor(Color(aColorVariant, aColorVariant, aLightnessVariant, aFadeAmount));
			g->DrawImageCel(aImageFog, aPosX, aPosY, aCelCol, 0);

		
	if (x == MAX_GRID_SIZE_X - 1)
		
	{
				g->DrawImageCel(aImageFog, aPosX + 80, aPosY, aCelCol, 0);
		
	}
	
	}

	}
	g->SetColorizeImages(false);
}

bool Board::IsScaryPotterDaveTalking()
{

	if (mApp->IsWhackAZombieLevel())
		return mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF;
	return mApp->IsScaryPotterLevel() && mNextSurvivalStageCounter > 0 && mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF;
}

void Board::DrawUITop(Graphics* g)
{

	if (StageHasFog())

	{
		DrawTopRightUI(g);

	}


	if (mTimeStopCounter > 0)

	{
		g->SetColor(Color(200, 200, 200, 210));
		g->FillRect(0, 0, BOARD_WIDTH, BOARD_HEIGHT);

	}


	if (mApp->mGameScene == GameScenes::SCENE_PLAYING || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)

	{
		DrawProgressMeter(g);
		DrawLevel(g);

	}

	if (mStoreButton && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND)

	{
	
	mStoreButton->Draw(g);

	}


	if ((mApp->mGameMode == GameMode::GAMEMODE_UPSELL || mApp->mGameMode == GameMode::GAMEMODE_INTRO) && mCutScene->mUpsellHideBoard)

	{
		g->SetColor(Color(0, 0, 0));
		g->FillRect(0, 0, BOARD_WIDTH, BOARD_HEIGHT);

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL)

	{
	
	mCutScene->DrawUpsell(g);

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_INTRO)

	{
	
	mCutScene->DrawIntro(g);

	}


	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
	
	mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
		IsScaryPotterDaveTalking())

	{
		Graphics aScreenSpace(*g);
	
	aScreenSpace.mTransX -= mX;
	
	aScreenSpace.mTransY -= mY;
	
	mApp->DrawCrazyDave(&aScreenSpace);

	}


	if (mAdvice->mMessageStyle != MessageStyle::MESSAGE_STYLE_SLOT_MACHINE)

	{
	
	mAdvice->Draw(g);

	}


	if (mTimeStopCounter == 0 && mCursorObject->BeginDraw(g))

	{
	
	mCursorObject->Draw(g);
	
	mCursorObject->EndDraw(g);

	}


	mToolTip->Draw(g);
	DrawDebugText(g);
	DrawDebugObjectRects(g);
}

void Board::Draw(Graphics* g)
{

	if (mApp->GetDialog(Dialogs::DIALOG_STORE) || mApp->GetDialog(Dialogs::DIALOG_ALMANAC))
	
	return;

	g->SetLinearBlend(true);


	if (mDrawCount && mCutScene->mPreloaded)

	{
	
	int64_t aTickCount = SDL_GetTicks();
	
	int64_t aIntervalDraws = mDrawCount - mIntervalDrawCountStart;
	
	int64_t aInterval = aTickCount - mIntervalDrawTime;
	
	if (aInterval > 10000)
	
	{
		
	float aIntervalFPS = (aIntervalDraws * 1000 + 500) / aInterval;
		
	if (mMinFPS > aIntervalFPS)
		
	{
			
	mMinFPS = aIntervalFPS;
		
	}
		
	mIntervalDrawCountStart = mDrawCount;
		
	mIntervalDrawTime = aTickCount;
	
	}

	}
	else

	{
		ResetFPSStats();

	}


	mDrawCount++;
	DrawGameObjects(g);


	if (ModConfig::DEBUG_PANEL > 0 && mModDebugPanel)
		DrawModDebugPanel(g);
}

void Board::SetMustacheMode(bool theEnableMustache)
{

	mApp->PlayFoley(FoleyType::FOLEY_POLEVAULT);

	mMustacheMode = theEnableMustache;

	mApp->mMustacheMode = theEnableMustache;


	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	aZombie->EnableMustache(theEnableMustache);

	}
}

void Board::SetFutureMode(bool theEnableFuture)
{

	mApp->PlaySample(Sexy::SOUND_BOING);

	mFutureMode = theEnableFuture;

	mApp->mFutureMode = theEnableFuture;


	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	aZombie->EnableFuture(theEnableFuture);

	}
}

void Board::SetPinataMode(bool theEnablePinata)
{

	mApp->PlayFoley(FoleyType::FOLEY_JUICY);

	mPinataMode = theEnablePinata;

	mApp->mPinataMode = theEnablePinata;
}

void Board::SetDanceMode(bool theEnableDance)
{

	mApp->PlayFoley(FoleyType::FOLEY_DANCER);

	mDanceMode = theEnableDance;

	mApp->mDanceMode = theEnableDance;


	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	aZombie->EnableDance();

	}
}

void Board::SetSuperMowerMode(bool theEnableSuperMower)
{

	mApp->PlayFoley(FoleyType::FOLEY_ZAMBONI);

	mSuperMowerMode = theEnableSuperMower;

	mApp->mSuperMowerMode = theEnableSuperMower;


	for (LawnMower* aLawnMower : mLawnMowers)

	{
	
	if (aLawnMower->mDead)
			continue;
	
	aLawnMower->EnableSuperMower(theEnableSuperMower);

	}
}

void Board::SetDaisyMode(bool theEnableDaisy)
{

	mApp->PlaySample(SOUND_LOADINGBAR_FLOWER);

	mDaisyMode = theEnableDaisy;

	mApp->mDaisyMode = theEnableDaisy;
}

void Board::SetSukhbirMode(bool theEnableSukhbir)
{

	mApp->PlaySample(Sexy::SOUND_SUKHBIR);

	mSukhbirMode = theEnableSukhbir;

	mApp->mSukhbirMode = theEnableSukhbir;
}

void Board::DoTypingCheck(KeyCode theKey)
{

	if (mApp->mKonamiCheck->Check(theKey))

	{
	
	mApp->PlayFoley(FoleyType::FOLEY_DROP);
	
	return;

	}

	if (mApp->mMustacheCheck->Check(theKey) || mApp->mMoustacheCheck->Check(theKey))

	{
	
	SetMustacheMode(!mMustacheMode);
		ReportAchievement::GiveAchievement(mApp, MustacheMode, true);
	
	return;

	}

	if (mApp->mSuperMowerCheck->Check(theKey) || mApp->mSuperMowerCheck2->Check(theKey))

	{
	
	SetSuperMowerMode(!mSuperMowerMode);
	
	return;

	}

	if (mApp->mFutureCheck->Check(theKey))

	{
	
	SetFutureMode(!mFutureMode);
	
	return;

	}

	if (mApp->mPinataCheck->Check(theKey))

	{
	
	if (mApp->CanDoPinataMode())
	
	{
		
	SetPinataMode(!mPinataMode);
		
	return;
	
	}
		else
	
	{
		
	if (mApp->mGameScene == GameScenes::SCENE_PLAYING)
		
	{
				DisplayAdvice("[CANT_USE_CODE]", MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST, AdviceType::ADVICE_NONE);
		
	}
		
	mApp->PlaySample(Sexy::SOUND_BUZZER);
		
	return;
	
	}

	}

	if (mApp->mDanceCheck->Check(theKey))

	{
	
	if (mApp->CanDoDanceMode())
	
	{
		
	SetDanceMode(!mDanceMode);
		
	return;
	
	}
		else
	
	{
		
	if (mApp->mGameScene == GameScenes::SCENE_PLAYING)
		
	{
				DisplayAdvice("[CANT_USE_CODE]", MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST, AdviceType::ADVICE_NONE);
		
	}
		
	mApp->PlaySample(Sexy::SOUND_BUZZER);
		
	return;
	
	}

	}

	if (mApp->mDaisyCheck->Check(theKey))

	{
	
	if (mApp->CanDoDaisyMode())
	
	{
		
	SetDaisyMode(!mDaisyMode);
		
	return;
	
	}
		else
	
	{
		
	if (mApp->mGameScene == GameScenes::SCENE_PLAYING)
		
	{
				DisplayAdvice("[CANT_USE_CODE]", MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST, AdviceType::ADVICE_NONE);
		
	}
		
	mApp->PlaySample(Sexy::SOUND_BUZZER);
		
	return;
	
	}

	}

	if (mApp->mSukhbirCheck->Check(theKey))

	{
	
	SetSukhbirMode(!mSukhbirMode);
	
	return;

	}
}

void Board::KeyDown(KeyCode theKey)
{
	DoTypingCheck(theKey);

	// [PVZ-MOD] 锤僵尸关卡允许用 Z / X 代替鼠标左键挥锤，落点取当前鼠标位置。
	if (mApp->IsWhackAZombieLevel() && (theKey == 'z' || theKey == 'Z' || theKey == 'x' || theKey == 'X'))
	{
		int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;
		int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;
		if (mChallenge != nullptr)
			mChallenge->MouseDownWhackAZombie(aMouseX, aMouseY);
		return;
	}


	if (ModConfig::DEBUG_PANEL > 0)

	{
	
	if (theKey == KeyCode::KEYCODE_F1)
	
	{
		
	mModDebugPanel = !mModDebugPanel;
		
	return;
	
	}
	
	if (theKey == KeyCode::KEYCODE_F2)
	
	{
		
	mSunMoney += 1000;
		
	return;
	
	}
	
	if (theKey == KeyCode::KEYCODE_F3)
	
	{
		
	int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;
		
	int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;
		
	int aRow = PixelToGridY(aMouseX, aMouseY);
		
	if (aRow < 0) aRow = 0;
		
	if (aRow >= MAX_GRID_SIZE_Y) aRow = MAX_GRID_SIZE_Y - 1;
		
	AddZombieInRow(static_cast<ZombieType>(mModDebugSpawnType), aRow, 0);
		
	return;
	
	}
	
	if (theKey == KeyCode::KEYCODE_F4)
	
	{
		
	mModDebugSpawnType = (mModDebugSpawnType + 1) % 8;
		
	return;
	
	}
	
	if (theKey == KeyCode::KEYCODE_F5)
	
	{
		
	for (Zombie* aZombie : mZombies)
		
	{
			
	if (!aZombie->mDead)
				
	aZombie->DieNoLoot();
		
	}
		
	return;
	
	}
	
	if (theKey == KeyCode::KEYCODE_F6)
	
	{
		
	mModDebugInstantReload = !mModDebugInstantReload;
		
	return;
	
	}
	
	if (theKey == KeyCode::KEYCODE_F7)
	
	{
		
	mModDebugInvincible = !mModDebugInvincible;
		
	return;
	
	}
	
	if (theKey == KeyCode::KEYCODE_F8)
	
	{
		
	mLevelComplete = true;
		
	mBoardFadeOutCounter = 1;
		
	return;
	
	}

	}


	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO &&
	
	mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN &&
	
	mApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM)

	{
	
	mCutScene->KeyDown(theKey);

	}
	else if (theKey == KeyCode::KEYCODE_RETURN || theKey == KeyCode::KEYCODE_SPACE)

	{
	
	if (mApp->IsWhackAZombieLevel() && mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF)
	
	{
		
	mApp->CrazyDaveLeave();
		
	return;
	
	}
	
	if (IsScaryPotterDaveTalking() && mApp->mCrazyDaveMessageIndex != -1)
	
	{
		
	mChallenge->AdvanceCrazyDaveDialog();
	
	}
		else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)
	
	{
		
	mApp->mZenGarden->AdvanceCrazyDaveDialog();
	
	}
		else if (theKey == KeyCode::KEYCODE_SPACE && mApp->CanPauseNow())
	
	{
		
	mApp->PlaySample(Sexy::SOUND_PAUSE);
		
	mApp->DoPauseDialog();
	
	}

	}
	else if (theKey == KeyCode::KEYCODE_ESCAPE)

	{
	
	if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL)
	
	{
			RefreshSeedPacketFromCursor();
	
	}
		else if (CanInteractWithBoardButtons() && mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON)
	
	{
		
	mApp->DoNewOptions(false);
	
	}

	}
}

static void PvzpCrash()
{
	PVZP_ASSERT(false, "Crash{}", "!!!!");
}

void Board::KeyChar(char theChar)
{

	if (!mApp->mDebugKeysEnabled)
	
	return;

	PvzpLogLn("Board cheat key '{}'", theChar);


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	if (theChar == 'm')
	
	{
		
	if (!mApp->mZenGarden->IsZenGardenFull(true))
		
	{
				PottedPlant aPottedPlant;
			
	aPottedPlant.InitializePottedPlant(SeedType::SEED_MARIGOLD);
			
	aPottedPlant.mDrawVariation = static_cast<DrawVariation>(RandRangeInt(static_cast<int>(DrawVariation::VARIATION_MARIGOLD_WHITE), static_cast<int>(DrawVariation::VARIATION_MARIGOLD_LIGHT_GREEN)));
			
	mApp->mZenGarden->AddPottedPlant(&aPottedPlant);
		
	}
		
	return;
	
	}

	
	if (theChar == '+')
	
	{
		
	if (!mApp->mZenGarden->IsZenGardenFull(true))
		
	{
				PottedPlant aPottedPlant;
			
	aPottedPlant.InitializePottedPlant(mApp->mZenGarden->PickRandomSeedType());
			
	mApp->mZenGarden->AddPottedPlant(&aPottedPlant);
		
	}
		
	return;
	
	}

	
	if (theChar == 'a')
	
	{
		
	if (!mApp->mZenGarden->IsZenGardenFull(true))
		
	{
				PottedPlant aPottedPlant;
			
	aPottedPlant.InitializePottedPlant(mApp->mZenGarden->PickRandomSeedType());
			
	aPottedPlant.mPlantAge = PottedPlantAge::PLANTAGE_FULL;
			
	mApp->mZenGarden->AddPottedPlant(&aPottedPlant);
		
	}
		
	return;
	
	}

	
	if (theChar == 'f')
	
	{
		
	for (Plant* aPlant : mPlants)
		
	{
			
	if (aPlant->mDead)
					continue;
			
	if (GetZenToolAt(aPlant->mPlantCol, aPlant->mRow) == nullptr && aPlant->mPottedPlantIndex >= 0)
			
	{
					PottedPlant* aPottedPlant = mApp->mZenGarden->PottedPlantFromIndex(aPlant->mPottedPlantIndex);
					PottedPlantNeed aNeed = mApp->mZenGarden->GetPlantsNeed(aPottedPlant);
				
	if (aNeed == PottedPlantNeed::PLANTNEED_WATER)
				
	{
					
	aPlant->mHighlighted = true;
					
	mApp->mZenGarden->MouseDownWithFeedingTool(aPlant->mX, aPlant->mY, CursorType::CURSOR_TYPE_WATERING_CAN);
					
	return;
				
	}
					else if (aNeed == PottedPlantNeed::PLANTNEED_FERTILIZER)
				
	{
					
	aPlant->mHighlighted = true;
					
	if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FERTILIZER] <= PURCHASE_COUNT_OFFSET)
					
	{
						
	mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FERTILIZER] = PURCHASE_COUNT_OFFSET + 1;
					
	}
					
	mApp->mZenGarden->MouseDownWithFeedingTool(aPlant->mX, aPlant->mY, CursorType::CURSOR_TYPE_FERTILIZER);
					
	return;
				
	}
					else if (aNeed == PottedPlantNeed::PLANTNEED_BUGSPRAY)
				
	{
					
	aPlant->mHighlighted = true;
					
	if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_BUG_SPRAY] <= PURCHASE_COUNT_OFFSET)
					
	{
						
	mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_BUG_SPRAY] = PURCHASE_COUNT_OFFSET + 1;
					
	}
					
	mApp->mZenGarden->MouseDownWithFeedingTool(aPlant->mX, aPlant->mY, CursorType::CURSOR_TYPE_BUG_SPRAY);
					
	return;
				
	}
					else if (aNeed == PottedPlantNeed::PLANTNEED_PHONOGRAPH)
				
	{
					
	aPlant->mHighlighted = true;
					
	mApp->mZenGarden->MouseDownWithFeedingTool(aPlant->mX, aPlant->mY, CursorType::CURSOR_TYPE_PHONOGRAPH);
					
	return;
				
	}
			
	}
		
	}
		
	return;
	
	}

	
	if (theChar == 'r')
	
	{
		
	for (Plant* aPlant : mPlants)
		
	{
			
	if (aPlant->mDead)
					continue;
			
	if (aPlant->mPottedPlantIndex >= 0)
			
	{
					PVZP_ASSERT(aPlant->mPottedPlantIndex < mApp->mPlayerInfo->mNumPottedPlants);
					PottedPlant* aPottedPlant = &mApp->mPlayerInfo->mPottedPlant[aPlant->mPottedPlantIndex];
				
	mApp->mZenGarden->ResetPlantTimers(aPottedPlant);
			
	}
		
	}
		
	return;
	
	}

	
	if (theChar == 's')
	
	{
		
	if (mApp->mZenGarden->IsStinkySleeping())
		
	{
			
	mApp->mZenGarden->WakeStinky();
		
	}
			else
		
	{
			
	mApp->mZenGarden->ResetStinkyTimers();
		
	}
		
	return;
	
	}

	
	if (theChar == 'c')
	
	{
		
	if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_CHOCOLATE] < PURCHASE_COUNT_OFFSET)
		
	{
			
	mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_CHOCOLATE] = PURCHASE_COUNT_OFFSET + 1;
		
	}
			else
		
	{
			
	mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_CHOCOLATE]++;
		
	}
		
	return;
	
	}

	
	if (theChar == ']')
	
	{
			PottedPlant* aPottedPlant = mApp->mZenGarden->GetPottedPlantInWheelbarrow();
		
	if (aPottedPlant)
		
	{
			
	aPottedPlant->mSeedType = static_cast<SeedType>(static_cast<int>(aPottedPlant->mSeedType) + 1);
			
	if (aPottedPlant->mSeedType == SeedType::SEED_GATLINGPEA)
			
	{
				
	aPottedPlant->mSeedType = SeedType::SEED_PEASHOOTER;
			
	}
			
	if (aPottedPlant->mSeedType == SeedType::SEED_FLOWERPOT)
			
	{
				
	aPottedPlant->mSeedType = SeedType::SEED_KERNELPULT;
			
	}
		
	}
		
	return;
	
	}

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)

	{
	
	if (theChar == 'f')
	
	{
		
	if (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_FOOD] <= PURCHASE_COUNT_OFFSET)
		
	{
			
	mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_FOOD] = PURCHASE_COUNT_OFFSET + 1;
		
	}
		
	mChallenge->TreeOfWisdomFertilize();
	
	}
		else if (theChar == 'g')
	
	{
		
	mChallenge->TreeOfWisdomGrow();
	
	}
		else if (theChar == 'b')
	
	{
		
	mChallenge->mChallengeStateCounter = 1;
	
	}
		else if (theChar == '0')
	
	{
		
	mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()] = 0;
		
	mChallenge->TreeOfWisdomGrow();
	
	}
		else if (theChar == '1')
	
	{
		
	mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()] = 9;
		
	mChallenge->TreeOfWisdomGrow();
	
	}
		else if (theChar == '2')
	
	{
		
	mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()] = 19;
		
	mChallenge->TreeOfWisdomGrow();
	
	}
		else if (theChar == '3')
	
	{
		
	mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()] = 29;
		
	mChallenge->TreeOfWisdomGrow();
	
	}
		else if (theChar == '4')
	
	{
		
	mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()] = 39;
		
	mChallenge->TreeOfWisdomGrow();
	
	}
		else if (theChar == '5')
	
	{
		
	mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()] = 49;
		
	mChallenge->TreeOfWisdomGrow();
	
	}
		else if (theChar == '6')
	
	{
		
	mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()] = 98;
		
	mChallenge->TreeOfWisdomGrow();
	
	}
		else if (theChar == '7')
	
	{
		
	mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()] = 498;
		
	mChallenge->TreeOfWisdomGrow();
	
	}
		else if (theChar == '8')
	
	{
		
	mApp->mPlayerInfo->mChallengeRecords[mApp->GetCurrentChallengeIndex()] = 998;
		
	mChallenge->TreeOfWisdomGrow();
	
	}

	
	return;

	}


	if (theChar == '<')

	{
	
	mApp->DoNewOptions(false);

	}
	else if (theChar == 'l')

	{
	
	mApp->DoCheatDialog();

	}
	else if (theChar == '#')

	{
	
	if (mApp->IsSurvivalMode())
	
	{
		
	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
		
	{
			
	return;
		
	}

		
	mCurrentWave = mNumWaves;
		
	mChallenge->mSurvivalStage += 5;
			RemoveAllZombies();
			FadeOutLevel();
	
	}

	}
	else if (theChar == '!')

	{
	
	mApp->mBoardResult = BoardResult::BOARDRESULT_CHEAT;
	
	if (IsLastStandStageWithRepick())
	
	{
		
	if (mNextSurvivalStageCounter == 0)
		
	{
			
	mCurrentWave = mNumWaves;
				RemoveAllZombies();
				FadeOutLevel();
		
	}
	
	}
		else if ((mApp->IsScaryPotterLevel() && !IsFinalScaryPotterStage()) || mApp->IsEndlessIZombie(mApp->mGameMode))
	
	{
		
	if (mNextSurvivalStageCounter == 0)
		
	{
				RemoveAllZombies();
				FadeOutLevel();
		
	}
	
	}
		else if (mApp->IsSurvivalMode())
	
	{
		
	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
		
	{
			
	return;
		
	}

		
	mCurrentWave = mNumWaves;
		
	//if (!IsSurvivalStageWithRepick())
		
	//{
				RemoveAllZombies();
		
	//}
			FadeOutLevel();
	
	}
		else
	
	{
			RemoveAllZombies();
			FadeOutLevel();
		
	mBoardFadeOutCounter = 200;
	
	}

	}
	else if (theChar == '+')

	{
	
	mApp->mBoardResult = BoardResult::BOARDRESULT_CHEAT;
	
	if (IsLastStandStageWithRepick())
	
	{
		
	if (mNextSurvivalStageCounter == 0)
		
	{
			
	mCurrentWave = mNumWaves;
				RemoveAllZombies();
				FadeOutLevel();
		
	}
	
	}
		else if ((mApp->IsScaryPotterLevel() && !IsFinalScaryPotterStage()) || mApp->IsEndlessIZombie(mApp->mGameMode))
	
	{
		
	if (mNextSurvivalStageCounter == 0)
		
	{
				RemoveAllZombies();
				FadeOutLevel();
		
	}
	
	}
		else if (mApp->IsSurvivalEndless(mApp->mGameMode))
	
	{
		
	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
		
	{
			
	return;
		
	}

		
	mCurrentWave = mNumWaves;
			RemoveAllZombies();
			FadeOutLevel();
	
	}
		else if (mApp->IsSurvivalMode())
	
	{
		
	mChallenge->mSurvivalStage = 5;
			RemoveAllZombies();
			FadeOutLevel();
		
	mBoardFadeOutCounter = 200;
	
	}
		else
	
	{
			RemoveAllZombies();
			FadeOutLevel();
		
	mBoardFadeOutCounter = 200;
	
	}

	}
	else if (theChar == '8')

	{
	
	mApp->mEasyPlantingCheat = !mApp->mEasyPlantingCheat;

	}
	else if (theChar == '7')

	{
	
	mApp->ToggleSlowMo();

	}
	else if (theChar == '6')

	{
	
	mApp->ToggleFastMo();

	}
	else if (theChar == 'z')

	{
	
	mDebugTextMode = static_cast<DebugTextMode>(static_cast<int>(mDebugTextMode) + 1);
	
	if (mDebugTextMode > DebugTextMode::DEBUG_TEXT_COLLISION)
	
	{
		
	mDebugTextMode = DebugTextMode::DEBUG_TEXT_NONE;
	
	}

	}


	if (mApp->mGameScene != GameScenes::SCENE_PLAYING)

	{
	
	return;

	}


	Zombie* aBossZombie = GetBossZombie();

	if (aBossZombie && !aBossZombie->IsDeadOrDying())

	{
	
	if (theChar == 'b')
	
	{
		
	aBossZombie->mBossBungeeCounter = 0;
		
	return;
	
	}
	
	if (theChar == 'u')
	
	{
		
	aBossZombie->mSummonCounter = 0;
		
	return;
	
	}
	
	if (theChar == 's')
	
	{
		
	aBossZombie->mBossStompCounter = 0;
		
	return;
	
	}
	
	if (theChar == 'r')
	
	{
		
	aBossZombie->BossRVAttack();
		
	return;
	
	}
	
	if (theChar == 'h')
	
	{
		
	aBossZombie->mBossHeadCounter = 0;
		
	return;
	
	}
	
	if (theChar == 'd')
	
	{
		
	aBossZombie->TakeDamage(10000, 0U);
		
	return;
	
	}

	}


	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2)

	{
	
	if (theChar == 'w')
	
	{
		
	AddZombie(ZombieType::ZOMBIE_WALLNUT_HEAD, Zombie::ZOMBIE_WAVE_DEBUG);
		
	return;
	
	}
	
	if (theChar == 't')
	
	{
		
	AddZombie(ZombieType::ZOMBIE_TALLNUT_HEAD, Zombie::ZOMBIE_WAVE_DEBUG);
		
	return;
	
	}
	
	if (theChar == 'j')
	
	{
		
	AddZombie(ZombieType::ZOMBIE_JALAPENO_HEAD, Zombie::ZOMBIE_WAVE_DEBUG);
		
	return;
	
	}
	
	if (theChar == 'g')
	
	{
		
	AddZombie(ZombieType::ZOMBIE_GATLING_HEAD, Zombie::ZOMBIE_WAVE_DEBUG);
		
	return;
	
	}
	
	if (theChar == 's')
	
	{
		
	AddZombie(ZombieType::ZOMBIE_SQUASH_HEAD, Zombie::ZOMBIE_WAVE_DEBUG);
		
	return;
	
	}

	}


	if (theChar == 'q')

	{
	
	if (mApp->IsSurvivalEndless(mApp->mGameMode))
	
	{
		
	mApp->mEasyPlantingCheat = true;
		
	for (int y = 0; y < MAX_GRID_SIZE_X; y++)
		
	{
			
	for (int x = 0; x < MAX_GRID_SIZE_Y; x++)
			
	{
				
	if (CanPlantAt(x, y, SeedType::SEED_LILYPAD) == PlantingReason::PLANTING_OK)
				
	{
					
	AddPlant(x, y, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
				
	}
				
	if (CanPlantAt(x, y, SeedType::SEED_PUMPKINSHELL) == PlantingReason::PLANTING_OK)
				
	{
					
	if (x <= 6 || IsPoolSquare(x, y))
					
	{
						
	AddPlant(x, y, SeedType::SEED_PUMPKINSHELL, SeedType::SEED_NONE);
					
	}
				
	}
				
	if (CanPlantAt(x, y, SeedType::SEED_GATLINGPEA) == PlantingReason::PLANTING_OK)
				
	{
					
	if (x < 5)
					
	{
						
	AddPlant(x, y, SeedType::SEED_GATLINGPEA, SeedType::SEED_NONE);
					
	}
						else if (x == 5)
					
	{
						
	AddPlant(x, y, SeedType::SEED_TORCHWOOD, SeedType::SEED_NONE);
					
	}
						else if (x == 6)
					
	{
						
	AddPlant(x, y, SeedType::SEED_SPLITPEA, SeedType::SEED_NONE);
					
	}
						else if (y == 2 || y == 3)
					
	{
						
	AddPlant(x, y, SeedType::SEED_GLOOMSHROOM, SeedType::SEED_NONE);
						
	if (CanPlantAt(x, y, SeedType::SEED_INSTANT_COFFEE) == PlantingReason::PLANTING_OK)
						
	{
							
	AddPlant(x, y, SeedType::SEED_INSTANT_COFFEE, SeedType::SEED_NONE);
						
	}
					
	}
				
	}
			
	}
		
	}
	
	}
		else if (mApp->IsIZombieLevel())
	
	{
		
	mApp->mEasyPlantingCheat = true;
		
	for (int i = 0; i < 5; i++)
		
	{
			
	mChallenge->IZombiePlaceZombie(ZombieType::ZOMBIE_FOOTBALL, 6, i);
		
	}
	
	}
		else
	
	{
		
	mApp->mEasyPlantingCheat = true;
		
	for (int y = 0; y < MAX_GRID_SIZE_Y; ++y)
		
	{
			
	for (int x = 0; x < MAX_GRID_SIZE_X; ++x)
			
	{
				
	if (StageHasRoof() && CanPlantAt(x, y, SeedType::SEED_FLOWERPOT) == PlantingReason::PLANTING_OK)
				
	{
					
	AddPlant(x, y, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
				
	}
				
	if (CanPlantAt(x, y, SeedType::SEED_LILYPAD) == PlantingReason::PLANTING_OK)
				
	{
					
	AddPlant(x, y, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
				
	}
				
	if (CanPlantAt(x, y, SeedType::SEED_THREEPEATER) == PlantingReason::PLANTING_OK)
				
	{
					
	AddPlant(x, y, SeedType::SEED_THREEPEATER, SeedType::SEED_NONE);
				
	}
			
	}
		
	}

		
	if (!mChallenge->UpdateZombieSpawning())
		
	{
			
	int aWavesRemaining = std::min(mNumWaves - mCurrentWave, 20);
			
	while (aWavesRemaining)
			
	{
					SpawnZombieWave();
				
	aWavesRemaining--;
			
	}
		
	}

		
	if (mApp->IsScaryPotterLevel())
		
	{
			
	for (GridItem* aGridItem : mGridItems)
			
	{
				
	if (aGridItem->mDead)
						continue;
				
	if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT)
				
	{
					
	mChallenge->ScaryPotterOpenPot(aGridItem);
				
	}
			
	}
		
	}
	
	}

	
	return;

	}


	if (theChar == 'O')

	{
	
	mApp->mEasyPlantingCheat = true;
	
	for (int y = 0; y < MAX_GRID_SIZE_Y; y++)
	
	{
		
	for (int x = 0; x < 3; x++)
		
	{
			
	if (CanPlantAt(x, y, SeedType::SEED_FLOWERPOT) == PlantingReason::PLANTING_OK)
			
	{
				
	AddPlant(x, y, SeedType::SEED_FLOWERPOT, SeedType::SEED_NONE);
			
	}
		
	}
	
	}
	
	return;

	}


	if (theChar == '?' || theChar == '/')

	{
	
	if (mHugeWaveCountDown > 0)
	
	{
		
	mHugeWaveCountDown = 1;
	
	}
		else
	
	{
		
	mZombieCountDown = 6;
	
	}
	
	return;

	}


	if (theChar == 'b')

	{
	
	AddZombie(ZombieType::ZOMBIE_BUNGEE, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'o')

	{
	
	AddZombie(ZombieType::ZOMBIE_FOOTBALL, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 's')

	{
	
	AddZombie(ZombieType::ZOMBIE_DOOR, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'L')

	{
	
	AddZombie(ZombieType::ZOMBIE_LADDER, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'y')

	{
	
	AddZombie(ZombieType::ZOMBIE_YETI, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'a')

	{
	
	AddZombie(ZombieType::ZOMBIE_FLAG, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'w')

	{
	
	AddZombie(ZombieType::ZOMBIE_NEWSPAPER, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'F')

	{
	
	AddZombie(ZombieType::ZOMBIE_BALLOON, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'n')

	{
	
	if (StageHasPool())
	
	{
		
	AddZombie(ZombieType::ZOMBIE_SNORKEL, Zombie::ZOMBIE_WAVE_DEBUG);
	
	}

	}

	if (theChar == 'c')

	{
	
	AddZombie(ZombieType::ZOMBIE_TRAFFIC_CONE, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'm')

	{
	
	AddZombie(ZombieType::ZOMBIE_DANCER, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'h')

	{
	
	AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	//if (theChar == 'H'

	//{

	//
	AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);

	//
	AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);

	//
	AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);

	//
	AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);

	//
	AddZombie(ZombieType::ZOMBIE_PAIL, Zombie::ZOMBIE_WAVE_DEBUG);

	//
	return;

	//}

	if (theChar == 'D')

	{
	
	AddZombie(ZombieType::ZOMBIE_DIGGER, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'p')

	{
	
	AddZombie(ZombieType::ZOMBIE_POLEVAULTER, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'P')

	{
	
	AddZombie(ZombieType::ZOMBIE_POGO, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'R')

	{
	
	if (StageHasPool())
	
	{
		
	AddZombie(ZombieType::ZOMBIE_DOLPHIN_RIDER, Zombie::ZOMBIE_WAVE_DEBUG);
	
	}
	
	return;

	}
	else if(theChar == 'j')

	{
	
	AddZombie(ZombieType::ZOMBIE_JACK_IN_THE_BOX, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'g')

	{
	
	AddZombie(ZombieType::ZOMBIE_GARGANTUAR, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'G')

	{
	
	AddZombie(ZombieType::ZOMBIE_REDEYE_GARGANTUAR, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'i')

	{
	
	AddZombie(ZombieType::ZOMBIE_ZAMBONI, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'C')

	{
	
	AddZombie(ZombieType::ZOMBIE_CATAPULT, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == '1')

	{
	
	Plant* aPlant = GetTopPlantAt(0, 0, PlantPriority::TOPPLANT_ANY);
	
	if (aPlant)
	
	{
		
	aPlant->Die();
		
	mChallenge->ZombieAtePlant(aPlant);
		
	return;
	
	}

	}

	if (theChar == 'B')

	{
	
	mFogBlownCountDown = 2200;
	
	return;

	}

	if (theChar == 't')

	{
	
	if (!CanAddBobSled())
	
	{
		
	int aRow = Rand(5);
		
	int aPos = 400;
		
	if (StageHasPool())
		
	{
			
	aRow = Rand(2);
		
	}
			else if (StageHasRoof())
		
	{
			
	aPos = 500;
		
	}
		
	mIceTimer[aRow] = 3000;
		
	mIceMinX[aRow] = aPos;
	
	}

	
	AddZombie(ZombieType::ZOMBIE_BOBSLED, Zombie::ZOMBIE_WAVE_DEBUG);
	
	return;

	}

	if (theChar == 'r')

	{
		SpawnZombiesFromGraves();
	
	return;

	}

	if (theChar == '0')

	{
	
	AddSunMoney(100);
	
	mApp->PlaySample(SOUND_BUTTONCLICK);
	
	return;

	}

	if (theChar == '9')

	{
	
	AddSunMoney(999999);
	
	mApp->PlaySample(SOUND_BUTTONCLICK);
	
	return;

	}

	if (theChar == '$')

	{
	
	mApp->mPlayerInfo->AddCoins(100);
	
	mApp->PlaySample(SOUND_BUTTONCLICK);
		ShowCoinBank();
	
	return;

	}

	if (theChar == '-')

	{
	
	mSunMoney -= 100;
	
	mSunMoney = std::max(mSunMoney, 0);
	
	return;

	}


	if (theChar == '%')

	{
	
	mApp->SwitchScreenMode(mApp->mIsWindowed, !mApp->Is3DAccelerated(), false);

	}

	if (theChar == 'M')

	{
	
	mApp->mMusic->mBurstOverride -= 2 - (mApp->mMusic->mBurstOverride != 1);
	
	return;

	}


	if (theChar == '\3' && mApp->mCtrlDown && mApp->mCheatKeys)

	{
		PvzpCrash();

	
	if (mHugeWaveCountDown > 0)
	
	{
		
	mHugeWaveCountDown = 1;
	
	}
		else
	
	{
		
	mZombieCountDown = 6;
	
	}

	}
}

void Board::AddSunMoney(int theAmount)
{

	mSunMoney += theAmount;

	mSunMoney = std::min(mSunMoney, 9990);

	if (mSunMoney >= 8000)
		ReportAchievement::GiveAchievement(mApp, SunnyDays, true);
}

int Board::CountSunBeingCollected()
{

	int aCount = 0;

	for (Coin* aCoin : mCoins)

	{
	
	if (aCoin->mDead)
			continue;
	
	if (aCoin->mIsBeingCollected && aCoin->IsSun())
	
	{
		
	aCount += aCoin->GetSunValue();
	
	}

	}

	return aCount;
}

int Board::CountCoinsBeingCollected()
{

	int aCount = 0;

	for (Coin* aCoin : mCoins)

	{
	
	if (aCoin->mDead)
			continue;
	
	if (aCoin->mIsBeingCollected && aCoin->IsMoney())
	
	{
		
	aCount += aCoin->GetCoinValue(aCoin->mType);
	
	}

	}

	return aCount;
}

bool Board::TakeSunMoney(int theAmount)
{

	if (CanTakeSunMoney(theAmount))

	{
	
	mSunMoney -= theAmount;
	
	return true;

	}


	mApp->PlaySample(Sexy::SOUND_BUZZER);

	mOutOfMoneyCounter = 70;

	return false;
}

bool Board::CanTakeSunMoney(int theAmount)
{

	return theAmount <= mSunMoney + CountSunBeingCollected();
}

void Board::ProcessDeleteQueue()
{

	{
	
	for (Plant* aPlant : mPlants)
	
	{
		
	if (aPlant->mDead)
		
	{
			
	mPlants.DataArrayFree(aPlant);
		
	}
	
	}

	}

	{
	
	for (Zombie* aZombie : mZombies)
	
	{
		
	if (aZombie->mDead)
		
	{
			
	mZombies.DataArrayFree(aZombie);
		
	}
	
	}

	}

	{
	
	for (Projectile* aProjectile : mProjectiles)
	
	{
		
	if (aProjectile->mDead)
		
	{
			
	mProjectiles.DataArrayFree(aProjectile);
		
	}
	
	}

	}

	{
	
	for (Coin* aCoin : mCoins)
	
	{
		
	if (aCoin->mDead)
		
	{
			
	mCoins.DataArrayFree(aCoin);
		
	}
	
	}

	}

	{
	
	for (LawnMower* aLawnMower : mLawnMowers)
	
	{
		
	if (aLawnMower->mDead)
		
	{
			
	mLawnMowers.DataArrayFree(aLawnMower);
		
	}
	
	}

	}

	{
	
	for (GridItem* aGridItem : mGridItems)
	
	{
		
	if (aGridItem->mDead)
		
	{
			
	mGridItems.DataArrayFree(aGridItem);
		
	}
	
	}

	}
}

bool Board::HasConveyorBeltSeedBank()
{

	return
	
	mApp->IsFinalBossLevel() ||
	
	mApp->IsMiniBossLevel() ||
	
	mApp->IsShovelLevel() ||
	
	mApp->IsWallnutBowlingLevel() ||
	
	mApp->IsLittleTroubleLevel() ||
	
	mApp->IsStormyNightLevel() ||
	
	mApp->IsBungeeBlitzLevel() ||
	
	(mApp->IsAdventureMode() && mLevel == 50) ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL;
}

int Board::GetNumSeedsInBank()
{

	if (mApp->IsScaryPotterLevel())

	{
	
	return 1;

	}

	if (mApp->IsWhackAZombieLevel())

	{
	
	return 3;

	}

	if (mApp->IsChallengeWithoutSeedBank())

	{
	
	return 0;

	}

	if (HasConveyorBeltSeedBank())

	{
	
	return 10;

	}

	if (mApp->IsSlotMachineLevel())

	{
	
	return 3;

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE)

	{
	
	return 6;

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST)

	{
	
	return 0;

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)

	{
	
	return 2;

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1 || mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2 ||
	
	mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3 || mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4)

	{
	
	return 3;

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5 || mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6 ||
	
	mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7)

	{
	
	return 4;

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8)

	{
	
	return 6;

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9)

	{
	
	return 8;

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)

	{
	
	return 9;

	}


	if (mApp->IsAdventureMode() && mLevel == 55)
	{
		return 10;
	}

	int aNumSeeds = mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] + 6;

	int aSeedsAvailable = mApp->GetSeedsAvailable();

	return std::min(aNumSeeds, aSeedsAvailable);
}

bool Board::StageIsNight()
{

	return
	
	mBackground == BackgroundType::BACKGROUND_2_NIGHT ||
	
	mBackground == BackgroundType::BACKGROUND_4_FOG ||
	
	mBackground == BackgroundType::BACKGROUND_6_BOSS ||
	
	mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
	
	mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM;
}

bool Board::StageHasGraveStones()
{

	if (mApp->IsWallnutBowlingLevel() ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_POGO_PARTY ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND ||
	
	mApp->IsIZombieLevel() ||
	
	mApp->IsScaryPotterLevel())
	
	return false;


	return mBackground == BackgroundType::BACKGROUND_2_NIGHT;
}

bool Board::StageHasRoof()
{

	return (mBackground == BackgroundType::BACKGROUND_5_ROOF || mBackground == BackgroundType::BACKGROUND_6_BOSS);
}

bool Board::StageHasPool()
{

	return (mBackground == BackgroundType::BACKGROUND_3_POOL || mBackground == BackgroundType::BACKGROUND_4_FOG);
}

bool Board::StageHas6Rows()
{

	return (mBackground == BackgroundType::BACKGROUND_3_POOL || mBackground == BackgroundType::BACKGROUND_4_FOG);
}

bool Board::StageHasZombieWalkInFromRight()
{

	if (mApp->IsWhackAZombieLevel() ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
	
	mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM ||
	
	mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM ||
	
	mApp->IsFinalBossLevel() ||
	
	mApp->IsIZombieLevel() ||
	
	mApp->IsSquirrelLevel() ||
	
	mApp->IsScaryPotterLevel())
	
	return false;


	return true;
}

bool Board::StageHasFog()
{

	return !mApp->IsStormyNightLevel() && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL && mBackground == BackgroundType::BACKGROUND_4_FOG;
}

bool Board::StageIsDayWithoutPool() {

	return mBackground == BackgroundType::BACKGROUND_1_DAY;
}

bool Board::StageIsDayWithPool() {

	return mBackground == BackgroundType::BACKGROUND_3_POOL;
}

int Board::LeftFogColumn()
{

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_AIR_RAID)	
	return 6;

	if (!mApp->IsAdventureMode())									
	return 5;

	if (mLevel == 31)												
	return 6;

	if (mLevel >= 32 && mLevel <= 36)								
	return 5;

	if (mLevel >= 37 && mLevel <= 40)								
	return 4;
	PVZP_ASSERT(false);

	unreachable();
}

int Board::GetSeedPacketPositionX(int theIndex)
{

	if (mApp->IsSlotMachineLevel())		
	return theIndex * 59 + 247;

	if (HasConveyorBeltSeedBank())		
	return theIndex * 50 + 91;


	if (mSeedBank->mNumPackets <= 7)	
	return theIndex * 59 + 85;
	else if (mSeedBank->mNumPackets == 8)
	return theIndex * 54 + 81;
	else if (mSeedBank->mNumPackets == 9)
	return theIndex * 52 + 80;
	else								
	return theIndex * 51 + 79;
}

int Board::GetSeedBankExtraWidth()
{

	int aNumPackets = mSeedBank->mNumPackets;

	return aNumPackets <= 6 ? 0 : aNumPackets == 7 ? 60 : aNumPackets == 8 ? 76 : aNumPackets == 9 ? 112 : 153;
}

void Board::OffsetYForPlanting(int& theY, SeedType theSeedType)
{

	if (Plant::IsFlying(theSeedType) || theSeedType == SeedType::SEED_GRAVEBUSTER)

	{
		theY += 15;

	}

	if (theSeedType == SeedType::SEED_SPIKEWEED || theSeedType == SeedType::SEED_SPIKEROCK)

	{
		theY -= 15;

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mBackground == BackgroundType::BACKGROUND_GREENHOUSE)

	{
		theY -= 25;

	}
}

int Board::PlantingPixelToGridX(int theX, int theY, SeedType theSeedType)
{
	OffsetYForPlanting(theY, theSeedType);

	return PixelToGridX(theX, theY);
}

int Board::PlantingPixelToGridY(int theX, int theY, SeedType theSeedType)
{
	OffsetYForPlanting(theY, theSeedType);


	int aGridY = PixelToGridY(theX, theY);

	if (theSeedType == SeedType::SEED_INSTANT_COFFEE)

	{
	
	int aGridX = PixelToGridX(theX, theY);

	
	Plant* aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
	
	if (aPlant && aPlant->mIsAsleep)
	
	{
		
	return aGridY;
	
	}

	
	int aGridYDown = PixelToGridY(theX, theY + 30);
	
	if (aGridYDown != aGridY)
	
	{
		
	Plant* aPlantDown = GetTopPlantAt(aGridX, aGridYDown, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
		
	if (aPlantDown && aPlantDown->mIsAsleep)
		
	{
			
	return aGridYDown;
		
	}
	
	}

	
	int aGridYUp = PixelToGridY(theX, theY - 50);
	
	if (aGridYUp != aGridY)
	
	{
		
	Plant* aPlantUp = GetTopPlantAt(aGridX, aGridYUp, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
		
	if (aPlantUp && aPlantUp->mIsAsleep)
		
	{
			
	return aGridYUp;
		
	}
	
	}

	}

	return aGridY;
}

int Board::PixelToGridX(int theX, int theY)
{

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	if (mBackground == BackgroundType::BACKGROUND_GREENHOUSE ||
		
	mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
		
	mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
	
	{
		
	return mApp->mZenGarden->PixelToGridX(theX, theY);
	
	}

	}


	if (theX < LAWN_XMIN)
	
	return -1;


	return std::clamp((theX - LAWN_XMIN) / 80, 0, MAX_GRID_SIZE_X - 1);
}

int Board::PixelToGridXKeepOnBoard(int theX, int theY)
{

	int aGridX = PixelToGridX(theX, theY);

	return std::max(aGridX, 0);
}

int Board::PixelToGridY(int theX, int theY)
{

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	if (mBackground == BackgroundType::BACKGROUND_GREENHOUSE ||
		
	mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
		
	mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
	
	{
		
	return mApp->mZenGarden->PixelToGridY(theX, theY);
	
	}

	}


	int aGridX = PixelToGridX(theX, theY);

	if (aGridX == -1 || theY < LAWN_YMIN)
	
	return -1;


	if (StageHasRoof())

	{
	
	if (aGridX < 5)
	
	{
			theY -= (4 - aGridX) * 20;
	
	}
	
	return std::clamp((theY - LAWN_YMIN) / 85, 0, MAX_GRID_SIZE_Y - 2);

	}
	else if (StageHasPool())

	{
	
	return std::clamp((theY - LAWN_YMIN) / 85, 0, MAX_GRID_SIZE_Y - 1);

	}
	else

	{
	
	return std::clamp((theY - LAWN_YMIN) / 100, 0, MAX_GRID_SIZE_Y - 2);

	}
}

int Board::PixelToGridYKeepOnBoard(int theX, int theY)
{

	int aGridY = PixelToGridY(std::max(theX, 80), theY);

	return std::max(aGridY, 0);
}

int Board::GridToPixelX(int theGridX, int theGridY)
{
	PVZP_ASSERT(theGridX >= 0 && theGridX < MAX_GRID_SIZE_X);
	PVZP_ASSERT(theGridY >= 0 && theGridY < MAX_GRID_SIZE_Y);

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	if (mBackground == BackgroundType::BACKGROUND_GREENHOUSE ||
		
	mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
		
	mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
	
	{
		
	return mApp->mZenGarden->GridToPixelX(theGridX, theGridY);
	
	}

	}


	return theGridX * 80 + LAWN_XMIN;
}

float Board::GetPosYBasedOnRow(float thePosX, int theRow)
{

	if (StageHasRoof())

	{
	
	float aSlopeOffset = 0.0f;
	
	if (thePosX < 440.0f)
	
	{
		
	aSlopeOffset = (440.0f - thePosX) * 0.25f;
	
	}

	
	return GridToPixelY(8, theRow) + aSlopeOffset;

	}


	return GridToPixelY(0, theRow);
}

int Board::GridToPixelY(int theGridX, int theGridY)
{
	PVZP_ASSERT(theGridX >= 0 && theGridX < MAX_GRID_SIZE_X);
	PVZP_ASSERT(theGridY >= 0 && theGridY < MAX_GRID_SIZE_Y);

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	if (mBackground == BackgroundType::BACKGROUND_GREENHOUSE ||
		
	mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
		
	mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM)
	
	{
		
	return mApp->mZenGarden->GridToPixelY(theGridX, theGridY);
	
	}

	}


	int aY;

	if (StageHasRoof())

	{
	
	int aSlopeOffset;
	
	if (theGridX < 5)
	
	{
		
	aSlopeOffset = (5 - theGridX) * 20;
	
	}
		else
	
	{
		
	aSlopeOffset = 0;
	
	}
	
	aY = theGridY * 85 + aSlopeOffset + LAWN_YMIN - 10;

	}
	else if (StageHasPool())

	{
	
	aY = theGridY * 85 + LAWN_YMIN;

	}
	else

	{
	
	aY = theGridY * 100 + LAWN_YMIN;

	}


	if (theGridX != -1 && mGridSquareType[theGridX][theGridY] == GridSquareType::GRIDSQUARE_HIGH_GROUND)

	{
	
	aY -= HIGH_GROUND_HEIGHT;

	}


	return aY;
}

ZombieID Board::ZombieGetID(Zombie* theZombie)
{

	return static_cast<ZombieID>(mZombies.DataArrayGetID(theZombie));
}

Zombie* Board::ZombieGet(ZombieID theZombieID)
{

	return mZombies.DataArrayGet(static_cast<unsigned int>(theZombieID));
}

Zombie* Board::ZombieTryToGet(ZombieID theZombieID)
{

	return mZombies.DataArrayTryToGet(static_cast<unsigned int>(theZombieID));
}

int GetRectOverlap(const Rect& rect1, const Rect& rect2)
{

	return std::min(rect1.mX + rect1.mWidth, rect2.mX + rect2.mWidth) -
		std::max(rect1.mX, rect2.mX);
}

bool GetCircleRectOverlap(int theCircleX, int theCircleY, int theRadius, const Rect& theRect)
{

	int aNearX = std::clamp(theCircleX, theRect.mX, theRect.mX + theRect.mWidth);

	int aNearY = std::clamp(theCircleY, theRect.mY, theRect.mY + theRect.mHeight);

	int dx = theCircleX - aNearX;

	int dy = theCircleY - aNearY;

	return dx * dx + dy * dy <= theRadius * theRadius;
}

void Board::KillAllPlantsInRadius(int theX, int theY, int theRadius)
{

	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	if (GetCircleRectOverlap(theX, theY, theRadius, aPlant->GetPlantRect()))
	
	{
		
	mPlantsEaten++;
		
	aPlant->Die();
	
	}

	}
}

unsigned int Board::SeedNotRecommendedForLevel(SeedType theSeedType)
{
	unsigned int aNotRec = 0;

	if (Plant::IsNocturnal(theSeedType) && !StageIsNight())

	{
	
	SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NOCTURNAL, true);

	}

	if (theSeedType == SeedType::SEED_INSTANT_COFFEE && StageIsNight())

	{
	
	SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_AT_NIGHT, true);

	}

	if (theSeedType == SeedType::SEED_GRAVEBUSTER && !StageHasGraveStones())

	{
	
	SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_GRAVES, true);

	}

	if (theSeedType == SeedType::SEED_PLANTERN && !StageHasFog())

	{
	
	SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_FOG, true);

	}

	if (theSeedType == SeedType::SEED_FLOWERPOT && !StageHasRoof())

	{
	
	SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_ROOF, true);

	}

	if (StageHasRoof() && (theSeedType == SeedType::SEED_SPIKEWEED || theSeedType == SeedType::SEED_SPIKEROCK))

	{
	
	SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_ON_ROOF, true);

	}

	if (!StageHasPool() && Plant::IsAquatic(theSeedType))

	{
	
	SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_POOL, true);

	}

	return aNotRec;
}

int Board::CountCoinByType(CoinType theCoinType)
{

	int aCount = 0;


	for (Coin* aCoin : mCoins)

	{
	
	if (aCoin->mDead)
			continue;
	
	if (aCoin->mType == theCoinType)
	
	{
		
	aCount++;
	
	}

	}


	return aCount;
}

int Board::GetGraveStoneCount()
{

	int aCount = 0;


	for (GridItem* aGridItem : mGridItems)

	{
	
	if (aGridItem->mDead)
			continue;
	
	if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE)
	
	{
		
	aCount++;
	
	}

	}


	return aCount;
}

void Board::DropLootPiece(int thePosX, int thePosY, int theDropFactor)
{

	if (mApp->IsFirstTimeAdventureMode())

	{
	
	if (mLevel == 22 && mCurrentWave > 5 && !mApp->mPlayerInfo->mHasUnlockedMinigames && CountCoinByType(CoinType::COIN_PRESENT_MINIGAMES) == 0)
	
	{
		
	mApp->PlayFoley(FoleyType::FOLEY_ART_CHALLENGE);
		
	AddCoin(thePosX, thePosY, CoinType::COIN_PRESENT_MINIGAMES, CoinMotion::COIN_MOTION_COIN);
		
	return;
	
	}
	
	if (mLevel == 36 && mCurrentWave > 5 && !mApp->mPlayerInfo->mHasUnlockedPuzzleMode && CountCoinByType(CoinType::COIN_PRESENT_PUZZLE_MODE) == 0)
	
	{
		
	mApp->PlayFoley(FoleyType::FOLEY_ART_CHALLENGE);
		
	AddCoin(thePosX, thePosY, CoinType::COIN_PRESENT_PUZZLE_MODE, CoinMotion::COIN_MOTION_COIN);
		
	return;
	
	}

	}


	int aDropHit = Rand(30000);

	if (mApp->IsFirstTimeAdventureMode() && mLevel == 11 && !mDroppedFirstCoin && mCurrentWave > 5)

	{
	
	aDropHit = 1000;

	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN)

	{
	
	aDropHit *= 5;

	}


	if (mApp->IsWhackAZombieLevel())

	{
	
	int aSunChanceMin = 2500;
	
	int aSunChanceMax = mSunMoney > 500 ? 2800 : mSunMoney > 350 ? 3100 : mSunMoney > 200 ? 3700 : 5000;
	
	if (aDropHit >= aSunChanceMin * theDropFactor && aDropHit <= aSunChanceMax * theDropFactor)
	
	{
		
	mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
		
	AddCoin(thePosX - 20, thePosY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_COIN);
		
	AddCoin(thePosX - 40, thePosY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_COIN);
		
	AddCoin(thePosX - 60, thePosY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_COIN);
		
	return;
	
	}

	}


	if (mTotalSpawnedWaves > 70)
	
	return;


	int aPottedPlantChance;

	if (!mApp->mZenGarden->CanDropPottedPlantLoot())

	{
	
	aPottedPlantChance = 0;

	}
	else if (mApp->IsAdventureMode() && !mApp->IsFirstTimeAdventureMode())

	{
	
	aPottedPlantChance = 24;

	}
	else

	{
	
	aPottedPlantChance = mApp->IsSurvivalEndless(mApp->mGameMode) ? 3 : 12;

	}


	int aChocolateChance = aPottedPlantChance;

	if (mApp->mZenGarden->CanDropChocolate())

	{
	
	if (mApp->IsAdventureMode() && !mApp->IsFirstTimeAdventureMode())
	
	{
		
	aChocolateChance = aPottedPlantChance + 72;
	
	}
		else
	
	{
		
	aChocolateChance = aPottedPlantChance + (mApp->IsSurvivalEndless(mApp->mGameMode) ? 9 : 36);
	
	}

	}


	int aDiamondChance = aChocolateChance + 14;

	int aGoldChance = aChocolateChance + 250;

	int aSilverChance = aChocolateChance + 2500;

	CoinType aCoinType;

	if (aDropHit < aPottedPlantChance * theDropFactor)

	{
	
	aCoinType = CoinType::COIN_PRESENT_PLANT;

	}
	else if (aDropHit < aChocolateChance * theDropFactor)

	{
	
	aCoinType = CoinType::COIN_CHOCOLATE;

	}
	else if (aDropHit < aDiamondChance * theDropFactor)

	{
	
	aCoinType = mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] < 1 ? CoinType::COIN_GOLD : CoinType::COIN_DIAMOND;

	}
	else if (aDropHit < aGoldChance * theDropFactor)

	{
	
	aCoinType = CoinType::COIN_GOLD;

	}
	else if (aDropHit < aSilverChance * theDropFactor)

	{
	
	aCoinType = CoinType::COIN_SILVER;

	}
	else return;


	if (mApp->IsWallnutBowlingLevel() && Coin::IsMoney(aCoinType))
	
	return;


	if (mApp->IsFirstTimeAdventureMode() && mLevel == 11)

	{
	
	int aMoney = Coin::GetCoinValue(CoinType::COIN_GOLD) * mLawnMowers.mSize;
	
	int aCost = StoreScreen::GetItemCost(StoreItem::STORE_ITEM_PACKET_UPGRADE);
	
	aMoney += mApp->mPlayerInfo->mCoins + CountCoinsBeingCollected();
	
	if (Coin::GetCoinValue(aCoinType) + aMoney >= aCost)
	
	{
		
	return;
	
	}

	}


	mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);

	AddCoin(thePosX - 40, thePosY, aCoinType, CoinMotion::COIN_MOTION_COIN);

	mDroppedFirstCoin = true;
}

bool Board::CanDropLoot()
{

	return !mCutScene->ShouldRunUpsellBoard() && (!mApp->IsFirstTimeAdventureMode() || mLevel >= 11);
}

bool Board::BungeeIsTargetingCell(int theGridX, int theGridY)
{

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (!aZombie->IsDeadOrDying() && aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE && aZombie->mRow == theGridY && aZombie->mTargetCol == theGridX)
	
	{
		
	return true;
	
	}

	}

	return false;
}

Zombie* Board::GetBossZombie()
{

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
	
	{
		
	return aZombie;
	
	}

	}

	return nullptr;
}

Plant* Board::FindUmbrellaPlant(int theGridX, int theGridY)
{

	for (Plant* aPlant : mPlants)

	{
	
	if (aPlant->mDead)
			continue;
	
	if (aPlant->mSeedType == SeedType::SEED_UMBRELLA && !aPlant->NotOnGround() && GridInRange(theGridX, theGridY, aPlant->mPlantCol, aPlant->mRow, 1, 1))
	
	{
		
	return aPlant;
	
	}

	}

	return nullptr;
}

void Board::DoFwoosh(int theRow)
{

	int aRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, theRow, 1);

	for (int i = 0; i < 12; i++)

	{
		Reanimation* aOriReanim = mApp->ReanimationTryToGet(mFwooshID[theRow][i]);
	
	if (aOriReanim)
	
	{
		
	aOriReanim->ReanimationDie();
	
	}

	
	float aPosX = 750.0f * i / 11.0f + 10.0f;
	
	float aPosY = GetPosYBasedOnRow(aPosX + 10.0f, theRow) - 10.0f;
		Reanimation* aFwoosh = mApp->AddReanimation(aPosX, aPosY, aRenderOrder, ReanimationType::REANIM_JALAPENO_FIRE);
	
	aFwoosh->SetFramesForLayer("anim_flame");
	
	aFwoosh->mLoopType = ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME;
	
	aFwoosh->mAnimRate *= RandRangeFloat(0.7f, 1.3f);

	
	float aScale = RandRangeFloat(0.9f, 1.1f);
	
	float aFlip = Rand(2) ? 1.0f : -1.0f;
	
	aFwoosh->OverrideScale(aScale * aFlip, 1);

	
	mFwooshID[theRow][i] = mApp->ReanimationGetID(aFwoosh);

	}

	mFwooshCountDown = 100;
}

void Board::UpdateFwoosh()
{

	if (mFwooshCountDown == 0)
	
	return;


	int aFwooshRemaining = PvzpAnimateCurve(50, 0, --mFwooshCountDown, 12, 0, PvzpCurves::CURVE_LINEAR);

	for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)

	{
	
	for (int i = 0; i < 12 - aFwooshRemaining; i++)
	
	{
			Reanimation* aFwoosh = mApp->ReanimationTryToGet(mFwooshID[aRow][i]);
		
	if (aFwoosh)
		
	{
			
	aFwoosh->SetFramesForLayer("anim_done");
			
	aFwoosh->mAnimRate = 15;
			
	aFwoosh->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME;
		
	}
		
	mFwooshID[aRow][i] = ReanimationID::REANIMATIONID_NULL;
	
	}

	}
}

void Board::UpdateGridItems()
{

	for (GridItem* aGridItem : mGridItems)

	{
	
	if (aGridItem->mDead)
			continue;
	
	if (mEnableGraveStones && aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE && aGridItem->mGridItemCounter < 100)
	
	{
		
	aGridItem->mGridItemCounter++;
	
	}

	
	if (aGridItem->mGridItemType == GridItemType::GRIDITEM_CRATER && mApp->mGameScene == GameScenes::SCENE_PLAYING)
	
	{
		
	if (aGridItem->mGridItemCounter > 0)
		
	{
			
	aGridItem->mGridItemCounter--;
		
	}
		
	if (aGridItem->mGridItemCounter == 0)
		
	{
			
	aGridItem->GridItemDie();
		
	}
	
	}
	
	aGridItem->Update();

	}
}

bool Board::PlantingRequirementsMet(SeedType theSeedType)
{
	// [PVZ-MOD] 紫卡可独立种植：不再要求场上先有基底植物
	if (ModConfig::PURPLE_CARD_FREE_PLANT > 0 && Plant::IsUpgrade(theSeedType))
		return true;

	switch (theSeedType)

	{
	case SeedType::SEED_GATLINGPEA:		
	return CountPlantByType(SeedType::SEED_REPEATER);
	case SeedType::SEED_TWINSUNFLOWER:	
	return CountPlantByType(SeedType::SEED_SUNFLOWER);
	case SeedType::SEED_GLOOMSHROOM:	
	return CountPlantByType(SeedType::SEED_FUMESHROOM);
	case SeedType::SEED_CATTAIL:		
	return CountEmptyPotsOrLilies(SeedType::SEED_LILYPAD);
	case SeedType::SEED_WINTERMELON:	
	return CountPlantByType(SeedType::SEED_MELONPULT);
	case SeedType::SEED_GOLD_MAGNET:	
	return CountPlantByType(SeedType::SEED_MAGNETSHROOM);
	case SeedType::SEED_SPIKEROCK:		
	return CountPlantByType(SeedType::SEED_SPIKEWEED);
	case SeedType::SEED_COBCANNON:		
	return HasValidCobCannonSpot();
	default:							
	return true;

	}
}

int Board::KillAllZombiesInRadius(int theRow, int theX, int theY, int theRadius, int theRowRange, bool theBurn, int theDamageRangeFlags)
{

	int aKilledZombies = 0;

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (aZombie->EffectedByDamage(theDamageRangeFlags))
	
	{
			Rect aZombieRect = aZombie->GetZombieRect();
		
	int aRowDist = aZombie->mRow - theRow;
		
	if (aZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
		
	{
			
	aRowDist = 0;
		
	}

		
	if (aRowDist <= theRowRange && aRowDist >= -theRowRange && GetCircleRectOverlap(theX, theY, theRadius, aZombieRect))
		
	{
			
	if (theBurn)
			
	{
				
	aZombie->ApplyBurn();
			
	}
				else
			
	{
				
	aZombie->TakeDamage(1800, 18U);
			
	}

			
	aKilledZombies++;
		
	}
	
	}

	}


	int aGridX = PixelToGridXKeepOnBoard(theX, theY);

	int aGridY = PixelToGridYKeepOnBoard(theX, theY);

	for (GridItem* aGridItem : mGridItems)

	{
	
	if (aGridItem->mDead)
			continue;
	
	if (aGridItem->mGridItemType == GridItemType::GRIDITEM_LADDER)
	
	{
		
	if (GridInRange(aGridItem->mGridX, aGridItem->mGridY, aGridX, aGridY, theRowRange, theRowRange))
		
	{
			
	aGridItem->GridItemDie();
		
	}
	
	}

	}


	return aKilledZombies;
}

int Board::GetNumWavesPerSurvivalStage()
{

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND || mApp->IsSurvivalNormal(mApp->mGameMode))

	{
	
	return 10;

	}
	else if (mApp->IsSurvivalHard(mApp->mGameMode) || mApp->IsSurvivalEndless(mApp->mGameMode))

	{
	
	return 20;

	}

	PVZP_ASSERT(false);

	unreachable();
}

void Board::RemoveParticleByType(ParticleEffect theEffectType)
{

	for (PvzpParticleSystem* aParticle : mApp->mEffectSystem->mParticleHolder->mParticleSystems)

	{
	
	if (aParticle->mDead)
			continue;
	
	if (aParticle->mEffectType == theEffectType)
	
	{
		
	aParticle->ParticleSystemDie();
	
	}

	}
}

bool Board::PlantUsesAcceleratedPricing(SeedType theSeedType)
{

	return Plant::IsUpgrade(theSeedType) && mApp->IsSurvivalEndless(mApp->mGameMode);
}

int Board::GetCurrentPlantCost(SeedType theSeedType, SeedType theImitaterType)
{
	if (mCursorObject != nullptr && mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN)
	{
		Coin* aCursorCoin = mCoins.DataArrayTryToGet(mCursorObject->mCoinID);
		if (aCursorCoin != nullptr && aCursorCoin->mModFreeSeedCard)
			return 0;
	}

	if (mLevel == 55 && (theSeedType == SeedType::SEED_POTATOMINE || theSeedType == SeedType::SEED_CHOMPER))
		return 0;
	int aCost = Plant::GetCost(theSeedType, theImitaterType);

	if (PlantUsesAcceleratedPricing(theSeedType))

	{
	
	aCost += CountPlantByType(theSeedType) * 50;

	}

	return aCost;
}

bool Board::CanUseGameObject(GameObjectType theGameObject)
{

	if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM)

	{
	
	return (theGameObject == GameObjectType::OBJECT_TYPE_TREE_FOOD) || (theGameObject == GameObjectType::OBJECT_TYPE_NEXT_GARDEN);

	}

	if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)

	{
	
	return false;

	}

	switch (theGameObject)

	{
	case GameObjectType::OBJECT_TYPE_WATERING_CAN:
	
	return true;
	case GameObjectType::OBJECT_TYPE_NEXT_GARDEN:
	
	return
		
	mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_MUSHROOM_GARDEN] ||
		
	mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_AQUARIUM_GARDEN] ||
		
	mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_OF_WISDOM];
	case GameObjectType::OBJECT_TYPE_FERTILIZER:
	
	return mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FERTILIZER] > 0;
	case GameObjectType::OBJECT_TYPE_BUG_SPRAY:
	
	return mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_BUG_SPRAY] > 0;
	case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
	
	return  mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PHONOGRAPH] > 0;
	case GameObjectType::OBJECT_TYPE_CHOCOLATE:
	
	return mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_CHOCOLATE] > 0;
	case GameObjectType::OBJECT_TYPE_WHEELBARROW:
	
	return mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_WHEEL_BARROW] > 0;
	case GameObjectType::OBJECT_TYPE_GLOVE:
	
	return mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_GARDENING_GLOVE] > 0;
	case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
	
	return mApp->HasFinishedAdventure();
	case GameObjectType::OBJECT_TYPE_TREE_FOOD:
	
	return false;
	default:
		PVZP_ASSERT(false);
		unreachable();

	}
}

void Board::ShakeBoard(int theShakeAmountX, int theShakeAmountY)
{

	mShakeCounter = 12;

	mShakeAmountX = theShakeAmountX;

	mShakeAmountY = theShakeAmountY;
}

LawnMower* Board::FindLawnMowerInRow(int theRow)
{

	for (LawnMower* aLawnMower : mLawnMowers)

	{
	
	if (aLawnMower->mDead)
			continue;
	
	if (aLawnMower->mRow == theRow)
	
	{
		
	return aLawnMower;
	
	}

	}

	return nullptr;
}

Zombie* Board::GetWinningZombie()
{

	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (aZombie->mFromWave == Zombie::ZOMBIE_WAVE_WINNER)
	
	{
		
	return aZombie;
	
	}

	}

	return nullptr;
}

int Board::CountZombieByType(ZombieType theZombieType)
{

	int aCount = 0;


	for (Zombie* aZombie : mZombies)

	{
	
	if (aZombie->mDead)
			continue;
	
	if (aZombie->mZombieType == theZombieType)
	
	{
		
	aCount++;
	
	}

	}


	return aCount;
}

int Board::NumberZombiesInWave(int theWaveIndex)
{
	PVZP_ASSERT(theWaveIndex >= 0 && theWaveIndex < MAX_ZOMBIE_WAVES && theWaveIndex < mNumWaves);


	for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++)

	{
	
	if (mZombiesInWave[theWaveIndex][i] == ZombieType::ZOMBIE_INVALID)
	
	{
		
	return i;
	
	}

	}

	PVZP_ASSERT(false);

	return 0;
}

bool Board::IsZombieTypeSpawnedOnly(ZombieType theZombieType)
{

	return (theZombieType == ZombieType::ZOMBIE_BACKUP_DANCER || theZombieType == ZombieType::ZOMBIE_BOBSLED || theZombieType == ZombieType::ZOMBIE_IMP);
}
