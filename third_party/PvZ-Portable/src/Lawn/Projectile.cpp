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

#include "Board.h"
#include "Plant.h"
#include "Zombie.h"
#include "Cutscene.h"
#include "Projectile.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "../GameConstants.h"
#include "../PvzpLib/PvzpFoley.h"
#include "../PvzpLib/PvzpDebug.h"
#include "../PvzpLib/Reanimator.h"
#include "../PvzpLib/Attachment.h"
#include "../ModConfig.h"
#include "Widget/AchievementsScreen.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

constinit const ProjectileDefinition gProjectileDefinition[] = {
	{ .mProjectileType = ProjectileType::PROJECTILE_PEA, .mImageRow = 0, .mDamage = 20 },
	{ .mProjectileType = ProjectileType::PROJECTILE_SNOWPEA, .mImageRow = 0, .mDamage = 20 },
	{ .mProjectileType = ProjectileType::PROJECTILE_CABBAGE, .mImageRow = 0, .mDamage = 40 },
	{ .mProjectileType = ProjectileType::PROJECTILE_MELON, .mImageRow = 0, .mDamage = 80 },
	{ .mProjectileType = ProjectileType::PROJECTILE_PUFF, .mImageRow = 0, .mDamage = 20 },
	{ .mProjectileType = ProjectileType::PROJECTILE_WINTERMELON, .mImageRow = 0, .mDamage = 80 },
	{ .mProjectileType = ProjectileType::PROJECTILE_FIREBALL, .mImageRow = 0, .mDamage = 40 },
	{ .mProjectileType = ProjectileType::PROJECTILE_STAR, .mImageRow = 0, .mDamage = 20 },
	{ .mProjectileType = ProjectileType::PROJECTILE_SPIKE, .mImageRow = 0, .mDamage = 20 },
	{ .mProjectileType = ProjectileType::PROJECTILE_BASKETBALL, .mImageRow = 0, .mDamage = 75 },
	{ .mProjectileType = ProjectileType::PROJECTILE_KERNEL, .mImageRow = 0, .mDamage = 20 },
	{ .mProjectileType = ProjectileType::PROJECTILE_COBBIG, .mImageRow = 0, .mDamage = 300 },
	{ .mProjectileType = ProjectileType::PROJECTILE_BUTTER, .mImageRow = 0, .mDamage = 40 },
	{ .mProjectileType = ProjectileType::PROJECTILE_ZOMBIE_PEA, .mImageRow = 0, .mDamage = 20 },
	{ .mProjectileType = ProjectileType::PROJECTILE_SUNSHOT, .mImageRow = 0,
		.mDamage = ModConfig::SUNFLOWER_SUNSHOT_DAMAGE }
};

Projectile::Projectile()
{
}

Projectile::~Projectile()
{
	AttachmentDie(mAttachmentID);
}

void Projectile::ProjectileInitialize(int theX, int theY, int theRenderOrder, int theRow, ProjectileType theProjectileType)
{
	int aGridX = mBoard->PixelToGridXKeepOnBoard(theX, theY);
	mProjectileType = theProjectileType;
	mPosX = theX;
	mPosY = theY;
	mPosZ = 0.0f;
	mVelX = 0.0f;
	mVelY = 0.0f;
	mVelZ = 0.0f;
	mAccZ = 0.0f;
	mShadowY = mBoard->GridToPixelY(aGridX, theRow) + 67.0f;
	mHitTorchwoodGridX = -1;
	mMotionType = ProjectileMotion::MOTION_STRAIGHT;
	mFrame = 0;
	mNumFrames = 1;
	mRow = theRow;
	mCobTargetX = 0.0f;
	mDamageRangeFlags = 0;
	mDead = false;
	mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
	mCobTargetRow = 0;
	mModLastZombieHit = nullptr;
	mModLastArmorHit = nullptr;
	mTargetZombieID = ZombieID::ZOMBIEID_NULL;
	mOnHighGround = mBoard->mGridSquareType[aGridX][theRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND;
	if (mBoard->StageHasRoof() && theX < 480)
	{
		mShadowY -= 12.0f;
	}
	mRenderOrder = theRenderOrder;
	mRotation = 0.0f;
	mRotationSpeed = 0.0f;
	mWidth = 40;
	mHeight = 40;
	mProjectileAge = 0;
	mClickBackoffCounter = 0;
	mAnimTicksPerFrame = 0;

	switch (mProjectileType)
	{
	case ProjectileType::PROJECTILE_CABBAGE:
	case ProjectileType::PROJECTILE_BUTTER:
		mRotation = -7 * PI / 25;  // DEG_TO_RAD(-50.4f);
		mRotationSpeed = RandRangeFloat(-0.08f, -0.02f);
		break;
	case ProjectileType::PROJECTILE_MELON:
	case ProjectileType::PROJECTILE_WINTERMELON:
		mRotation = -2 * PI / 5;  // DEG_TO_RAD(-72.0f);
		mRotationSpeed = RandRangeFloat(-0.08f, -0.02f);
		break;
	case ProjectileType::PROJECTILE_KERNEL:
		mRotation = 0.0f;
		mRotationSpeed = RandRangeFloat(-0.2f, -0.08f);
		break;
	case ProjectileType::PROJECTILE_SNOWPEA:
	{
		PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(mPosX + 8.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_SNOWPEA_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 8.0f, 13.0f);
		break;
	}
	case ProjectileType::PROJECTILE_FIREBALL:
		PVZP_ASSERT(false);
		break;
	case ProjectileType::PROJECTILE_COBBIG:
		mWidth = IMAGE_REANIM_COBCANNON_COB->GetWidth();
		mHeight = IMAGE_REANIM_COBCANNON_COB->GetHeight();
		mRotation = PI / 2;
		break;
	case ProjectileType::PROJECTILE_PUFF:
	{
		PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(mPosX + 13.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_PUFFSHROOM_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 13.0f, 13.0f);
		break;
	}
	case ProjectileType::PROJECTILE_BASKETBALL:
		mRotation = RandRangeFloat(0.0f, 2 * PI);
		mRotationSpeed = RandRangeFloat(0.05f, 0.1f);
		break;
	case ProjectileType::PROJECTILE_STAR:
		mShadowY += 15.0f;
		mRotationSpeed = RandRangeFloat(0.05f, 0.1f);
		if (Rand(2) == 0)
		{
			mRotationSpeed = -mRotationSpeed;
		}
		break;
	case ProjectileType::PROJECTILE_SUNSHOT:
	{
		// 改版：阳光弹直接挂一个「阳光」reanim，飞行时看起来就是一束阳光
		mWidth = 40;
		mHeight = 40;
		Reanimation* aSunReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SUN);
		aSunReanim->SetPosition(mPosX + 20.0f, mPosY + 20.0f);
		aSunReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
		aSunReanim->mAnimRate = 12.0f;
		AttachReanim(mAttachmentID, aSunReanim, 20.0f, 20.0f);
		mShadowY += 20.0f;
		break;
	}
	default:
		break;
	}

	mAnimCounter = 0;
	mX = static_cast<int>(mPosX);
	mY = static_cast<int>(mPosY);
}

Plant* Projectile::FindCollisionTargetPlant()
{
	Rect aProjectileRect = GetProjectileRect();

	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mRow != mRow)
			continue;

		if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
		{
			if (aPlant->mSeedType == SeedType::SEED_PUFFSHROOM ||
				aPlant->mSeedType == SeedType::SEED_SUNSHROOM ||
				aPlant->mSeedType == SeedType::SEED_POTATOMINE ||
				aPlant->mSeedType == SeedType::SEED_SPIKEWEED ||
				aPlant->mSeedType == SeedType::SEED_SPIKEROCK ||
				aPlant->mSeedType == SeedType::SEED_LILYPAD)  // zombie peas cannot hit low plants
				continue;
		}

		Rect aPlantRect = aPlant->GetPlantRect();
		if (GetRectOverlap(aProjectileRect, aPlantRect) > 8)
		{
			if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
			{
				return mBoard->GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_EATING_ORDER);
			}
			else
			{
				return mBoard->GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_CATAPULT_ORDER);
			}
		}
	}

	return nullptr;
}

