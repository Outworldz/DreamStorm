/**
 * @file fswaterwaves_test.cpp
 * @brief Tests that the sea drawn has the same waves as the PhysX engine
 *
 * $LicenseInfo:firstyear=2026&license=fsviewerlgpl$
 * Phoenix Firestorm Viewer Source Code
 * Copyright (C) 2026, The Phoenix Firestorm Project, Inc.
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
 * The Phoenix Firestorm Project, Inc., 1831 Oakwood Drive, Fairmont, Minnesota 56031-3225 USA
 * http://www.firestormviewer.org
 * $/LicenseInfo$
 */

#include "linden_common.h"
#include "../fswaterwaves.h"
#include "../test/lltut.h"

#include <cmath>

namespace tut
{
    struct Reference
    {
        waterwaves::Settings settings;
        int count;
        waterwaves::Wave waves[waterwaves::MAX_COUNT];
    };

    // Printed by PhysXWaves.cs itself (Opensimulator_Physx, main, 2027-01-01): settings are height, style,
    // direction, steepness, count; a wave is direction x, y, k, omega, amplitude, Q, phase.
    const Reference REFERENCES[] =
    {
        { { 1, 0.25, 90, -1, 4 }, 4, {
            { 1, 6.123233995736766E-17, 0.06756113233526437, 0.8141097642265098, 0.22624434389140272, 4.702222846466104, 0 },
            { 0.9713420698132614, -0.237685892326173, 0.11075595464797439, 1.042360741344679, 0.13800904977375567, 4.702222846466103, 1.7 },
            { 0.9440890203927842, 0.3296906452627873, 0.182597654960174, 1.3383882079424143, 0.083710407239819, 4.702222846466104, 4.1 },
            { 0.838670567945424, -0.5446390350150271, 0.2937440536315842, 1.69753620465834, 0.05203619909502263, 4.702222846466104, 2.9 },
        } },
        { { 2, 0.5, 200, 0.875, 5 }, 5, {
            { -0.34202014332566866, -0.9396926207859084, 0.09519977738150888, 0.9663900952061761, 0.425531914893617, 4.31986304287177, 0 },
            { -0.6087614290087207, -0.7933533402912352, 0.15606520882214572, 1.2373357258825306, 0.25957446808510637, 4.319863042871769, 1.7 },
            { 0.07845909572784507, -0.996917333733128, 0.2572966956256997, 1.5887355299382317, 0.1574468085106383, 4.319863042871769, 4.1 },
            { -0.882947592858927, -0.46947156278589075, 0.4139120755717777, 2.0150626445247646, 0.09787234042553192, 4.31986304287177, 2.9 },
            { 0.5877852522924732, -0.8090169943749473, 0.6799984098679206, 2.5827861701666865, 0.059574468085106386, 4.319863042871769, 5.3 },
        } },
        { { 3, 0, 0, 0, 4 }, 4, {
            { 0, 1, 0.05235987755982988, 0.7166940762012277, 0.6787330316742082, 0, 0 },
            { 0.17364817766693033, 0.984807753012208, 0.08583586485218013, 0.9176327338319439, 0.414027149321267, 0, 1.7 },
            { -0.24192189559966773, 0.9702957262759965, 0.14151318259413484, 1.1782378033523038, 0.251131221719457, 0, 4.1 },
            { 0.40673664307580015, 0.9135454576426009, 0.22765164156447776, 1.494410453572755, 0.1561085972850679, 0, 2.9 },
        } },
        { { 1.5, 1, 315, 0.5, 1 }, 1, {
            { -0.7071067811865477, 0.7071067811865474, 0.5235987755982988, 2.266385666346157, 0.75, 1.2732395447351628, 0 },
        } },
        { { 2, 0.75, 45, -1, 2 }, 2, {
            { 0.7071067811865476, 0.7071067811865476, 0.16110731556870733, 1.2571645738442596, 0.6211180124223603, 2.8106265590831554, 0 },
            { 0.9153114791194471, 0.40274668985873724, 0.2641103533913235, 1.6096342959718781, 0.37888198757763975, 2.8106265590831554, 1.7 },
        } },
        { { 2, 0.5, 10, 3, 9 }, 5, {
            { 0.17364817766693033, 0.984807753012208, 0.09519977738150888, 0.9663900952061761, 0.425531914893617, 4.690136959121601, 0 },
            { 0.4617486132350339, 0.8870108331782217, 0.15606520882214572, 1.2373357258825306, 0.25957446808510637, 4.6901369591216, 1.7 },
            { -0.25038000405444144, 0.9681476403781077, 0.2572966956256997, 1.5887355299382317, 0.1574468085106383, 4.6901369591216, 4.1 },
            { 0.788010753606722, 0.6156614753256583, 0.4139120755717777, 2.0150626445247646, 0.09787234042553192, 4.690136959121601, 2.9 },
            { -0.7193398003386511, 0.6946583704589974, 0.6799984098679206, 2.5827861701666865, 0.059574468085106386, 4.6901369591216, 5.3 },
        } },
        { { 2, 0.5, 10, 0.25, 0 }, 1, {
            { 0.17364817766693033, 0.984807753012208, 0.09519977738150888, 0.9663900952061761, 1, 2.626056561016273, 0 },
        } },
    };

    struct waterwaves_data
    {
    };
    using factory = test_group<waterwaves_data>;
    using object = factory::object;
    factory tf("fswaterwaves");

    template<> template<>
    void object::test<1>()
    {
        set_test_name("same waves as the PhysX engine, with steepness and count, automatic and out of range");
        for (const Reference& ref : REFERENCES)
        {
            waterwaves::Wave waves[waterwaves::MAX_COUNT];
            ensure_equals("count", waterwaves::build(ref.settings, waves), ref.count);
            for (int i = 0; i < ref.count; i++)
            {
                ensure_distance("direction x", waves[i].dir_x, ref.waves[i].dir_x, 1e-9);
                ensure_distance("direction y", waves[i].dir_y, ref.waves[i].dir_y, 1e-9);
                ensure_distance("wave number", waves[i].k, ref.waves[i].k, 1e-9);
                ensure_distance("omega", waves[i].omega, ref.waves[i].omega, 1e-9);
                ensure_distance("amplitude", waves[i].amp, ref.waves[i].amp, 1e-9);
                // The engine keeps its 0.95 limit as a float
                ensure_distance("steepness", waves[i].steep, ref.waves[i].steep, 1e-6);
                ensure_distance("phase", waves[i].phase, ref.waves[i].phase, 1e-9);
            }
        }
    }

    template<> template<>
    void object::test<2>()
    {
        set_test_name("a region that sends no steepness or count gets the original four waves");
        waterwaves::Settings settings;
        settings.height = 1.0;
        settings.style = 0.25;
        waterwaves::Wave waves[waterwaves::MAX_COUNT];
        ensure_equals("count", waterwaves::build(settings, waves), 4);
        double total = 0.0;
        for (int i = 0; i < 4; i++)
        {
            total += waves[i].steep * waves[i].k * waves[i].amp;
        }
        ensure_distance("steepness from the style", total, 0.2875, 1e-9);
    }

    template<> template<>
    void object::test<3>()
    {
        set_test_name("a flat sea and wild counts are safe");
        waterwaves::Settings settings;
        waterwaves::Wave waves[waterwaves::MAX_COUNT];
        settings.count = 1e300;
        ensure_equals("most", waterwaves::build(settings, waves), 5);
        ensure_equals("no pull on a flat sea", waves[0].steep, 0.0);
        settings.count = -1e300;
        ensure_equals("least", waterwaves::build(settings, waves), 1);
    }
}
