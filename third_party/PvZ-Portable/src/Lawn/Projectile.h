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

#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include <cstdint>
#include "../ConstEnums.h"
#include "GameObject.h"

class Plant;
class Zombie;
class GridItem;
namespace Sexy
{
	class Graphics;
};
using namespace Sexy;

class ProjectileDefinition
{
public:
	ProjectileType          mProjectileType;
	int32_t                 mImageRow;
	int32_t                 mDamage;
};
extern const ProjectileDefinition gProjectileDefinition[NUM_PROJECTILES];

class Projectile : public GameObject
{
public:
	int32_t                 mFrame;
	int32_t                 mNumFrames;
	int32_t                 mAnimCounter;
	float                   mPosX;
	float                   mPosY;
	float                   mPosZ;
	float                   mVelX;
	float                   mVelY;
	float                   mVelZ;
	float                   mAccZ;
	float                   mShadowY;
	bool                    mDead;
	int32_t                 mAnimTicksPerFrame;
	ProjectileMotion        mMotionType;
	ProjectileType          mProjectileType;
	int32_t                 mProjectileAge;
	int32_t                 mClickBackoffCounter;
	float                   mRotation;
	float                   mRotationSpeed;
	bool                    mOnHighGround;
	int32_t                 mDamageRangeFlags;
	int32_t                 mHitTorchwoodGridX;
	AttachmentID            mAttachmentID;
	float                   mCobTargetX;
	int32_t                 mCobTargetRow;
	ZombieID                mTargetZombieID;
	int32_t                 mLastPortalX;
	// [PVZ-MOD] 穿透弹（仙人掌尖刺）记录已经命中过的目标，避免同一目标每帧重复掉血
	bool                    mModPrecise = false;
	// [PVZ-MOD] 星星果：子弹可穿透多个僵尸，且仅在第一次命中时造成精确（绕甲）伤害
	int32_t                 mModPierceHitsLeft = 0;
	bool                    mModFirstHitPrecise = false;
	bool                    mModFirstHitDone = false;
	int32_t                 mModDamageOverride = 0;
	bool                    mModRehome = false;      // [PVZ-MOD] homing projectile re-targets when its target dies
	float                   mModHomingSpeed = 0.0f;  // [PVZ-MOD] 0 = vanilla homing speed (2.0 px/frame)
	// [PVZ-MOD] 玉米炮迫击炮形态的「弹头」：落地时炸成多个基底植物子弹，总伤害约等于玉米炮弹
	bool                    mModCobPayload = false;
	SeedType                mModPayloadBase = SeedType::SEED_NONE;
	int32_t                 mModPayloadCount = 0;
	bool                    mModRadialPayload = false;  // 载荷子弹：杨桃式放射，需要按身体高度换算行
	bool                    mModCobCannonPayload = false; // 双格加农炮：先结算炮弹本体伤害，再放射散射
	bool                    mModGloomPuff = false;        // 忧郁菇 8 方向短射程小喷菇弹
	float                   mModGloomPuffStartX = 0.0f;
	float                   mModGloomPuffStartY = 0.0f;
	// [PVZ-MOD] 合并玉米炮：把炮弹贴图换成基底投手弹，并记录玉米投手炮弹的黄油命中
	SeedType                mModCobVisualBase = SeedType::SEED_NONE;
	bool                    mModCobButter = false;
	// [PVZ-MOD] cat tail: infinite-pierce directional spike, per-zombie hit cooldown
	bool                    mModCattailSpike = false;
	Zombie*                 mModCattailHitZombies[8] = {};
	int32_t                 mModCattailHitTimers[8] = {};
	Zombie*                 mModLastZombieHit;
	GridItem*               mModLastArmorHit;

public:
	Projectile();
	~Projectile();

	void                    ProjectileInitialize(int theX, int theY, int theRenderOrder, int theRow, ProjectileType theProjectileType);
	void                    Update();
	void                    Draw(Graphics* g);
	void                    DrawShadow(Graphics* g);
	void                    Die();
	void                    DoImpact(Zombie* theZombie);
	void                    UpdateMotion();
	void                    CheckForCollision();
	Zombie*                 FindCollisionTarget();
	void                    UpdateLobMotion();
	void                    SpawnModCobPayload();
	void                    CheckForHighGround();
	bool                    CantHitHighGround();
	void                    DoSplashDamage(Zombie* theZombie);
	const ProjectileDefinition&   GetProjectileDef();
	unsigned int            GetDamageFlags(Zombie* theZombie/* = nullptr*/);
	Rect                    GetProjectileRect();
	void                    UpdateNormalMotion();
	Plant*                  FindCollisionTargetPlant();
	void                    ConvertToFireball(int theGridX);
	void                    ConvertToPea(int theGridX);
	bool                    IsSplashDamage(Zombie* theZombie/* = nullptr*/);
	void                    PlayImpactSound(Zombie* theZombie);
	bool                    IsZombieHitBySplash(Zombie* theZombie);
	bool                    PeaAboutToHitTorchwood();

};

#endif