bool Projectile::PeaAboutToHitTorchwood()
{
	if (mMotionType != ProjectileMotion::MOTION_STRAIGHT)
		return false;

	if (mProjectileType != ProjectileType::PROJECTILE_PEA && mProjectileType != ProjectileType::PROJECTILE_SNOWPEA)
		return false;

	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mSeedType == SeedType::SEED_TORCHWOOD && aPlant->mRow == mRow && !aPlant->NotOnGround() && mHitTorchwoodGridX != aPlant->mPlantCol)
		{
			Rect aPlantAttackRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
			Rect aProjectileRect = GetProjectileRect();
			aProjectileRect.mX += 40;

			if (GetRectOverlap(aPlantAttackRect, aProjectileRect) > 10)
			{
				return true;
			}
		}
	}

	return false;
}

Zombie* Projectile::FindCollisionTarget()
{
	if (PeaAboutToHitTorchwood())  // a pea about to hit a torchwood skips zombie collision ("torchwood clip" trick)
		return nullptr;

	Rect aProjectileRect = GetProjectileRect();
	Zombie* aBestZombie = nullptr;
	int aMinX = 0;

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if ((aZombie->mZombieType == ZombieType::ZOMBIE_BOSS || aZombie->mRow == mRow) && aZombie->EffectedByDamage(static_cast<unsigned int>(mDamageRangeFlags)))
		{
			if (aZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL && mPosZ <= 45.0f)
			{
				continue;
			}

			if (mProjectileType == ProjectileType::PROJECTILE_STAR && mProjectileAge < 25 && mVelX >= 0.0f && aZombie->mZombieType == ZombieType::ZOMBIE_DIGGER)
			{
				continue;
			}

			Rect aZombieRect = aZombie->GetZombieRect();
			if (GetRectOverlap(aProjectileRect, aZombieRect) >= 0)
			{
				if (aBestZombie == nullptr || aZombie->mX < aMinX)
				{
					aBestZombie = aZombie;
					aMinX = aZombie->mX;
				}
			}
		}
	}

	return aBestZombie;
}

void Projectile::CheckForCollision()
{
	if (mMotionType == ProjectileMotion::MOTION_PUFF && mProjectileAge >= 75)
	{
		Die();
		return;
	}

	if (mPosX > WIDE_BOARD_WIDTH || mPosX + mWidth < 0.0f)
	{
		Die();
		return;
	}

	if (mModCattailSpike && (mPosY < 0.0f || mPosY > BOARD_HEIGHT))
	{
		Die();
		return;
	}

	if (mMotionType == ProjectileMotion::MOTION_HOMING)
	{
		Zombie* aZombie = mBoard->ZombieTryToGet(mTargetZombieID);

		// [PVZ-MOD] 追踪弹也会被地面掉落防具拦截：防具比追踪目标更靠左时先打防具。
		GridItem* aArmor = mBoard->ModFindDroppedArmorAt(mRow, mPosX + mWidth * 0.5f, 20.0f);
		if (aArmor != nullptr && (aZombie == nullptr || static_cast<float>(aZombie->mX) > aArmor->mPosX))
		{
			mBoard->ModDamageDroppedArmor(aArmor, GetProjectileDef().mDamage);
			mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
			mApp->AddPvzpParticle(mPosX - 3.0f, mPosY + 17.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PEA_SPLAT);
			Die();
			return;
		}

		if (aZombie && aZombie->EffectedByDamage(static_cast<unsigned int>(mDamageRangeFlags)))
		{
			Rect aProjectileRect = GetProjectileRect();
			Rect aZombieRect = aZombie->GetZombieRect();
			if (GetRectOverlap(aProjectileRect, aZombieRect) >= 0 && mPosY > aZombieRect.mY&& mPosY < aZombieRect.mY + aZombieRect.mHeight)
			{
				if (mModRehome)
				{
					std::fprintf(stderr, "[PVZ-MOD] homing pea hit zombie (row %d, x %.0f)\n", aZombie->mRow, aZombie->mPosX);
				}
				DoImpact(aZombie);
			}
		}
		return;
	}

	if (mModCattailSpike)
	{
		Rect aProjectileRect = GetProjectileRect();
		for (Zombie* aZombie : mBoard->mZombies)
		{
			if (aZombie->mDead || !aZombie->EffectedByDamage(static_cast<unsigned int>(mDamageRangeFlags)))
				continue;
			Rect aZombieRect = aZombie->GetZombieRect();
			if (GetRectOverlap(aProjectileRect, aZombieRect) < 0)
				continue;

			int aSlot = -1;
			int aOldestSlot = 0;
			for (int i = 0; i < 8; i++)
			{
				if (mModCattailHitZombies[i] == aZombie)
				{
					aSlot = i;
					break;
				}
				if (mModCattailHitZombies[i] == nullptr && aSlot < 0)
					aSlot = i;
				if (mModCattailHitTimers[i] < mModCattailHitTimers[aOldestSlot])
					aOldestSlot = i;
			}
			if (aSlot < 0)
				aSlot = aOldestSlot;
			if (mModCattailHitZombies[aSlot] == aZombie && mModCattailHitTimers[aSlot] > 0)
				continue;

			DoImpact(aZombie);
			mModCattailHitZombies[aSlot] = aZombie;
			mModCattailHitTimers[aSlot] = 6;
		}
		return;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_STAR && (mPosY > 600.0f || mPosY < 40.0f))
	{
		Die();
		return;
	}

	if ((mProjectileType == ProjectileType::PROJECTILE_PEA || mProjectileType == ProjectileType::PROJECTILE_STAR) && mShadowY - mPosY > 90.0f)
	{
		return;
	}

	if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
	{
		return;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
	{
		Plant* aPlant = FindCollisionTargetPlant();
		if (aPlant)
		{
			const ProjectileDefinition& aProjectileDef = GetProjectileDef();
			aPlant->mPlantHealth -= aProjectileDef.mDamage;
			aPlant->mEatenFlashCountdown = std::max(aPlant->mEatenFlashCountdown, 25);

			mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
			mApp->AddPvzpParticle(mPosX - 3.0f, mPosY + 17.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PEA_SPLAT);
			Die();
		}
		return;
	}

	Zombie* aZombie = FindCollisionTarget();

	// [PVZ-MOD] 掉在地上的路障防具：直线飞行的子弹会打它（只扣血、不会击退），
	// 只有它比同一行更靠左的僵尸更靠近枪口时才拦截子弹。
	if (mMotionType == ProjectileMotion::MOTION_STRAIGHT ||
		mMotionType == ProjectileMotion::MOTION_HOMING ||
		mMotionType == ProjectileMotion::MOTION_THREEPEATER ||
		mMotionType == ProjectileMotion::MOTION_STAR)
	{
		GridItem* aConeItem = mBoard->ModFindDroppedArmorAt(mRow, mPosX + mWidth * 0.5f, 20.0f);
		bool aArmorCloser = false;
		if (aConeItem != nullptr)
		{
			aArmorCloser = aZombie == nullptr ||
				(mVelX >= 0.0f ? aConeItem->mPosX < static_cast<float>(aZombie->mX)
							   : aConeItem->mPosX > static_cast<float>(aZombie->mX));
		}
		if (aConeItem != nullptr && aArmorCloser)
		{
			bool aStarPierce = mProjectileType == ProjectileType::PROJECTILE_STAR && mModPierceHitsLeft > 0;
			bool aPierce = aStarPierce || (ModConfig::CACTUS_PIERCE > 0 && mProjectileType == ProjectileType::PROJECTILE_SPIKE);
			if (mModLastArmorHit != aConeItem)
			{
				int aArmorDamage = mModDamageOverride > 0 ? mModDamageOverride : GetProjectileDef().mDamage;
				mBoard->ModDamageDroppedArmor(aConeItem, aArmorDamage);
				mModLastArmorHit = aConeItem;
				mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
				mApp->AddPvzpParticle(mPosX - 3.0f, mPosY + 17.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PEA_SPLAT);
			}
			if (!aPierce)
			{
				Die();
				return;
			}
			// 星星果打地面防具不消耗穿透次数，继续飞
			if (aStarPierce)
			{
				return;
			}
		}
	}

	if (aZombie)
	{
		if (aZombie->mOnHighGround && CantHitHighGround())
		{
			return;
		}

		// [PVZ-MOD] 星星果：每颗子弹可命中多个僵尸；同一只僵尸只结算一次
		if (mProjectileType == ProjectileType::PROJECTILE_STAR && mModPierceHitsLeft > 0)
		{
			if (mModLastZombieHit != aZombie)
			{
				DoImpact(aZombie);
				mModLastZombieHit = aZombie;
			}
			return;
		}

		if (ModConfig::CACTUS_PIERCE > 0 && mProjectileType == ProjectileType::PROJECTILE_SPIKE)
		{
			// [PVZ-MOD] 仙人掌尖刺穿透僵尸：同一只僵尸只结算一次，之后继续飞
			if (mModLastZombieHit != aZombie)
			{
				DoImpact(aZombie);
				mModLastZombieHit = aZombie;
			}
			return;
		}

		DoImpact(aZombie);
	}
}

bool Projectile::CantHitHighGround()
{
	if (mMotionType == ProjectileMotion::MOTION_BACKWARDS || mMotionType == ProjectileMotion::MOTION_HOMING)
		return false;

	return (
		mProjectileType == ProjectileType::PROJECTILE_PEA ||
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA ||
		mProjectileType == ProjectileType::PROJECTILE_STAR ||
		mProjectileType == ProjectileType::PROJECTILE_PUFF ||
		mProjectileType == ProjectileType::PROJECTILE_FIREBALL
		) && !mOnHighGround;
}

void Projectile::CheckForHighGround()
{
	// [PVZ-MOD] 追踪弹的 mRow 会随高度变化，不能再用出生行的 mShadowY 判断"落地"，
	// 否则从中间行发射、追踪上下行的豌豆会在出膛当帧被误判为落地而炸在空气里。
	if (mMotionType == ProjectileMotion::MOTION_HOMING)
	{
		return;
	}

	float aShadowDelta = mShadowY - mPosY;

	if (mProjectileType == ProjectileType::PROJECTILE_PEA ||
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA ||
		mProjectileType == ProjectileType::PROJECTILE_FIREBALL ||
		mProjectileType == ProjectileType::PROJECTILE_SPIKE ||
		mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		if (aShadowDelta < 28.0f)
		{
			DoImpact(nullptr);
			return;
		}
	}

	if (mProjectileType == ProjectileType::PROJECTILE_PUFF && aShadowDelta < 0.0f)
	{
		DoImpact(nullptr);
		return;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_STAR && aShadowDelta < 23.0f)
	{
		DoImpact(nullptr);
		return;
	}

	if (CantHitHighGround())
	{
		int aGridX = mBoard->PixelToGridXKeepOnBoard(mPosX + 30, mPosY);
		if (mBoard->mGridSquareType[aGridX][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND)
		{
			DoImpact(nullptr);
		}
	}
}

bool Projectile::IsSplashDamage(Zombie* theZombie)
{
	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL && theZombie && theZombie->IsFireResistant())
		return false;

	return
		mProjectileType == ProjectileType::PROJECTILE_MELON ||
		mProjectileType == ProjectileType::PROJECTILE_WINTERMELON ||
		mProjectileType == ProjectileType::PROJECTILE_FIREBALL;
}

unsigned int Projectile::GetDamageFlags(Zombie* theZombie)
{
	unsigned int aDamageFlags = 0U;

	if (IsSplashDamage(theZombie))
	{
		SetBit(aDamageFlags, static_cast<int>(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY), true);
	}
	else if (mMotionType == ProjectileMotion::MOTION_LOBBED || mMotionType == ProjectileMotion::MOTION_BACKWARDS)
	{
		SetBit(aDamageFlags, static_cast<int>(DamageFlags::DAMAGE_BYPASSES_SHIELD), true);
	}
	else if (mMotionType == ProjectileMotion::MOTION_STAR && mVelX < 0.0f)
	{
		SetBit(aDamageFlags, static_cast<int>(DamageFlags::DAMAGE_BYPASSES_SHIELD), true);
	}

	if (mProjectileType == ProjectileType::PROJECTILE_SNOWPEA || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		SetBit(aDamageFlags, static_cast<int>(DamageFlags::DAMAGE_FREEZE), true);
	}

	return aDamageFlags;
}

bool Projectile::IsZombieHitBySplash(Zombie* theZombie)
{
	Rect aProjectileRect = GetProjectileRect();
	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		aProjectileRect.mWidth = 100;
	}

	int aRowDeviation = theZombie->mRow - mRow;
	Rect aZombieRect = theZombie->GetZombieRect();
	if (theZombie->IsFireResistant() && mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		return false;
	}

	if (theZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		aRowDeviation = 0;
	}
	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		if (aRowDeviation != 0)
		{
			return false;
		}
	}
	else if (aRowDeviation > 1 || aRowDeviation < -1)
	{
		return false;
	}

	return theZombie->EffectedByDamage(static_cast<unsigned int>(mDamageRangeFlags)) && GetRectOverlap(aProjectileRect, aZombieRect) >= 0;
}

