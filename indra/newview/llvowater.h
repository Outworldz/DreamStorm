/**
 * @file llvowater.h
 * @brief Description of LLVOWater class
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

#ifndef LL_VOWATER_H
#define LL_VOWATER_H

#include "llviewerobject.h"
#include "llviewertexture.h"
#include "pipeline.h"
#include "v2math.h"
#include "fswaterwaves.h" // <FS:Outworldz/> Sea waves

const U32 N_RES = 16; //32          // number of subdivisions of wave tile
const U8  WAVE_STEP     = 8;

class LLSurface;
class LLViewerRegion;
class LLVector3d;
class LLHeavenBody;
class LLVOSky;
class LLFace;

class LLVOWater : public LLStaticViewerObject
{
public:
    enum
    {
        VERTEX_DATA_MASK =  (1 << LLVertexBuffer::TYPE_VERTEX) |
                            (1 << LLVertexBuffer::TYPE_NORMAL) |
                            (1 << LLVertexBuffer::TYPE_TEXCOORD0)
    };

    LLVOWater(const LLUUID &id, const LLPCode pcode, LLViewerRegion *regionp);

    /*virtual*/ void markDead();

    // Initialize data that's only inited once per class.
    static void initClass();
    static void cleanupClass();

    /*virtual*/ void idleUpdate(LLAgent &agent, const F64 &time);
    /*virtual*/ LLDrawable* createDrawable(LLPipeline *pipeline);
    /*virtual*/ bool        updateGeometry(LLDrawable *drawable);
    /*virtual*/ void        updateSpatialExtents(LLVector4a& newMin, LLVector4a& newMax);

    /*virtual*/ void updateTextures();
    /*virtual*/ void setPixelAreaAndAngle(LLAgent &agent); // generate accurate apparent angle and area

    virtual U32 getPartitionType() const;

    /*virtual*/ bool isActive() const; // Whether this object needs to do an idleUpdate.

    void setIsEdgePatch(const bool edge_patch);
    bool getIsEdgePatch() const { return mIsEdgePatch; }

    // <FS:Outworldz> Sea waves: once a frame, before geometry updates. When the camera has
    // moved far enough, rebuilds the water whose mesh would come out different.
    static void updateFineMeshes();
    // </FS:Outworldz>

protected:
    // <FS:Outworldz> Sea waves: a vertex every few metres so the sea can move.
    bool updateWaveGeometry(LLFace* face);
    // The same, but fine near the camera and coarse far away (fswatermesh.h).
    bool updateFineWaveGeometry(LLDrawable* drawable);
    // </FS:Outworldz>

    bool mIsEdgePatch;
    S32  mRenderType;
    U64  mFineLayout = 0; // <FS:Outworldz/> which fine sea mesh this water has; 0 = none
};

class LLVOVoidWater : public LLVOWater
{
public:
    LLVOVoidWater(LLUUID const& id, LLPCode pcode, LLViewerRegion* regionp) : LLVOWater(id, pcode, regionp)
    {
        mRenderType = LLPipeline::RENDER_TYPE_VOIDWATER;
    }

    /*virtual*/ U32 getPartitionType() const;
};

// <FS:Outworldz> Sea waves. The OpenSim PhysX engine moves boats on one to
// five Gerstner waves and sends their settings in SimulatorFeatures
// OpenSimExtras.PhysXWaves { Height, Style, Direction }, plus { Steepness, Count }
// when those are not the original sea's. fswaterwaves.h has the same math as
// PhysXWaves.cs, so the water drawn here is the water boats ride.
// Both sides use grid-wide metres and Unix time, so no messages are needed
// to keep them in step.
class LLWaterWaves
{
public:
    // The waves of a region's sea; false when its water is flat.
    static bool forRegion(LLViewerRegion* regionp, LLWaterWaves& waves);

    // A region can change its waves live (DreamGrid slider, LSL): it sends generic
    // message PhysXWaves [height, style, direction, steepness, count], which wins over the
    // SimulatorFeatures it sent on arrival. Safe to call more than once.
    static void registerLiveUpdates();

    // Fresh SimulatorFeatures for a region replace any live change it sent before.
    static void clearLive(U64 region_handle);

    // Boat wakes. A region sends generic message PhysXWake twice a second with new
    // "pings": points a moving or falling object passed. Each spreads out as a fading
    // ring, the same rings the PhysX engine rocks boats with (PhysXWake.cs).
    static const S32 MAX_WAKES = 64;

    // A region's water needs the fine moving mesh: it has waves, or it has sent wakes.
    static bool useWaveMesh(LLViewerRegion* regionp);

    // Shader uniforms for up to MAX_WAKES live rings nearest the agent, in agent
    // coordinates. a[4n..] = x, y, ring radius, height; b[4n..] = wave number, width, 0, 0.
    // Returns how many.
    static S32 getWakeUniforms(const LLVector3d& agent_origin, const LLVector3d& agent_pos, F64 unix_time,
                               F32 a[], F32 b[]);

    // Shader uniforms for vertices in agent coordinates, four numbers a wave, room for
    // waterwaves::MAX_COUNT. agent_origin is the agent region's global origin and unix_time
    // the shared wave clock. a[4n..] = wave number, amplitude, Q times amplitude, phase;
    // b[4n..] = direction x, y, 0, 0. Returns how many waves.
    S32 getUniforms(const LLVector3d& agent_origin, F64 unix_time, F32 a[], F32 b[]) const;

private:
    waterwaves::Wave mWaves[waterwaves::MAX_COUNT];
    S32 mCount = 0;
};
// </FS:Outworldz>

#endif // LL_VOSURFACEPATCH_H
