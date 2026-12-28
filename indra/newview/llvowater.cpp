/**
 * @file llvowater.cpp
 * @brief LLVOWater class implementation
 *
 * $LicenseInfo:firstyear=2005&license=viewerlgpl$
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

#include "llviewerprecompiledheaders.h"

#include "llvowater.h"

#include "llviewercontrol.h"

#include "lldrawable.h"
#include "lldrawpoolwater.h"
#include "llface.h"
#include "llsky.h"
#include "llsurface.h"
#include "llviewercamera.h"
#include "llviewertexturelist.h"
#include "llviewerregion.h"
#include "llworld.h"
#include "pipeline.h"
#include "llspatialpartition.h"
// <FS:Outworldz> Sea waves: live changes by generic message, and the mesh
#include "fswatermesh.h"
#include "llagent.h"
#include "lldate.h"
#include "lldispatcher.h"
#include "llviewergenericmessage.h"
#include "message.h"
#include <algorithm>
#include <cmath>
#include <deque>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <vector>
// </FS:Outworldz>

///////////////////////////////////

template<class T> inline T LERP(T a, T b, F32 factor)
{
    return a + (b - a) * factor;
}

LLVOWater::LLVOWater(const LLUUID &id,
                     const LLPCode pcode,
                     LLViewerRegion *regionp) :
    LLStaticViewerObject(id, pcode, regionp),
    mRenderType(LLPipeline::RENDER_TYPE_WATER)
{
    // Terrain must draw during selection passes so it can block objects behind it.
    mbCanSelect = false;
// <FS:CR> Aurora Sim
    //setScale(LLVector3(256.f, 256.f, 0.f)); // Hack for setting scale for bounding boxes/visibility.
    setScale(LLVector3(mRegionp->getWidth(), mRegionp->getWidth(), 0.f));
// </FS:CR> Aurora Sim

    mIsEdgePatch = false;
}


void LLVOWater::markDead()
{
    LLViewerObject::markDead();
}


bool LLVOWater::isActive() const
{
    return false;
}


void LLVOWater::setPixelAreaAndAngle(LLAgent &agent)
{
    mAppAngle = 50;
    mPixelArea = 500*500;
}


// virtual
void LLVOWater::updateTextures()
{
}

// Never gets called
void  LLVOWater::idleUpdate(LLAgent &agent, const F64 &time)
{
}

LLDrawable *LLVOWater::createDrawable(LLPipeline *pipeline)
{
    pipeline->allocDrawable(this);
    mDrawable->setLit(false);
    mDrawable->setRenderType(mRenderType);

    LLDrawPoolWater *pool = (LLDrawPoolWater*) gPipeline.getPool(LLDrawPool::POOL_WATER);

    mDrawable->setNumFaces(1, pool, LLWorld::getInstance()->getDefaultWaterTexture());

    return mDrawable;
}

bool LLVOWater::updateGeometry(LLDrawable *drawable)
{
    LL_PROFILE_ZONE_SCOPED;
    LLFace *face;

    if (drawable->getNumFaces() < 1)
    {
        LLDrawPoolWater *poolp = (LLDrawPoolWater*) gPipeline.getPool(LLDrawPool::POOL_WATER);
        drawable->addFace(poolp, NULL);
    }
    face = drawable->getFace(0);
    if (!face)
    {
        return true;
    }

    // <FS:Outworldz> Sea waves. Hole water (filling empty grid squares around
    // the agent's region) belongs to the agent's region, so it carries on the
    // same waves. Far patches keep the coarse grid: the shader fades waves out by 768 m.
    const LLVector3 centre = getPositionAgent();
    const F32 region_half = getRegion() ? getRegion()->getWidth() * 0.5f : 128.f;
    const bool near_agent = llabs(centre.mV[VX] - region_half) < 1024.f && llabs(centre.mV[VY] - region_half) < 1024.f;
    const bool wave_mesh = !mIsEdgePatch && near_agent && LLPipeline::sRenderTransparentWater && LLWaterWaves::useWaveMesh(getRegion());
    static LLCachedControl<bool> fine_mesh(gSavedSettings, "FSWaterFineMesh", true);
    if (wave_mesh && fine_mesh)
    {
        return updateFineWaveGeometry(drawable);
    }
    mFineLayout = 0;
    if (drawable->getNumFaces() > 1)
    {
        // The fine mesh had several; everything below uses only the first.
        drawable->setNumFaces(1, (LLDrawPoolWater*)gPipeline.getPool(LLDrawPool::POOL_WATER), LLWorld::getInstance()->getDefaultWaterTexture());
    }
    if (wave_mesh)
    {
        return updateWaveGeometry(face);
    }
    // </FS:Outworldz>

//  LLVector2 uvs[4];
//  LLVector3 vtx[4];

    LLStrider<LLVector3> verticesp, normalsp;
    LLStrider<LLVector2> texCoordsp;
    LLStrider<U16> indicesp;
    U16 index_offset;


    // A quad is 4 vertices and 6 indices (making 2 triangles)
    static const unsigned int vertices_per_quad = 4;
    static const unsigned int indices_per_quad = 6;

    S32 size_x = LLPipeline::sRenderTransparentWater ? 8 : 1;
    S32 size_y = LLPipeline::sRenderTransparentWater ? 8 : 1;

    const LLVector3& scale = getScale();
    size_x *= (S32)llmin(llround(scale.mV[0] / 256.f), 8);
    size_y *= (S32)llmin(llround(scale.mV[1] / 256.f), 8);

    const S32 num_quads = size_x * size_y;
    face->setSize(vertices_per_quad * num_quads,
                  indices_per_quad * num_quads);

    LLVertexBuffer* buff = face->getVertexBuffer();
    if (!buff ||
        buff->getNumIndices() != face->getIndicesCount() ||
        buff->getNumVerts() != face->getGeomCount() ||
        face->getIndicesStart() != 0 ||
        face->getGeomIndex() != 0)
    {
        buff = new LLVertexBuffer(LLDrawPoolWater::VERTEX_DATA_MASK);
        if (!buff->allocateBuffer(face->getGeomCount(), face->getIndicesCount()))
        {
            LL_WARNS() << "Failed to allocate Vertex Buffer on water update to "
                << face->getGeomCount() << " vertices and "
                << face->getIndicesCount() << " indices" << LL_ENDL;
        }
        face->setIndicesIndex(0);
        face->setGeomIndex(0);
        face->setVertexBuffer(buff);
    }

    index_offset = face->getGeometry(verticesp,normalsp,texCoordsp, indicesp);

    LLVector3 position_agent;
    position_agent = getPositionAgent();
    face->mCenterAgent = position_agent;
    face->mCenterLocal = position_agent;

    S32 x, y;
    F32 step_x = getScale().mV[0] / size_x;
    F32 step_y = getScale().mV[1] / size_y;

    const LLVector3 up(0.f, step_y * 0.5f, 0.f);
    const LLVector3 right(step_x * 0.5f, 0.f, 0.f);
    const LLVector3 normal(0.f, 0.f, 1.f);

    F32 size_inv_x = 1.f / size_x;
    F32 size_inv_y = 1.f / size_y;

    for (y = 0; y < size_y; y++)
    {
        for (x = 0; x < size_x; x++)
        {
            S32 toffset = index_offset + 4*(y*size_x + x);
            position_agent = getPositionAgent() - getScale() * 0.5f;
            position_agent.mV[VX] += (x + 0.5f) * step_x;
            position_agent.mV[VY] += (y + 0.5f) * step_y;

            position_agent.mV[VX] = (F32)llround(position_agent.mV[VX]);
            position_agent.mV[VY] = (F32)llround(position_agent.mV[VY]);

            *verticesp++  = position_agent - right + up;
            *verticesp++  = position_agent - right - up;
            *verticesp++  = position_agent + right + up;
            *verticesp++  = position_agent + right - up;

            *texCoordsp++ = LLVector2(x*size_inv_x, (y+1)*size_inv_y);
            *texCoordsp++ = LLVector2(x*size_inv_x, y*size_inv_y);
            *texCoordsp++ = LLVector2((x+1)*size_inv_x, (y+1)*size_inv_y);
            *texCoordsp++ = LLVector2((x+1)*size_inv_x, y*size_inv_y);

            *normalsp++   = normal;
            *normalsp++   = normal;
            *normalsp++   = normal;
            *normalsp++   = normal;

            *indicesp++ = toffset + 0;
            *indicesp++ = toffset + 1;
            *indicesp++ = toffset + 2;

            *indicesp++ = toffset + 1;
            *indicesp++ = toffset + 3;
            *indicesp++ = toffset + 2;
        }
    }

    buff->unmapBuffer();

    mDrawable->movePartition();
    LLPipeline::sCompiles++;
    return true;
}

// <FS:Outworldz> Sea waves
namespace
{
    const F64 WAVE_GRAVITY = 9.81;
    const F64 WAVE_LENGTH_RATIO[LLWaterWaves::COUNT] = { 1.0, 0.61, 0.37, 0.23 };
    const F64 WAVE_TURN_DEGREES[LLWaterWaves::COUNT] = { 0.0, 25.0, -35.0, 60.0 };
    const F64 WAVE_PHASE[LLWaterWaves::COUNT]        = { 0.0, 1.7, 4.1, 2.9 };
    const F64 WAVE_PI = 3.14159265358979323846;

    const F32 WAVE_GRID_SPACING = 2.f;  // metres between water vertices on a moving sea
    const S32 WAVE_GRID_MAX     = 254;  // (n + 1)^2 vertices must fit 16-bit indices

    F64 waveLerp(F64 a, F64 b, F64 t) { return a + (b - a) * t; }

    // Live wave changes by region handle: { Height, Style, Direction }, as in SimulatorFeatures.
    std::map<U64, LLSD> sLiveWaves;

    // A number the sim wrote with a dot, whatever this PC's locale.
    bool waveNumber(const std::string& text, F64& value)
    {
        std::istringstream in(text);
        in.imbue(std::locale::classic());
        in >> value;
        return !in.fail() && std::isfinite(value);
    }

    // Redraw every sea near the agent: region water and the hole water that borrows the agent region's waves.
    void rebuildWater()
    {
        for (LLViewerRegion* regionp : LLWorld::getInstance()->getRegionList())
        {
            LLVOWater* waterp = regionp ? regionp->getLand().getWaterObj() : nullptr;
            if (waterp && waterp->mDrawable.notNull())
            {
                gPipeline.markRebuild(waterp->mDrawable, LLDrawable::REBUILD_ALL);
            }
        }
        LLWorld::getInstance()->updateWaterObjects();
    }

    // Generic message PhysXWaves from a sim: [height, style, direction]; height 0 = flat sea.
    class LLPhysXWavesDispatchHandler : public LLDispatchHandler
    {
    public:
        bool operator()(const LLDispatcher*, const std::string&, const LLUUID&, const sparam_t& strings) override
        {
            F64 height = 0.0, style = 0.0, direction = 0.0;
            if (strings.size() < 3 || !waveNumber(strings[0], height) || !waveNumber(strings[1], style)
                || !waveNumber(strings[2], direction))
            {
                LL_WARNS() << "PhysXWaves message with bad numbers" << LL_ENDL;
                return false;
            }
            // dispatch runs inside the message handler, so the sender is the region that sent it
            LLViewerRegion* regionp = LLWorld::getInstance()->getRegion(gMessageSystem->getSender());
            if (!regionp)
            {
                return true;
            }
            LLSD settings;
            settings["Height"] = height;
            settings["Style"] = style;
            settings["Direction"] = direction;
            sLiveWaves[regionp->getHandle()] = settings;
            LL_INFOS() << "Sea waves on " << regionp->getName() << " now " << height << " m, style " << style << LL_ENDL;
            rebuildWater();
            return true;
        }
    };
    LLPhysXWavesDispatchHandler sPhysXWavesHandler;

    // Boat wakes: pings from every region, in grid-wide metres and Unix seconds.
    struct WakePing
    {
        LLVector3d pos;
        F64 time, k, speed, width, amp, life;
        F64 received;   // this PC's clock when it arrived: a new ring grows in, it does not pop in
    };
    const F64 WAKE_FADE_IN = 0.3;   // seconds
    const size_t WAKE_PINGS_KEPT = 512;
    std::deque<WakePing> sWakePings;
    std::set<U64> sWakeRegions;     // regions that have sent wakes: their water gets the fine mesh

    // Generic message PhysXWake: one string per ping, "x y time k speed width amp life", region metres.
    class LLPhysXWakeDispatchHandler : public LLDispatchHandler
    {
    public:
        bool operator()(const LLDispatcher*, const std::string&, const LLUUID&, const sparam_t& strings) override
        {
            LLViewerRegion* regionp = LLWorld::getInstance()->getRegion(gMessageSystem->getSender());
            if (!regionp)
            {
                return true;
            }
            const LLVector3d origin = regionp->getOriginGlobal();
            for (const std::string& text : strings)
            {
                std::istringstream in(text);
                in.imbue(std::locale::classic());
                F64 x, y;
                WakePing p;
                in >> x >> y >> p.time >> p.k >> p.speed >> p.width >> p.amp >> p.life;
                if (in.fail() || !std::isfinite(p.time) || p.width <= 0.0 || p.life <= 0.0)
                {
                    LL_WARNS_ONCE() << "PhysXWake ping with bad numbers: " << text << LL_ENDL;
                    continue;
                }
                p.pos = origin + LLVector3d(x, y, 0.0);
                p.received = LLDate::now().secondsSinceEpoch();
                sWakePings.push_back(p);
            }
            while (sWakePings.size() > WAKE_PINGS_KEPT)
            {
                sWakePings.pop_front();
            }
            // Flat water is drawn as a few big squares; the first wake switches the region to the fine mesh.
            if (sWakeRegions.insert(regionp->getHandle()).second)
            {
                LL_INFOS() << "Boat wakes on " << regionp->getName() << LL_ENDL;
                rebuildWater();
            }
            return true;
        }
    };
    LLPhysXWakeDispatchHandler sPhysXWakeHandler;
}

void LLWaterWaves::registerLiveUpdates()
{
    if (!gGenericDispatcher.isHandlerPresent("PhysXWaves"))
    {
        gGenericDispatcher.addHandler("PhysXWaves", &sPhysXWavesHandler);
    }
    if (!gGenericDispatcher.isHandlerPresent("PhysXWake"))
    {
        gGenericDispatcher.addHandler("PhysXWake", &sPhysXWakeHandler);
    }
}

bool LLWaterWaves::useWaveMesh(LLViewerRegion* regionp)
{
    if (!regionp)
    {
        return false;
    }
    if (sWakeRegions.count(regionp->getHandle()))
    {
        return true;
    }
    LLWaterWaves waves;
    return forRegion(regionp, waves);
}

S32 LLWaterWaves::getWakeUniforms(const LLVector3d& agent_origin, const LLVector3d& agent_pos, F64 unix_time,
                                  F32 a[], F32 b[])
{
    // Forget rings that have died out.
    sWakePings.erase(std::remove_if(sWakePings.begin(), sWakePings.end(),
        [unix_time](const WakePing& p) { return unix_time - p.time >= p.life; }), sWakePings.end());

    std::vector<std::pair<F64, const WakePing*>> nearest;
    nearest.reserve(sWakePings.size());
    for (const WakePing& p : sWakePings)
    {
        nearest.emplace_back((p.pos - agent_pos).magVecSquared(), &p);
    }
    const size_t count = llmin(nearest.size(), (size_t)MAX_WAKES);
    std::partial_sort(nearest.begin(), nearest.begin() + count, nearest.end(),
        [](const auto& l, const auto& r) { return l.first < r.first; });

    for (size_t n = 0; n < count; n++)
    {
        const WakePing& p = *nearest[n].second;
        // The same ring as PhysXWakeField.HeightAt: its edge moves out at speed, and it fades
        // with age and as 1 / sqrt(radius) as it spreads.
        F64 age = llmax(0.0, unix_time - p.time);
        F64 front = p.speed * age;
        F64 height = p.amp * (1.0 - age / p.life) / sqrt(1.0 + front);
        // Rings arrive a few at a time; growing each in hides the steps.
        height *= llclamp((unix_time - p.received) / WAKE_FADE_IN, 0.0, 1.0);
        a[n * 4 + 0] = (F32)(p.pos.mdV[VX] - agent_origin.mdV[VX]);
        a[n * 4 + 1] = (F32)(p.pos.mdV[VY] - agent_origin.mdV[VY]);
        a[n * 4 + 2] = (F32)front;
        a[n * 4 + 3] = (F32)height;
        b[n * 4 + 0] = (F32)p.k;
        b[n * 4 + 1] = (F32)p.width;
        b[n * 4 + 2] = 0.f;
        b[n * 4 + 3] = 0.f;
    }
    return (S32)count;
}

void LLWaterWaves::clearLive(U64 region_handle)
{
    sLiveWaves.erase(region_handle);
}

bool LLWaterWaves::forRegion(LLViewerRegion* regionp, LLWaterWaves& waves)
{
    if (!regionp)
    {
        return false;
    }
    LLSD settings;
    auto live = sLiveWaves.find(regionp->getHandle());
    if (live != sLiveWaves.end())
    {
        settings = live->second;
    }
    else
    {
        if (!regionp->simulatorFeaturesReceived())
        {
            return false;
        }
        LLSD features;
        regionp->getSimulatorFeatures(features);
        if (!features.has("OpenSimExtras") || !features["OpenSimExtras"].has("PhysXWaves"))
        {
            return false;
        }
        settings = features["OpenSimExtras"]["PhysXWaves"];
    }
    F64 height = settings["Height"].asReal();
    if (height <= 0.0)
    {
        return false;
    }
    waves.set(height, settings["Style"].asReal(), settings["Direction"].asReal());
    return true;
}

void LLWaterWaves::set(F64 height, F64 style, F64 direction_degrees)
{
    style = llclamp(style, 0.0, 1.0);
    F64 main_length = waveLerp(120.0, 12.0, style);
    F64 steepness   = waveLerp(0.15, 0.7, style);
    F64 spread      = waveLerp(0.4, 1.0, style);

    F64 amp_sum = 0.0;
    for (S32 i = 0; i < COUNT; i++)
    {
        amp_sum += WAVE_LENGTH_RATIO[i];
    }
    for (S32 i = 0; i < COUNT; i++)
    {
        F64 length  = main_length * WAVE_LENGTH_RATIO[i];
        F64 heading = (direction_degrees + WAVE_TURN_DEGREES[i] * spread) * WAVE_PI / 180.0;
        mDirX[i]  = sin(heading);
        mDirY[i]  = cos(heading);
        mK[i]     = 2.0 * WAVE_PI / length;
        mOmega[i] = sqrt(WAVE_GRAVITY * mK[i]);
        mAmp[i]   = 0.5 * height * WAVE_LENGTH_RATIO[i] / amp_sum;
        mSteep[i] = mAmp[i] > 0.0 ? steepness / (mK[i] * mAmp[i] * COUNT) : 0.0;
    }
}

void LLWaterWaves::getUniforms(const LLVector3d& agent_origin, F64 unix_time,
                               F32 k[4], F32 amp[4], F32 qa[4], F32 dir_x[4], F32 dir_y[4], F32 phase[4]) const
{
    for (S32 i = 0; i < COUNT; i++)
    {
        k[i]     = (F32)mK[i];
        amp[i]   = (F32)mAmp[i];
        qa[i]    = (F32)(mSteep[i] * mAmp[i]);
        dir_x[i] = (F32)mDirX[i];
        dir_y[i] = (F32)mDirY[i];
        // The huge part of the phase (grid position and clock) in doubles here;
        // the shader adds only k * (dir . agent position).
        F64 p = mK[i] * (mDirX[i] * agent_origin.mdV[VX] + mDirY[i] * agent_origin.mdV[VY])
              - mOmega[i] * unix_time + WAVE_PHASE[i];
        phase[i] = (F32)fmod(p, 2.0 * WAVE_PI);
    }
}

namespace
{
    watermesh::Focus sFineFocus = { 0.0, 0.0, 0.0 };    // where the camera was when the fine meshes were laid out

    // A water object's south-west corner in grid-wide metres.
    LLVector3d waterCorner(const LLVOWater& water)
    {
        return water.getPositionGlobal() - LLVector3d(water.getScale() * 0.5f);
    }
}

void LLVOWater::updateFineMeshes()
{
    LLViewerRegion* agent_region = gAgent.getRegion();
    if (!agent_region)
    {
        return;
    }
    static LLCachedControl<bool> fine_mesh(gSavedSettings, "FSWaterFineMesh", true);
    static bool was_fine = fine_mesh;
    const LLVector3 eye = LLViewerCamera::getInstance()->getOrigin();
    const LLVector3d eye_global = gAgent.getPosGlobalFromAgent(eye);
    const watermesh::Focus focus = { eye_global.mdV[VX], eye_global.mdV[VY], eye.mV[VZ] - agent_region->getWaterHeight() };

    if (was_fine != fine_mesh)
    {
        was_fine = fine_mesh;
        sFineFocus = focus;
        rebuildWater();
        return;
    }
    if (!fine_mesh || !watermesh::moved(sFineFocus, focus))
    {
        return;
    }
    // All water moves to the new focus together, so the edges between regions keep matching.
    sFineFocus = focus;
    const auto check = [](LLVOWater* waterp)
    {
        if (!waterp || !waterp->mFineLayout || waterp->mDrawable.isNull())
        {
            return;
        }
        const LLVector3d corner = waterCorner(*waterp);
        const LLVector3& scale = waterp->getScale();
        if (watermesh::layout(corner.mdV[VX], corner.mdV[VY], (S32)llround(scale.mV[VX]), (S32)llround(scale.mV[VY]), sFineFocus) != waterp->mFineLayout)
        {
            gPipeline.markRebuild(waterp->mDrawable, LLDrawable::REBUILD_ALL);
        }
    };
    for (LLViewerRegion* regionp : LLWorld::getInstance()->getRegionList())
    {
        check(regionp ? regionp->getLand().getWaterObj() : nullptr);
    }
    for (const LLPointer<LLVOWater>& waterp : LLWorld::getInstance()->getHoleWaterObjects())
    {
        check(waterp.get());
    }
}

bool LLVOWater::updateFineWaveGeometry(LLDrawable* drawable)
{
    const LLVector3& scale = getScale();
    const LLVector3d corner_global = waterCorner(*this);
    const S32 width_x = (S32)llround(scale.mV[VX]);
    const S32 width_y = (S32)llround(scale.mV[VY]);
    const std::vector<watermesh::Part> parts = watermesh::build(corner_global.mdV[VX], corner_global.mdV[VY], width_x, width_y, sFineFocus);
    mFineLayout = watermesh::layout(corner_global.mdV[VX], corner_global.mdV[VY], width_x, width_y, sFineFocus);

    drawable->setNumFaces((S32)parts.size(), (LLDrawPoolWater*)gPipeline.getPool(LLDrawPool::POOL_WATER), LLWorld::getInstance()->getDefaultWaterTexture());

    // Hole water sits 256 m up with a 512 m height; the surface is its bottom.
    const LLVector3 corner = getPositionAgent() - scale * 0.5f;
    const LLVector3 normal(0.f, 0.f, 1.f);

    for (size_t n = 0; n < parts.size(); n++)
    {
        const watermesh::Part& part = parts[n];
        LLFace* face = drawable->getFace((S32)n);
        face->setSize((S32)part.vertices.size(), (S32)part.indices.size());
        face->setIndicesIndex(0);
        face->setGeomIndex(0);
        face->mCenterAgent = getPositionAgent();
        face->mCenterLocal = getPositionAgent();

        LLVertexBuffer* buff = face->getVertexBuffer();
        if (!buff ||
            buff->getNumIndices() != face->getIndicesCount() ||
            buff->getNumVerts() != face->getGeomCount())
        {
            buff = new LLVertexBuffer(LLDrawPoolWater::VERTEX_DATA_MASK);
            if (!buff->allocateBuffer(face->getGeomCount(), face->getIndicesCount()))
            {
                LL_WARNS() << "Failed to allocate Vertex Buffer for fine wave water, "
                    << face->getGeomCount() << " vertices and "
                    << face->getIndicesCount() << " indices" << LL_ENDL;
            }
            face->setVertexBuffer(buff);
        }

        LLStrider<LLVector3> verticesp, normalsp;
        LLStrider<LLVector2> texCoordsp;
        LLStrider<U16> indicesp;
        face->getGeometry(verticesp, normalsp, texCoordsp, indicesp);
        for (const watermesh::Vertex& v : part.vertices)
        {
            *verticesp++  = LLVector3(corner.mV[VX] + v.x, corner.mV[VY] + v.y, corner.mV[VZ]);
            *texCoordsp++ = LLVector2(v.x / scale.mV[VX], v.y / scale.mV[VY]);
            *normalsp++   = normal;
        }
        for (uint16_t index : part.indices)
        {
            *indicesp++ = index;
        }
        buff->unmapBuffer();
    }

    mDrawable->movePartition();
    LLPipeline::sCompiles++;
    return true;
}

bool LLVOWater::updateWaveGeometry(LLFace* face)
{
    const LLVector3& scale = getScale();
    const S32 cells_x = llclamp((S32)llround(scale.mV[VX] / WAVE_GRID_SPACING), 1, WAVE_GRID_MAX);
    const S32 cells_y = llclamp((S32)llround(scale.mV[VY] / WAVE_GRID_SPACING), 1, WAVE_GRID_MAX);
    const S32 row = cells_x + 1;

    face->setSize(row * (cells_y + 1), cells_x * cells_y * 6);

    LLVertexBuffer* buff = face->getVertexBuffer();
    if (!buff ||
        buff->getNumIndices() != face->getIndicesCount() ||
        buff->getNumVerts() != face->getGeomCount() ||
        face->getIndicesStart() != 0 ||
        face->getGeomIndex() != 0)
    {
        buff = new LLVertexBuffer(LLDrawPoolWater::VERTEX_DATA_MASK);
        if (!buff->allocateBuffer(face->getGeomCount(), face->getIndicesCount()))
        {
            LL_WARNS() << "Failed to allocate Vertex Buffer for wave water, "
                << face->getGeomCount() << " vertices and "
                << face->getIndicesCount() << " indices" << LL_ENDL;
        }
        face->setIndicesIndex(0);
        face->setGeomIndex(0);
        face->setVertexBuffer(buff);
    }

    LLStrider<LLVector3> verticesp, normalsp;
    LLStrider<LLVector2> texCoordsp;
    LLStrider<U16> indicesp;
    U16 index_offset = face->getGeometry(verticesp, normalsp, texCoordsp, indicesp);

    face->mCenterAgent = getPositionAgent();
    face->mCenterLocal = getPositionAgent();

    // Hole water sits 256 m up with a 512 m height; the surface is its bottom.
    const LLVector3 corner = getPositionAgent() - scale * 0.5f;
    const F32 water_z = corner.mV[VZ];
    const F32 step_x = scale.mV[VX] / cells_x;
    const F32 step_y = scale.mV[VY] / cells_y;
    const LLVector3 normal(0.f, 0.f, 1.f);

    for (S32 y = 0; y <= cells_y; y++)
    {
        for (S32 x = 0; x <= cells_x; x++)
        {
            *verticesp++  = LLVector3(corner.mV[VX] + x * step_x, corner.mV[VY] + y * step_y, water_z);
            *texCoordsp++ = LLVector2((F32)x / cells_x, (F32)y / cells_y);
            *normalsp++   = normal;
        }
    }

    for (S32 y = 0; y < cells_y; y++)
    {
        for (S32 x = 0; x < cells_x; x++)
        {
            U16 i0 = (U16)(index_offset + y * row + x);
            U16 i1 = i0 + 1;
            U16 i2 = (U16)(i0 + row);
            U16 i3 = i2 + 1;
            *indicesp++ = i0;
            *indicesp++ = i1;
            *indicesp++ = i2;
            *indicesp++ = i1;
            *indicesp++ = i3;
            *indicesp++ = i2;
        }
    }

    buff->unmapBuffer();

    mDrawable->movePartition();
    LLPipeline::sCompiles++;
    return true;
}
// </FS:Outworldz>

void LLVOWater::initClass()
{
}

void LLVOWater::cleanupClass()
{
}

void setVecZ(LLVector3& v)
{
    v.mV[VX] = 0;
    v.mV[VY] = 0;
    v.mV[VZ] = 1;
}

void LLVOWater::setIsEdgePatch(const bool edge_patch)
{
    mIsEdgePatch = edge_patch;
}

void LLVOWater::updateSpatialExtents(LLVector4a &newMin, LLVector4a& newMax)
{
    LLVector4a pos;
    pos.load3(getPositionAgent().mV);
    LLVector4a scale;
    scale.load3(getScale().mV);
    scale.mul(0.5f);

    newMin.setSub(pos, scale);
    newMax.setAdd(pos, scale);

    pos.setAdd(newMin,newMax);
    pos.mul(0.5f);

    mDrawable->setPositionGroup(pos);
}

U32 LLVOWater::getPartitionType() const
{
    if (mIsEdgePatch)
    {
        return LLViewerRegion::PARTITION_VOIDWATER;
    }

    return LLViewerRegion::PARTITION_WATER;
}

U32 LLVOVoidWater::getPartitionType() const
{
    return LLViewerRegion::PARTITION_VOIDWATER;
}

LLWaterPartition::LLWaterPartition(LLViewerRegion* regionp)
: LLSpatialPartition(0, false, regionp)
{
    mInfiniteFarClip = true;
    mDrawableType = LLPipeline::RENDER_TYPE_WATER;
    mPartitionType = LLViewerRegion::PARTITION_WATER;
}

LLVoidWaterPartition::LLVoidWaterPartition(LLViewerRegion* regionp) : LLWaterPartition(regionp)
{
    mOcclusionEnabled = false;
    mDrawableType = LLPipeline::RENDER_TYPE_VOIDWATER;
    mPartitionType = LLViewerRegion::PARTITION_VOIDWATER;
}