void Projectile::DoSplashDamage(Zombie* theZombie)
{
	int aZombiesGetSplashed = 0;
	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if (aZombie != theZombie && IsZombieHitBySplash(aZombie))
		{
			aZombiesGetSplashed++;
		}
	}

	// [PVZ-MOD] 支持合并加农炮的基底伤害倍率
	int aOriginalDamage = mModDamageOverride > 0 ? mModDamageOverride : GetProjectileDef().mDamage;
	int aSplashDamage = aOriginalDamage / 3;
	int aMaxSplashDamageAmount = aOriginalDamage * 7;
	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		aMaxSplashDamageAmount = aOriginalDamage;
	}
	int aSplashDamageAmount = aSplashDamage * aZombiesGetSplashed;
	if (aSplashDamageAmount > aMaxSplashDamageAmount)
	{
		//aSplashDamage *= aMaxSplashDamageAmount / aSplashDamage;
		aSplashDamage = aOriginalDamage * aMaxSplashDamageAmount / (aSplashDamageAmount * 3);
		aSplashDamage = std::max(aSplashDamage, 1);
	}

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if (IsZombieHitBySplash(aZombie))
		{
			unsigned int aDamageFlags = GetDamageFlags(aZombie);
			if (aZombie == theZombie)
			{
				aZombie->TakeDamage(aOriginalDamage, aDamageFlags);
			}
			else
			{
				aZombie->TakeDamage(aSplashDamage, aDamageFlags);
			}

			// [PVZ-MOD] winter melon: direct target briefly freezes, splash targets only slow
			if (mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
			{
				if (aZombie == theZombie && ModConfig::WINTERMELON_FREEZE_FRAMES > 0)
				{
					aZombie->HitIceTrap(ModConfig::WINTERMELON_FREEZE_FRAMES);
					std::fprintf(stderr, "[PVZ-MOD] winter melon froze zombie (row %d, %d frames)\n", aZombie->mRow, ModConfig::WINTERMELON_FREEZE_FRAMES);
				}
				else if (ModConfig::WINTERMELON_SPLASH_SLOW > 0)
				{
					aZombie->ApplyChill(false);
					std::fprintf(stderr, "[PVZ-MOD] winter melon splashed and slowed zombie (row %d)\n", aZombie->mRow);
				}
			}

			// [PVZ-MOD] 玉米投手基底的加农炮：命中的僵尸附着黄油。
			if (mModCobButter)
			{
				aZombie->ApplyButter();
				std::fprintf(stderr, "[PVZ-MOD] butter corn shell stuck to zombie (row %d)\n", aZombie->mRow);
			}
		}
	}
}

