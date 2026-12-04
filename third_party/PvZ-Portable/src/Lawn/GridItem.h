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

#ifndef __GRIDITEM_H__
#define __GRIDITEM_H__

#include <cstdint>
#include "../ConstEnums.h"

constexpr const int NUM_MOTION_TRAIL_FRAMES = 12;

class LawnApp;
class Board;
class Zombie;
namespace Sexy
{
	class Graphics;
};

class MotionTrailFrame
{
public:
	float					mPosX;
	float					mPosY;
	float					mAnimTime;
};

class GridItem
{
public:
	LawnApp*				mApp;
	Board*					mBoard;
	GridItemType			mGridItemType;
	GridItemState			mGridItemState;
	int32_t					mGridX;
	int32_t					mGridY;
	int32_t					mGridItemCounter;
	int32_t					mRenderOrder;
	bool					mDead;
	float					mPosX;
	float					mPosY;
	float					mGoalX;
	float					mGoalY;
	ReanimationID			mGridItemReanimID;
	ParticleSystemID		mGridItemParticleID;
	ZombieType				mZombieType;
	SeedType				mSeedType;
	ScaryPotType			mScaryPotType;
	bool					mHighlighted;
	int32_t					mTransparentCounter;
	int32_t					mSunCount;
	MotionTrailFrame		mMotionTrailFrames[NUM_MOTION_TRAIL_FRAMES];
	int32_t					mMotionTrailCount;
	// [PVZ-MOD] 掉落地面的路障刚掉下来时的"捡起冷却"（帧），避免掉落的僵尸立刻又捡回去。
	// 故意不参与存档同步。
	int32_t					mModPickupDelay;
	int32_t					mModTangleCounter = 0;
	// [PVZ-MOD] 掉落防具的原始血量（换受损贴图用）与受击闪白倒计时
	int32_t					mModMaxHealth = 0;
	int32_t					mModHitFlash = 0;
	// [PVZ-MOD] 铁桶被植物打中后剩下的撞退距离（像素），每帧滑一点直到用完。
	// 故意不参与存档同步。
	float					mModKnockbackX;

public:
	GridItem();

	void					DrawLadder(Sexy::Graphics* g);
	void					DrawCrater(Sexy::Graphics* g);
	void					DrawGraveStone(Sexy::Graphics* g);
	void					GridItemDie();
	void					AddGraveStoneParticles();
	void					DrawGridItem(Sexy::Graphics* g);
	void					DrawGridItemOverlay(Sexy::Graphics* g);
	void					OpenPortal();
	void					Update();
	void					ClosePortal();
	void					DrawScaryPot(Sexy::Graphics* g);
	// [PVZ-MOD] 回血地砖
	void					DrawHealTile(Sexy::Graphics* g);
	void					UpdateHealTile();
	void					UpdateScaryPot();
	void					UpdatePortal();
	void					UpdateRake();
	Zombie*					RakeFindZombie();
	void					DrawIZombieBrain(Sexy::Graphics* g);
	void					UpdateBrain();
	void					DrawStinky(Sexy::Graphics* g);
	bool			IsOpenPortal();
};

#endif
