/**
 * @file fswaterwaves.h
 * @brief The Gerstner waves of an OpenSim PhysX sea, the same numbers as the simulator works out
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

#ifndef FS_WATERWAVES_H
#define FS_WATERWAVES_H

#include <algorithm>
#include <cmath>

// The same sum of waves as PhysXWaves.cs in https://github.com/Outworldz/Opensimulator_Physx, so the
// water drawn is the water boats ride. Change one and the other has to change with it.
namespace waterwaves
{
    constexpr int    MAX_COUNT      = 5;
    constexpr int    DEFAULT_COUNT  = 4;        // the original sea; the fifth wave is a short cross chop
    constexpr double AUTO_STEEPNESS = -1.0;     // any negative number: work it out from the style
    constexpr double MAX_STEEPNESS  = 0.95;     // at 1 the crests are cusps and the normal is undefined
    constexpr double PI             = 3.14159265358979323846;

    struct Settings
    {
        double height    = 0.0;                 // crest to trough, metres
        double style     = 0.0;                 // 0 = long slow swell .. 1 = short choppy sea
        double direction = 0.0;                 // compass degrees the waves travel
        double steepness = AUTO_STEEPNESS;      // 0 = round sine sea .. 0.95 = sharp peaked crests
        double count     = DEFAULT_COUNT;       // 1 .. 5; a double, so a wild number from a sim clamps safely
    };

    struct Wave
    {
        double dir_x, dir_y;                    // travel direction
        double k;                               // wave number, 2 pi / length
        double omega;                           // angular speed, deep water sqrt(g k)
        double amp;                             // metres
        double steep;                           // Gerstner Q, the sideways pull toward the crests
        double phase;                           // radians
    };

    // Fills waves[] and returns how many are in use.
    inline int build(const Settings& settings, Wave waves[MAX_COUNT])
    {
        constexpr double GRAVITY = 9.81;
        constexpr double LENGTH_RATIO[MAX_COUNT] = { 1.0, 0.61, 0.37, 0.23, 0.14 };
        constexpr double TURN_DEGREES[MAX_COUNT] = { 0.0, 25.0, -35.0, 60.0, -80.0 };
        constexpr double PHASE[MAX_COUNT]        = { 0.0, 1.7, 4.1, 2.9, 5.3 };
        const auto lerp = [](double a, double b, double t) { return a + (b - a) * t; };

        const int    count       = (int)std::min(std::max(settings.count, 1.0), (double)MAX_COUNT);
        const double height      = std::max(settings.height, 0.0);
        const double style       = std::min(std::max(settings.style, 0.0), 1.0);
        const double main_length = lerp(120.0, 12.0, style);
        const double spread      = lerp(0.4, 1.0, style);
        const double steepness   = settings.steepness < 0.0 ? lerp(0.15, 0.7, style)
                                                            : std::min(settings.steepness, MAX_STEEPNESS);

        double ratio_sum = 0.0;
        for (int i = 0; i < count; i++)
        {
            ratio_sum += LENGTH_RATIO[i];
        }
        for (int i = 0; i < count; i++)
        {
            const double heading = (settings.direction + TURN_DEGREES[i] * spread) * PI / 180.0;
            Wave& w = waves[i];
            w.dir_x = std::sin(heading);
            w.dir_y = std::cos(heading);
            w.k     = 2.0 * PI / (main_length * LENGTH_RATIO[i]);
            w.omega = std::sqrt(GRAVITY * w.k);
            w.amp   = 0.5 * height * LENGTH_RATIO[i] / ratio_sum;
            // Each wave gets an equal share of the steepness, or the crests would loop over.
            w.steep = w.amp > 0.0 ? steepness / (w.k * w.amp * count) : 0.0;
            w.phase = PHASE[i];
        }
        return count;
    }
}

#endif // FS_WATERWAVES_H