void Projectile::UpdateLobMotion()
{
	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG && mPosZ < -700.0f)
	{
		mVelZ = 8.0f;
		mRow = mCobTargetRow;
		mPosX = mCobTargetX;
		int aCobTargetCol = mBoard->PixelToGridXKeepOnBoard(mCobTargetX, 0);
		mPosY = mBoard->GridToPixelY(aCobTargetCol, mCobTargetRow);
		mShadowY = mPosY + 67.0f;
		mRotation = -PI / 2;
	}

	mVelZ += mAccZ;
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY)
	{
		mVelZ += mAccZ;
	}
	mPosX += mVelX;
	mPosY += mVelY;
	mPosZ += mVelZ;

	bool isRising = mVelZ < 0.0f;
	if (isRising && (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL || mProjectileType == ProjectileType::PROJECTILE_COBBIG))
	{
		return;
	}
	if (mProjectileAge > 20)
	{
		if (isRising)
		{
			return;
		}

		float aMinCollisionZ = 0.0f;
		if (mProjectileType == ProjectileType::PROJECTILE_BUTTER)
		{
			aMinCollisionZ = -32.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL)
		{
			aMinCollisionZ = 60.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
		{
			aMinCollisionZ = -35.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_CABBAGE || mProjectileType == ProjectileType::PROJECTILE_KERNEL)
		{
			aMinCollisionZ = -30.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
		{
			aMinCollisionZ = -60.0f;
		}
		if (mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
		{
			aMinCollisionZ += 40.0f;
		}

		if (mPosZ <= aMinCollisionZ)
		{
			return;
		}
	}

	Plant* aPlant = nullptr;
	Zombie* aZombie = nullptr;
	if (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
	{
		aPlant = FindCollisionTargetPlant();
	}
	else
	{
		aZombie = FindCollisionTarget();
	}

	float aGroundZ = 80.0f;
	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		aGroundZ = -40.0f;
	}
	bool hitGround = mPosZ > aGroundZ;
	if (aZombie == nullptr && aPlant == nullptr && !hitGround)
	{
		return;
	}

	if (aPlant)
	{
		Plant* aUmbrellaPlant = mBoard->FindUmbrellaPlant(aPlant->mPlantCol, aPlant->mRow);
		if (aUmbrellaPlant)
		{
			if (aUmbrellaPlant->mState == PlantState::STATE_UMBRELLA_REFLECTING)
			{
				mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
				int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 1);
				mApp->AddPvzpParticle(mPosX + 20.0f, mPosY + 20.0f, aRenderPosition, ParticleEffect::PARTICLE_UMBRELLA_REFLECT);
				Die();
			}
			else if (aUmbrellaPlant->mState != PlantState::STATE_UMBRELLA_TRIGGERED)
			{
				mApp->PlayFoley(FoleyType::FOLEY_UMBRELLA);
				aUmbrellaPlant->DoSpecial();
			}
		}
		else
		{
			aPlant->mPlantHealth -= GetProjectileDef().mDamage;
			aPlant->mEatenFlashCountdown = std::max(aPlant->mEatenFlashCountdown, 25);
			mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
			Die();
		}
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		if (mModCobPayload)
		{
			SpawnModCobPayload();
			return;
		}

		int aBeforeGargantuarCount = mBoard->GetLiveGargantuarCount();
		mBoard->KillAllZombiesInRadius(mRow, mPosX + 80, mPosY + 40, 115, 1, true, mDamageRangeFlags);
		int aAfterGargantuarCount = mBoard->GetLiveGargantuarCount();
		mBoard->mGargantuarsKillsByCornCob += aBeforeGargantuarCount - aAfterGargantuarCount;
		if (mBoard->mGargantuarsKillsByCornCob >= 2)
			ReportAchievement::GiveAchievement(mApp, PopcornParty, true);

		DoImpact(nullptr);
	}
	else
	{
		DoImpact(aZombie);
	}
}

// [PVZ-MOD] 玉米炮迫击炮形态：炮弹落点炸成多个基底植物子弹。
// 数量由玉米炮弹伤害除以基底子弹单发伤害并向上取整，保证总伤害不低于一枚玉米炮弹。
void Projectile::SpawnModCobPayload()
{
	ProjectileType aPayloadType = ProjectileType::PROJECTILE_PEA;
	int aPayloadDamage = gProjectileDefinition[static_cast<int>(ProjectileType::PROJECTILE_PEA)].mDamage;
	switch (mModPayloadBase)
	{
	case SeedType::SEED_SNOWPEA:
		aPayloadType = ProjectileType::PROJECTILE_SNOWPEA;
		break;
	case SeedType::SEED_PUFFSHROOM:
	case SeedType::SEED_SCAREDYSHROOM:
	case SeedType::SEED_SEASHROOM:
		aPayloadType = ProjectileType::PROJECTILE_PUFF;
		break;
	case SeedType::SEED_CABBAGEPULT:
		aPayloadType = ProjectileType::PROJECTILE_CABBAGE;
		break;
	case SeedType::SEED_KERNELPULT:
		// [PVZ-MOD] 玉米投手基底的迫击炮变成黄油迫击炮，落点撒黄油。
		aPayloadType = ProjectileType::PROJECTILE_BUTTER;
		break;
	case SeedType::SEED_MELONPULT:
		aPayloadType = ProjectileType::PROJECTILE_MELON;
		break;
	default:
		break;
	}
	aPayloadDamage = gProjectileDefinition[static_cast<int>(aPayloadType)].mDamage;

	int aCobDamage = gProjectileDefinition[static_cast<int>(ProjectileType::PROJECTILE_COBBIG)].mDamage;
	int aCount = mModPayloadCount > 0
		? mModPayloadCount
		: std::max(1, (aCobDamage + aPayloadDamage - 1) / aPayloadDamage);
	float aCenterX = mPosX + 80.0f;
	float aCenterY = mPosY - 20.0f;
	// [PVZ-MOD] 双格加农炮：先按原版玉米炮的方式爆炸（半径 115、行±1、烧死），再放射散射基底弹药。
	if (mModCobCannonPayload)
	{
		int aBeforeGargantuarCount = mBoard->GetLiveGargantuarCount();
		mBoard->KillAllZombiesInRadius(mRow, static_cast<int>(mPosX + 80.0f), static_cast<int>(mPosY + 40.0f),
			115, 1, true, mDamageRangeFlags);
		int aAfterGargantuarCount = mBoard->GetLiveGargantuarCount();
		mBoard->mGargantuarsKillsByCornCob += aBeforeGargantuarCount - aAfterGargantuarCount;
		if (mBoard->mGargantuarsKillsByCornCob >= 2)
			ReportAchievement::GiveAchievement(mApp, PopcornParty, true);
	}
	// [PVZ-MOD] 载荷以炮弹落点为中心，向四周随机角度飞散（类似杨桃），可跨行命中。
	for (int i = 0; i < aCount; i++)
	{
		float aAngle = RandRangeFloat(0.0f, 2.0f * PI);
		float aSpeed = RandRangeFloat(3.4f, 5.6f);
		float aDirX = std::cos(aAngle);
		float aDirY = std::sin(aAngle);
		float aX = aCenterX + aDirX * 10.0f;
		float aY = aCenterY + aDirY * 10.0f;
		Projectile* aPayload = mBoard->AddProjectile(static_cast<int>(aX), static_cast<int>(aY),
			mRenderOrder, mRow, aPayloadType);
		aPayload->mMotionType = ProjectileMotion::MOTION_STAR;
		aPayload->mVelX = aDirX * aSpeed;
		aPayload->mVelY = aDirY * aSpeed;
		aPayload->mVelZ = 0.0f;
		aPayload->mAccZ = 0.0f;
		aPayload->mPosZ = 0.0f;
		aPayload->mProjectileAge = 1;
		aPayload->mModRadialPayload = true;
		aPayload->mShadowY = aCenterY + 40.0f;
		// 放射状载荷会飞到其他行，命中范围放开到全屏。
		aPayload->mDamageRangeFlags = 127;
		// [PVZ-MOD] 基底是双发/三线时，散射弹继承它们的精确/追踪特性
		if (mModPayloadBase == SeedType::SEED_REPEATER)
		{
			aPayload->mModPrecise = true;
		}
		else if (mModPayloadBase == SeedType::SEED_THREEPEATER && ModConfig::THREEPEATER_HOMING > 0)
		{
			if (i == 0)
				std::fprintf(stderr, "[PVZ-MOD] cob payload inherited homing precise (base 18)\n");
			aPayload->mMotionType = ProjectileMotion::MOTION_HOMING;
			aPayload->mModRehome = true;
			aPayload->mModPrecise = true;
			aPayload->mModHomingSpeed = ModConfig::THREEPEATER_HOMING_SPEED;
			Zombie* aBest = nullptr;
			float aBestDist = 1.0e9f;
			for (Zombie* aCandidate : mBoard->mZombies)
			{
				if (aCandidate->mDead || !aCandidate->mHasHead)
					continue;
				if (!aCandidate->EffectedByDamage(static_cast<unsigned int>(aPayload->mDamageRangeFlags)))
					continue;
				float aDist = aCandidate->mPosX - aCenterX;
				if (aDist < 0.0f)
					aDist = -aDist;
				if (aDist < aBestDist)
				{
					aBestDist = aDist;
					aBest = aCandidate;
				}
			}
			if (aBest != nullptr)
				aPayload->mTargetZombieID = mBoard->ZombieGetID(aBest);
		}
	}

	std::fprintf(stderr, "[PVZ-MOD] cob payload burst: base %d projectile %d count %d cannon %d (shell %d / base %d)\n",
		static_cast<int>(mModPayloadBase), static_cast<int>(aPayloadType), aCount,
		mModCobCannonPayload ? 1 : 0, aCobDamage, aPayloadDamage);
	// [PVZ-MOD] 加农炮复用原版玉米炮的落点特效/音效/震屏（DoImpact 的 COBBIG 分支），然后再销毁炮弹。
	if (mModCobCannonPayload)
		DoImpact(nullptr);
	else
		Die();
}

void Projectile::UpdateNormalMotion()
{
	if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
	{
		mPosX -= 3.33f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_HOMING)
	{
		Zombie* aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
		// [PVZ-MOD] batch 8: a homing pea of the threepeater re-targets when its target died,
		// so it keeps chasing zombies in any direction instead of flying away.
		if (mModRehome && (aZombie == nullptr || aZombie->mDead
			|| !aZombie->EffectedByDamage(static_cast<unsigned int>(mDamageRangeFlags))))
		{
			Zombie* aBest = nullptr;
			float aBestDist = 1.0e9f;
			for (Zombie* aCandidate : mBoard->mZombies)
			{
				if (aCandidate->mDead || !aCandidate->mHasHead)
				{
					continue;
				}
				if (!aCandidate->EffectedByDamage(static_cast<unsigned int>(mDamageRangeFlags)))
				{
					continue;
				}
				float aDist = aCandidate->mPosX - mPosX;
				if (aDist < 0.0f)
				{
					aDist = -aDist;
				}
				if (ModConfig::THREEPEATER_PREFER_NO_ARMOR > 0 && aCandidate->mHelmType != HELMTYPE_NONE)
				{
					aDist += 2000.0f;
				}
				if (aDist < aBestDist)
				{
					aBestDist = aDist;
					aBest = aCandidate;
				}
			}
			aZombie = aBest;
			if (aZombie != nullptr)
			{
				mTargetZombieID = mBoard->ZombieGetID(aZombie);
			}
		}

		if (aZombie && aZombie->EffectedByDamage(static_cast<unsigned int>(mDamageRangeFlags)))
		{
			Rect aZombieRect = aZombie->GetZombieRect();
			SexyVector2 aTargetCenter(aZombie->ZombieTargetLeadX(0.0f), aZombieRect.mY + aZombieRect.mHeight / 2);
			SexyVector2 aProjectileCenter(mPosX + mWidth / 2, mPosY + mHeight / 2);
			SexyVector2 aToTarget = (aTargetCenter - aProjectileCenter).Normalize();
			SexyVector2 aMotion(mVelX, mVelY);

			aMotion += aToTarget * (0.001f * mProjectileAge);
			aMotion = aMotion.Normalize();
			aMotion *= (mModHomingSpeed > 0.0f) ? mModHomingSpeed : 2.0f;

			mVelX = aMotion.x;
			mVelY = aMotion.y;
			mRotation = -atan2(mVelY, mVelX);
		}

		mPosY += mVelY;
		mPosX += mVelX;
		mShadowY += mVelY;
		mRow = mBoard->PixelToGridYKeepOnBoard(mPosX, mPosY);
	}
	else if (mMotionType == ProjectileMotion::MOTION_STAR)
	{
		mPosY += mVelY;
		mPosX += mVelX;
		mShadowY += mVelY;

		if (mModRadialPayload)
		{
			// 载荷爆心取躯干高度（比脚底高 20px），换算行时要补偿回脚底高度。
			mRow = mBoard->PixelToGridYKeepOnBoard(mPosX, mPosY + 20.0f);
		}
		else if (mVelY != 0.0f)
		{
			mRow = mBoard->PixelToGridYKeepOnBoard(mPosX, mPosY);
		}

		if (mModGloomPuff)
		{
			// 忧郁菇的短射程喷菇弹：斜向飞行时按身体位置切换命中行；离发射点超过一格即消失。
			mRow = mBoard->PixelToGridYKeepOnBoard(mPosX, mPosY);
			float aDX = mPosX - mModGloomPuffStartX;
			float aDY = mPosY - mModGloomPuffStartY;
			if (aDX * aDX + aDY * aDY >= ModConfig::GLOOMSHROOM_PUFF_RANGE * ModConfig::GLOOMSHROOM_PUFF_RANGE)
			{
				Die();
				return;
			}
		}
	}
	else if (mMotionType == ProjectileMotion::MOTION_BEE)
	{
		if (mProjectileAge < 60)
		{
			mPosY -= 0.5f;
		}
		mPosX += 3.33f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
	{
		if (mVelZ < 0.0f)
		{
			mVelZ += 0.002f;
			mVelZ = std::min(mVelZ, 0.0f);
			mPosY += mVelZ;
			mRotation = 0.3f - 0.7f * mVelZ * PI * 0.25f;
		}
		mPosX += 0.4f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_BEE_BACKWARDS)
	{
		if (mProjectileAge < 60)
		{
			mPosY -= 0.5f;
		}
		mPosX -= 3.33f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_THREEPEATER)
	{
		mPosX += 3.33f;
		mPosY += mVelY;
		mVelY *= 0.97f;
		mShadowY += mVelY;
	}
	else
	{
		mPosX += 3.33f;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY)
	{
		if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
		{
			mVelZ += 0.004f;
		}
		else
		{
			mVelZ += 0.2f;
		}

		mPosY += mVelZ;
	}

	CheckForCollision();
	CheckForHighGround();
}

void Projectile::UpdateMotion()
{
	if (mAnimTicksPerFrame > 0)
	{
		mAnimCounter = (mAnimCounter + 1) % (mNumFrames * mAnimTicksPerFrame);
		mFrame = mAnimCounter / mAnimTicksPerFrame;
	}

	int aOldRow = mRow;
	float aOldY = mBoard->GetPosYBasedOnRow(mPosX, mRow);
	if (mMotionType == ProjectileMotion::MOTION_LOBBED)
	{
		UpdateLobMotion();
	}
	else
	{
		UpdateNormalMotion();
	}

	float aSlopeHeightChange = mBoard->GetPosYBasedOnRow(mPosX, aOldRow) - aOldY;
	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		aSlopeHeightChange = 0.0f;  // Fix The Roof Offset Bug of Corn Cob
	}
	if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
	{
		mPosY += aSlopeHeightChange;
	}
	if (mMotionType == ProjectileMotion::MOTION_LOBBED)
	{
		mPosY += aSlopeHeightChange;
		mPosZ -= aSlopeHeightChange;
	}
	mShadowY += aSlopeHeightChange;
	mX = static_cast<int>(mPosX);
	mY = static_cast<int>(mPosY + mPosZ);
}

void Projectile::PlayImpactSound(Zombie* theZombie)
{
	// [PVZ-MOD] cactus/cattail spike: silent impact (piercing spikes can hit many times)
	if (mProjectileType == ProjectileType::PROJECTILE_SPIKE)
		return;

	bool aPlayHelmSound = true;
	bool aPlaySplatSound = true;
	if (mProjectileType == ProjectileType::PROJECTILE_KERNEL)
	{
		mApp->PlayFoley(FoleyType::FOLEY_KERNEL_SPLAT);
		aPlayHelmSound = false;
		aPlaySplatSound = false;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_BUTTER)
	{
		mApp->PlayFoley(FoleyType::FOLEY_BUTTER);
		aPlaySplatSound = false;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL && IsSplashDamage(theZombie))
	{
		mApp->PlayFoley(FoleyType::FOLEY_IGNITE);
		aPlayHelmSound = false;
		aPlaySplatSound = false;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		mApp->PlayFoley(FoleyType::FOLEY_MELONIMPACT);
		aPlaySplatSound = false;
	}

	if (aPlayHelmSound && theZombie)
	{
		if (theZombie->mHelmType == HELMTYPE_PAIL)
		{
			mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
			aPlaySplatSound = false;
		}
		else if (theZombie->mHelmType == HELMTYPE_TRAFFIC_CONE || theZombie->mHelmType == HELMTYPE_DIGGER || theZombie->mHelmType == HELMTYPE_FOOTBALL)
		{
			mApp->PlayFoley(FoleyType::FOLEY_PLASTIC_HIT);
		}
	}

	if (aPlaySplatSound)
	{
		mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
	}
}

void Projectile::DoImpact(Zombie* theZombie)
{
	// [PVZ-MOD] cabbage knocks the helmet off nearby zombies
	if (mProjectileType == ProjectileType::PROJECTILE_CABBAGE && ModConfig::CABBAGE_KNOCKS_HELM > 0)
	{
		for (Zombie* aZ : mBoard->mZombies)
		{
			if (aZ == nullptr || aZ->mDead || aZ->IsDeadOrDying())
				continue;
			if (aZ->mRow != mRow || aZ->mHelmType == HelmType::HELMTYPE_NONE)
				continue;
			if (aZ->mHelmType == HelmType::HELMTYPE_FOOTBALL)
				continue;
			if (std::abs(aZ->mPosX - mPosX) > 70.0f)
				continue;
			mBoard->ModDropHelm(aZ);
			aZ->DropHelm(9U);
			std::fprintf(stderr, "[PVZ-MOD] cabbage knocked the helmet off (row %d)\n", aZ->mRow);
			break;
		}
	}

	// [PVZ-MOD] melon knocks helmets off nearby zombies (lobbed impacts do not always carry theZombie)
	if ((mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON) &&
		ModConfig::MELON_KNOCKS_HELM > 0)
	{
		for (Zombie* aZ : mBoard->mZombies)
		{
			if (aZ == nullptr || aZ->mDead || aZ->IsDeadOrDying())
				continue;
			if (aZ->mRow != mRow || aZ->mHelmType == HelmType::HELMTYPE_NONE)
				continue;
			if (std::abs(aZ->mPosX - mPosX) > 70.0f)
				continue;
			mBoard->ModDropHelm(aZ);
			aZ->DropHelm(9U);
			std::fprintf(stderr, "[PVZ-MOD] melon knocked the helmet off (row %d)\n", aZ->mRow);
			break;
		}
	}
	PlayImpactSound(theZombie);

	if (IsSplashDamage(theZombie))
	{
		if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL && theZombie)
		{
			theZombie->RemoveColdEffects();
		}

		DoSplashDamage(theZombie);
	}
	else if (theZombie)
	{
		unsigned int aDamageFlags = GetDamageFlags(theZombie);
		// [PVZ-MOD] 星星果的第一次命中是精确伤害，后续命中恢复普通结算
		bool aPreciseHit = mModPrecise;
		if (mModFirstHitPrecise && !mModFirstHitDone)
		{
			aPreciseHit = true;
			mModFirstHitDone = true;
		}
		// [PVZ-MOD] precise projectile ignores helmet and damages the zombie body directly
		if (aPreciseHit && theZombie->mHelmType != HelmType::HELMTYPE_NONE &&
			theZombie->mHelmType != HelmType::HELMTYPE_FOOTBALL &&
			theZombie->mShieldType == ShieldType::SHIELDTYPE_NONE)
		{
			static int sPreciseLogs = 0;
			if (sPreciseLogs < 8)
			{
				++sPreciseLogs;
				std::fprintf(stderr, "[PVZ-MOD] precise shot hit zombie body (helm hp %d/%d, body hp %d)\n",
					theZombie->mHelmHealth, theZombie->mHelmMaxHealth, theZombie->mBodyHealth);
			}
			theZombie->TakeBodyDamage(mModDamageOverride > 0 ? mModDamageOverride : GetProjectileDef().mDamage, aDamageFlags);
		}
		else
		{
			theZombie->TakeDamage(mModDamageOverride > 0 ? mModDamageOverride : GetProjectileDef().mDamage, aDamageFlags);
		}

		// [PVZ-MOD] winter melon direct hit: brief freeze
		if (mProjectileType == ProjectileType::PROJECTILE_WINTERMELON && ModConfig::WINTERMELON_FREEZE_FRAMES > 0)
		{
			theZombie->HitIceTrap(ModConfig::WINTERMELON_FREEZE_FRAMES);
			std::fprintf(stderr, "[PVZ-MOD] winter melon froze zombie (row %d, %d frames)\n", theZombie->mRow, ModConfig::WINTERMELON_FREEZE_FRAMES);
		}

		// [PVZ-MOD] snow pea splash: 3x3 slow damage + brief freeze
		if (mProjectileType == ProjectileType::PROJECTILE_SNOWPEA && ModConfig::SNOWPEA_SPLASH_RADIUS > 0)
		{
			int aSplashed = 0;
			for (Zombie* aOther : mBoard->mZombies)
			{
				if (aOther == theZombie || aOther->mDead || aOther->IsDeadOrDying())
					continue;
				if (std::abs(aOther->mRow - theZombie->mRow) > 1)
					continue;
				float aDeltaX = std::abs(aOther->mPosX - theZombie->mPosX);
				if (aDeltaX > static_cast<float>(ModConfig::SNOWPEA_SPLASH_RADIUS))
					continue;
				aOther->TakeDamage(ModConfig::SNOWPEA_SPLASH_DAMAGE, aDamageFlags);
				aOther->ApplyChill(false);
				++aSplashed;
			}
			if (ModConfig::SNOWPEA_SPLASH_FREEZE > 0)
			{
				theZombie->HitIceTrap(ModConfig::SNOWPEA_FREEZE_FRAMES);
				mBoard->ModFreezeDroppedArmor(theZombie->mRow, theZombie->mPosX, ModConfig::SNOWPEA_SPLASH_RADIUS, ModConfig::SNOWPEA_FREEZE_FRAMES);
			}
			if (aSplashed > 0)
			{
				std::fprintf(stderr, "[PVZ-MOD] snow pea splash hit %d nearby zombie(s) for %d damage\n",
					aSplashed, ModConfig::SNOWPEA_SPLASH_DAMAGE);
			}
		}

		// [PVZ-MOD] melon / winter melon knock the helmet off (it drops on the ground as armor)
		if ((mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON) &&
			ModConfig::MELON_KNOCKS_HELM > 0 && theZombie->mHelmType != HelmType::HELMTYPE_NONE)
		{
			mBoard->ModDropHelm(theZombie);
			theZombie->DropHelm(aDamageFlags);
			std::fprintf(stderr, "[PVZ-MOD] melon knocked the helmet off (row %d)\n", theZombie->mRow);
		}

		// [PVZ-MOD] kernel / butter slows the zombie
		if ((mProjectileType == ProjectileType::PROJECTILE_KERNEL || mProjectileType == ProjectileType::PROJECTILE_BUTTER) &&
			ModConfig::CORN_BUTTER_SLOW > 0)
		{
			theZombie->ApplyChill(false);
			std::fprintf(stderr, "[PVZ-MOD] butter slowed the zombie (row %d)\n", theZombie->mRow);
		}
		if (mProjectileType == ProjectileType::PROJECTILE_SPIKE && ModConfig::CACTUS_PIERCE > 0)
		{
			std::fprintf(stderr, "[PVZ-MOD] cactus spike pierced a zombie (damage %d)\n", GetProjectileDef().mDamage);
		}
		if (mProjectileType == ProjectileType::PROJECTILE_SUNSHOT)
		{
			// 改版：阳光弹命中日志（自动化验证用）
			std::fprintf(stderr, "[PVZ-MOD] sun shot hit zombie for %d damage\n", GetProjectileDef().mDamage);
		}
	}

	float aLastPosX = mPosX - mVelX;
	float aLastPosY = mPosY + mPosZ - mVelY - mVelZ;
	ParticleEffect aEffect = ParticleEffect::PARTICLE_NONE;
	float aSplatPosX = mPosX + 12.0f;
	float aSplatPosY = mPosY + 12.0f;
	switch (mProjectileType)
	{
	case ProjectileType::PROJECTILE_MELON:
		mApp->AddPvzpParticle(aLastPosX + 30.0f, aLastPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_MELONSPLASH);
		break;
	case ProjectileType::PROJECTILE_WINTERMELON:
		mApp->AddPvzpParticle(aLastPosX + 30.0f, aLastPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_WINTERMELON);
		break;
	case ProjectileType::PROJECTILE_COBBIG:
	{
		if (mModCobPayload)
			std::fprintf(stderr, "[PVZ-MOD] cob cannon explosion fx (blastmark + popcorn + shake)\n");
		int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, mCobTargetRow, 2);
		mApp->AddPvzpParticle(mPosX + 80.0f, mPosY + 40.0f, aRenderOrder, ParticleEffect::PARTICLE_BLASTMARK);
		mApp->AddPvzpParticle(mPosX + 80.0f, mPosY + 40.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_POPCORNSPLASH);
		mApp->PlaySample(SOUND_DOOMSHROOM);
		mBoard->ShakeBoard(3, -4);
		break;
	}
	case ProjectileType::PROJECTILE_PEA:
		aSplatPosX -= 15.0f;
		aEffect = ParticleEffect::PARTICLE_PEA_SPLAT;
		break;
	case ProjectileType::PROJECTILE_SNOWPEA:
		aSplatPosX -= 15.0f;
		aEffect = ParticleEffect::PARTICLE_SNOWPEA_SPLAT;
		break;
	case ProjectileType::PROJECTILE_FIREBALL:
	{
		if (IsSplashDamage(theZombie))
		{
			Reanimation* aFireReanim = mApp->AddReanimation(mPosX + 38.0f, mPosY - 20.0f, mRenderOrder + 1, ReanimationType::REANIM_JALAPENO_FIRE);
			aFireReanim->mAnimTime = 0.25f;
			aFireReanim->mAnimRate = 24.0f;
			aFireReanim->OverrideScale(0.7f, 0.4f);
		}
		break;
	}
	case ProjectileType::PROJECTILE_STAR:
		aEffect = ParticleEffect::PARTICLE_STAR_SPLAT;
		break;
	case ProjectileType::PROJECTILE_PUFF:
		aSplatPosX -= 20.0f;
		aEffect = ParticleEffect::PARTICLE_PUFF_SPLAT;
		break;
	case ProjectileType::PROJECTILE_CABBAGE:
		aSplatPosX = aLastPosX - 38.0f;
		aSplatPosY = aLastPosY + 23.0f;
		aEffect = ParticleEffect::PARTICLE_CABBAGE_SPLAT;
		break;
	case ProjectileType::PROJECTILE_BUTTER:
		aSplatPosX = aLastPosX - 20.0f;
		aSplatPosY = aLastPosY + 63.0f;
		aEffect = ParticleEffect::PARTICLE_BUTTER_SPLAT;

		if (theZombie)
		{
			theZombie->ApplyButter();
		}
		break;
	default:
		break;
	}

	if (aEffect != ParticleEffect::PARTICLE_NONE)
	{
		if (theZombie)
		{
			float aPosX = aSplatPosX + 52.0f - theZombie->mX;
			float aPosY = aSplatPosY - theZombie->mY;
			if (theZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL || theZombie->mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL)
			{
				aPosY += 60.0f;
			}
			if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
			{
				aPosX -= 80.0f;
			}
			else if (mPosX > theZombie->mX + 40 && mMotionType != ProjectileMotion::MOTION_LOBBED)
			{
				aPosX -= 60.0f;
			}

			aPosY = std::clamp(aPosY, 20.0f, 100.0f);
			theZombie->AddAttachedParticle(aPosX, aPosY, aEffect);
		}
		else
		{
			mApp->AddPvzpParticle(aSplatPosX, aSplatPosY, mRenderOrder + 1, aEffect);
		}
	}

	bool aPierce = ModConfig::CACTUS_PIERCE > 0 && mProjectileType == ProjectileType::PROJECTILE_SPIKE;
	if (mModPierceHitsLeft > 0)
	{
		--mModPierceHitsLeft;
		aPierce = true;
	}
	if (!aPierce)
	{
		Die();
	}
}

