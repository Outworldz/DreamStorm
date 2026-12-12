/**
 * @file llwind.h
 * @brief LLWind class header file
 *
 * $LicenseInfo:firstyear=2001&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2010, Linden Research, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Linden Research, Inc., 945 Battery Street, San Francisco, CA  94111  USA
 * $/LicenseInfo$
 */

#ifndef LL_LLWIND_H
#define LL_LLWIND_H

#include "llmath.h"
#include "v3math.h"
#include "v3dmath.h"

class LLVector3;
class LLBitPack;
class LLGroupHeader;

const F32 WIND_SCALE_HACK       = 2.0f; // hack to make wind speeds more realistic


class LLWind
{
public:
    LLWind();
    ~LLWind();
    void renderVectors();
    LLVector3 getVelocity(const LLVector3 &location); // "location" is region-local
    LLVector3 getVelocityNoisy(const LLVector3 &location, const F32 dim);   // "location" is region-local

    void decompress(LLBitPack &bitpack, LLGroupHeader *group_headerp);
    LLVector3 getAverage();

    void setOriginGlobal(const LLVector3d &origin_global);

    // <FS:Outworldz> Gusty wind: the region's GustyWind gust level (SimulatorFeatures OpenSimExtras.WindGusts),
    // 0 = a plain region, drawn exactly as before.
    void setGustLevel(F32 level);
    F32 getGustLevel() const { return mGustLevel; }
    // Flutter between -1 and 1 at 1.1, 1.9 and 2.7 Hz, phase from the position (same sum as the PhysX module).
    static F32 turbulence(F64 now, const LLVector3 &pos_region);
    // </FS:Outworldz>
private:
    S32 mSize;
    F32 * mVelX;
    F32 * mVelY;
    // <FS:Outworldz> Gusty wind: the lattice before the last update, when it came, and how often updates come
    F32 * mPrevVelX;
    F32 * mPrevVelY;
    F64 mLastUpdate;
    F64 mInterval;
    F32 mGustLevel;
    LLVector3 sample(const F32 *vel_x, const F32 *vel_y, S32 k, S32 i, S32 j, F32 dx, F32 dy) const;
    // </FS:Outworldz>

    LLVector3d mOriginGlobal;
    void init();

    LOG_CLASS(LLWind);
};

#endif