void Projectile::Update()
{
	mProjectileAge++;
	for (int i = 0; i < 8; i++)
	{
		if (mModCattailHitTimers[i] > 0)
			mModCattailHitTimers[i]--;
	}
	if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mBoard->mCutScene->ShouldRunUpsellBoard())
		return;

	int aTime = 20;
	if (mProjectileType == ProjectileType::PROJECTILE_PEA ||
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA ||
		mProjectileType == ProjectileType::PROJECTILE_CABBAGE ||
		mProjectileType == ProjectileType::PROJECTILE_MELON ||
		mProjectileType == ProjectileType::PROJECTILE_WINTERMELON ||
		mProjectileType == ProjectileType::PROJECTILE_KERNEL ||
		mProjectileType == ProjectileType::PROJECTILE_BUTTER ||
		mProjectileType == ProjectileType::PROJECTILE_COBBIG ||
		mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA ||
		mProjectileType == ProjectileType::PROJECTILE_SPIKE)
	{
		aTime = 0;
	}
	if (mProjectileAge > aTime)
	{
		mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
	}

	if (mClickBackoffCounter > 0)
	{
		mClickBackoffCounter--;
	}
	mRotation += mRotationSpeed;

	UpdateMotion();
	AttachmentUpdateAndMove(mAttachmentID, mPosX, mPosY + mPosZ);
}

void Projectile::Draw(Graphics* g)
{
	const ProjectileDefinition& aProjectileDef = GetProjectileDef();

	Image* aImage = nullptr;
	float aScale = 1.0f;
	switch (mProjectileType)
	{
	case ProjectileType::PROJECTILE_COBBIG:
		aImage = IMAGE_REANIM_COBCANNON_COB;
		aScale = 0.9f;
		// [PVZ-MOD] 合并加农炮：炮弹素材换成基底投手弹。
		if (mModCobVisualBase == SeedType::SEED_CABBAGEPULT)
		{
			aImage = IMAGE_REANIM_CABBAGEPULT_CABBAGE;
			aScale = 1.2f;
		}
		else if (mModCobVisualBase == SeedType::SEED_MELONPULT)
		{
			aImage = IMAGE_REANIM_MELONPULT_MELON;
			aScale = 1.1f;
		}
		else if (mModCobVisualBase == SeedType::SEED_WINTERMELON)
		{
			aImage = IMAGE_REANIM_WINTERMELON_PROJECTILE;
			aScale = 1.1f;
		}
		else if (mModCobVisualBase == SeedType::SEED_KERNELPULT)
		{
			aImage = IMAGE_REANIM_CORNPULT_KERNAL;
			aScale = 1.15f;
		}
		break;
	case ProjectileType::PROJECTILE_PEA:
	case ProjectileType::PROJECTILE_ZOMBIE_PEA:
		aImage = IMAGE_PROJECTILEPEA;
		break;
	case ProjectileType::PROJECTILE_SNOWPEA:
		aImage = IMAGE_PROJECTILESNOWPEA;
		break;
	case ProjectileType::PROJECTILE_FIREBALL:
		aImage = nullptr;
		break;
	case ProjectileType::PROJECTILE_SPIKE:
		aImage = IMAGE_PROJECTILECACTUS;
		break;
	case ProjectileType::PROJECTILE_STAR:
		aImage = IMAGE_PROJECTILE_STAR;
		break;
	case ProjectileType::PROJECTILE_PUFF:
		aImage = IMAGE_PUFFSHROOM_PUFF1;
		aScale = PvzpAnimateCurveFloat(0, 30, mProjectileAge, 0.3f, 1.0f, PvzpCurves::CURVE_LINEAR);
		break;
	case ProjectileType::PROJECTILE_BASKETBALL:
		aImage = IMAGE_REANIM_ZOMBIE_CATAPULT_BASKETBALL;
		aScale = 1.1f;
		break;
	case ProjectileType::PROJECTILE_CABBAGE:
		aImage = IMAGE_REANIM_CABBAGEPULT_CABBAGE;
		aScale = 1.0f;
		break;
	case ProjectileType::PROJECTILE_KERNEL:
		aImage = IMAGE_REANIM_CORNPULT_KERNAL;
		aScale = 0.95f;
		break;
	case ProjectileType::PROJECTILE_BUTTER:
		aImage = IMAGE_REANIM_CORNPULT_BUTTER;
		aScale = 0.8f;
		break;
	case ProjectileType::PROJECTILE_MELON:
		aImage = IMAGE_REANIM_MELONPULT_MELON;
		aScale = 1.0f;
		break;
	case ProjectileType::PROJECTILE_WINTERMELON:
		aImage = IMAGE_REANIM_WINTERMELON_PROJECTILE;
		aScale = 1.0f;
		break;
	case ProjectileType::PROJECTILE_SUNSHOT:
		// 改版：阳光弹的画面由附加的 REANIM_SUN 负责，这里不画贴图
		aImage = nullptr;
		break;
	default:
		PVZP_ASSERT(false);
		break;
	}

	bool aMirror = false;
	if (mMotionType == ProjectileMotion::MOTION_BEE_BACKWARDS)
	{
		aMirror = true;
	}

	if (aImage)
	{
		PVZP_ASSERT(aProjectileDef.mImageRow < aImage->mNumRows);
		PVZP_ASSERT(mFrame < aImage->mNumCols);

		int aCelWidth = aImage->GetCelWidth();
		int aCelHeight = aImage->GetCelHeight();
		Rect aSrcRect(aCelWidth * mFrame, aCelHeight * aProjectileDef.mImageRow, aCelWidth, aCelHeight);
		if (FloatApproxEqual(mRotation, 0.0f) && FloatApproxEqual(aScale, 1.0f))
		{
			Rect aDestRect(0, 0, aCelWidth, aCelHeight);
			g->DrawImageMirror(aImage, aDestRect, aSrcRect, aMirror);
		}
		else
		{
			float aOffsetX = mPosX + aCelWidth * 0.5f;
			float aOffsetY = mPosZ + mPosY + aCelHeight * 0.5f;
			SexyTransform2D aTransform;
			PvzpScaleRotateTransformMatrix(aTransform, aOffsetX + mBoard->mX, aOffsetY + mBoard->mY, mRotation, aScale, aScale);
			PvzpBltMatrix(g, aImage, aTransform, g->mClipRect, Color::White, g->mDrawMode, aSrcRect);
		}
	}

	if (mAttachmentID != AttachmentID::ATTACHMENTID_NULL)
	{
		Graphics theParticleGraphics(*g);
		MakeParentGraphicsFrame(&theParticleGraphics);
		AttachmentDraw(mAttachmentID, &theParticleGraphics, false);
	}
}

void Projectile::DrawShadow(Graphics* g)
{
	int aCelCol = 0;
	float aScale = 1.0f;
	float aStretch = 1.0f;
	float aOffsetX = mPosX - mX;
	float aOffsetY = mPosY - mY;

	int aGridX = mBoard->PixelToGridXKeepOnBoard(mX, mY);
	bool isHighGround = false;
	if (mBoard->mGridSquareType[aGridX][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND)
	{
		isHighGround = true;
	}
	if (mOnHighGround && !isHighGround)
	{
		aOffsetY += HIGH_GROUND_HEIGHT;
	}
	else if (!mOnHighGround && isHighGround)
	{
		aOffsetY -= HIGH_GROUND_HEIGHT;
	}

	if (mBoard->StageIsNight())
	{
		aCelCol = 1;
	}

	switch (mProjectileType)
	{
	case ProjectileType::PROJECTILE_PEA:
	case ProjectileType::PROJECTILE_ZOMBIE_PEA:
		aOffsetX += 3.0f;
		break;

	case ProjectileType::PROJECTILE_SNOWPEA:
		aOffsetX += -1.0f;
		aScale = 1.3f;
		break;

	case ProjectileType::PROJECTILE_STAR:
		aOffsetX += 7.0f;
		break;

	case ProjectileType::PROJECTILE_CABBAGE:
	case ProjectileType::PROJECTILE_KERNEL:
	case ProjectileType::PROJECTILE_BUTTER:
	case ProjectileType::PROJECTILE_MELON:
	case ProjectileType::PROJECTILE_WINTERMELON:
		aOffsetX += 3.0f;
		aOffsetY += 10.0f;
		aScale = 1.6f;
		break;

	case ProjectileType::PROJECTILE_SUNSHOT:
		return;  // 改版：阳光弹自带光晕，不画豌豆影子

	case ProjectileType::PROJECTILE_PUFF:
		return;

	case ProjectileType::PROJECTILE_COBBIG:
		aScale = 1.0f;
		aStretch = 3.0f;
		aOffsetX += 57.0f;
		break;

	case ProjectileType::PROJECTILE_FIREBALL:
		aScale = 1.4f;
		break;
	default:
		break;
	}

	if (mMotionType == ProjectileMotion::MOTION_LOBBED)
	{
		float aHeight = std::clamp(-mPosZ, 0.0f, 200.0f);
		aScale *= 200.0f / (aHeight + 200.0f);
	}

	PvzpDrawImageCelScaledF(g, IMAGE_PEA_SHADOWS, aOffsetX, (mShadowY - mPosY + aOffsetY), aCelCol, 0, aScale * aStretch, aScale);
}

void Projectile::Die()
{
	mDead = true;

	if (mProjectileType == ProjectileType::PROJECTILE_PUFF || mProjectileType == ProjectileType::PROJECTILE_SNOWPEA)
	{
		AttachmentCrossFade(mAttachmentID, "FadeOut");
		AttachmentDetach(mAttachmentID);
	}
	else
	{
		AttachmentDie(mAttachmentID);
	}
}

Rect Projectile::GetProjectileRect()
{
	if (mProjectileType == ProjectileType::PROJECTILE_PEA ||
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA ||
		mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
	{
		return Rect(mX - 15, mY, mWidth + 15, mHeight);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		return Rect(mX + mWidth / 2 - 115, mY + mHeight / 2 - 115, 230, 230);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		return Rect(mX + 20, mY, 60, mHeight);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		return Rect(mX, mY, mWidth - 10, mHeight);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SPIKE)
	{
		return Rect(mX - 25, mY, mWidth + 25, mHeight);
	}
	else
	{
		return Rect(mX, mY, mWidth, mHeight);
	}
}

void Projectile::ConvertToFireball(int theGridX)
{
	if (mHitTorchwoodGridX == theGridX)
		return;

	mProjectileType = ProjectileType::PROJECTILE_FIREBALL;
	mHitTorchwoodGridX = theGridX;
	mApp->PlayFoley(FoleyType::FOLEY_FIREPEA);

	float aOffsetX = -25.0f;
	float aOffsetY = -25.0f;
	Reanimation* aFirePeaReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_FIRE_PEA);
	if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
	{
		aFirePeaReanim->OverrideScale(-1.0f, 1.0f);
		aOffsetX += 80.0f;
	}

	aFirePeaReanim->SetPosition(mPosX + aOffsetX, mPosY + aOffsetY);
	aFirePeaReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
	aFirePeaReanim->mAnimRate = RandRangeFloat(50.0f, 80.0f);
	AttachReanim(mAttachmentID, aFirePeaReanim, aOffsetX, aOffsetY);
}

void Projectile::ConvertToPea(int theGridX)
{
	if (mHitTorchwoodGridX == theGridX)
		return;

	AttachmentDie(mAttachmentID);
	mProjectileType = ProjectileType::PROJECTILE_PEA;
	mHitTorchwoodGridX = theGridX;
	mApp->PlayFoley(FoleyType::FOLEY_THROW);
}

const ProjectileDefinition& Projectile::GetProjectileDef()
{
	const ProjectileDefinition& aProjectileDef = gProjectileDefinition[mProjectileType];
	PVZP_ASSERT(aProjectileDef.mProjectileType == mProjectileType);

	return aProjectileDef;
}
