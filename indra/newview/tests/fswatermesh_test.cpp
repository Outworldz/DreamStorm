/**
 * @file fswatermesh_test.cpp
 * @brief Tests for the sea mesh that is fine near the camera and coarse far away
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
#include "../fswatermesh.h"
#include "../test/lltut.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <utility>

namespace tut
{
    struct watermesh_data
    {
        using Point = std::pair<long, long>;            // grid-wide position in quarter metres
        using Edge = std::pair<Point, Point>;

        struct Mesh
        {
            std::map<Edge, int> edges;                  // how many triangles use each edge
            double area = 0.0;
            size_t triangles = 0;
            bool flipped = false;
        };

        static Point at(double x0, double y0, const watermesh::Vertex& v)
        {
            return { std::lround((x0 + v.x) * 4.0), std::lround((y0 + v.y) * 4.0) };
        }

        static void add(Mesh& mesh, double x0, double y0, int wx, int wy, const watermesh::Focus& focus)
        {
            for (const auto& part : watermesh::build(x0, y0, wx, wy, focus))
            {
                for (size_t i = 0; i + 2 < part.indices.size(); i += 3)
                {
                    const Point p[3] = { at(x0, y0, part.vertices.at(part.indices[i])),
                                         at(x0, y0, part.vertices.at(part.indices[i + 1])),
                                         at(x0, y0, part.vertices.at(part.indices[i + 2])) };
                    const double twice = double(p[1].first - p[0].first) * double(p[2].second - p[0].second)
                                       - double(p[2].first - p[0].first) * double(p[1].second - p[0].second);
                    mesh.triangles++;
                    mesh.area += twice / 32.0;
                    mesh.flipped = mesh.flipped || twice < 0.0;
                    if (twice == 0.0)
                    {
                        continue;                       // draws nothing
                    }
                    for (int e = 0; e < 3; e++)
                    {
                        mesh.edges[std::minmax(p[e], p[(e + 1) % 3])]++;
                    }
                }
            }
        }

        // The longest triangle side, along x or y, that comes within reach metres of the eye.
        static double coarsest(const Mesh& mesh, double eye_x, double eye_y, double reach)
        {
            double longest = 0.0;
            for (const auto& entry : mesh.edges)
            {
                const Point& a = entry.first.first;
                const Point& b = entry.first.second;
                const double x = std::clamp(eye_x * 4.0, double(std::min(a.first, b.first)), double(std::max(a.first, b.first)));
                const double y = std::clamp(eye_y * 4.0, double(std::min(a.second, b.second)), double(std::max(a.second, b.second)));
                if (std::hypot(x / 4.0 - eye_x, y / 4.0 - eye_y) < reach)
                {
                    longest = std::max({ longest, std::abs(a.first - b.first) / 4.0, std::abs(a.second - b.second) / 4.0 });
                }
            }
            return longest;
        }
    };
    using watermesh_group = test_group<watermesh_data>;
    using watermesh_object = watermesh_group::object;
    watermesh_group watermesh_tests("FSWaterMesh");

    // A 768 m region well out on the grid, as on a real one.
    constexpr double RX = 1000.0 * 256.0;
    constexpr double RY = 1001.0 * 256.0;

    template<> template<>
    void watermesh_object::test<1>()
    {
        set_test_name("points are close together near the eye, even when it has moved since the mesh was built");
        for (double drift : { 0.0, watermesh::MOVE_METRES })
        {
            const watermesh::Focus focus = { RX + 390.0, RY + 371.0, 4.0 };
            Mesh mesh;
            add(mesh, RX, RY, 768, 768, focus);
            const double x = focus.x + drift;
            ensure("0.5 m within 32 m", coarsest(mesh, x, focus.y, 32.0) <= 0.5);
            ensure("1 m within 96 m", coarsest(mesh, x, focus.y, 96.0) <= 1.0);
            ensure("2 m within 256 m", coarsest(mesh, x, focus.y, 256.0) <= 2.0);
            ensure("4 m over the region", coarsest(mesh, x, focus.y, 768.0) <= 4.0);
        }
    }

    template<> template<>
    void watermesh_object::test<2>()
    {
        set_test_name("the water is covered once, with no triangle turned over");
        for (double x : { 0.0, 100.0, 390.5, 768.0 })
        {
            Mesh mesh;
            add(mesh, RX, RY, 768, 768, { RX + x, RY + 200.0, 2.0 });
            ensure("no triangle turned over", !mesh.flipped);
            ensure_equals("area", mesh.area, 768.0 * 768.0);
        }
    }

    template<> template<>
    void watermesh_object::test<3>()
    {
        set_test_name("no cracks inside a region or against the water next to it");
        const watermesh::Focus focus = { RX + 10.0, RY + 760.0, 2.0 };  // in a corner: all sizes meet the borders
        Mesh mesh;
        add(mesh, RX, RY, 768, 768, focus);
        for (int i = -1; i <= 3; i++)
        {
            for (int j = -1; j <= 3; j++)
            {
                if (i < 0 || i > 2 || j < 0 || j > 2)
                {
                    add(mesh, RX + i * 256.0, RY + j * 256.0, 256, 256, focus);
                }
            }
        }
        const long left = std::lround((RX - 256.0) * 4.0), right = std::lround((RX + 1024.0) * 4.0);
        const long low = std::lround((RY - 256.0) * 4.0), high = std::lround((RY + 1024.0) * 4.0);
        int cracks = 0;
        for (const auto& entry : mesh.edges)
        {
            const Point& a = entry.first.first;
            const Point& b = entry.first.second;
            const bool outside = (a.first == b.first && (a.first == left || a.first == right))
                              || (a.second == b.second && (a.second == low || a.second == high));
            cracks += entry.second != (outside ? 1 : 2);
        }
        ensure_equals("cracks", cracks, 0);
    }

    template<> template<>
    void watermesh_object::test<4>()
    {
        set_test_name("every part fits 16-bit indices");
        for (int width : { 256, 512, 768, 1024, 2048 })
        {
            size_t triangles = 0;
            for (const auto& part : watermesh::build(RX, RY, width, width, { RX + width * 0.5, RY + width * 0.5, 2.0 }))
            {
                ensure("vertices", !part.vertices.empty() && part.vertices.size() <= 65535);
                ensure("indices", *std::max_element(part.indices.begin(), part.indices.end()) < part.vertices.size());
                triangles += part.indices.size() / 3;
            }
            ensure("drawn", triangles > 0);
        }
    }

    template<> template<>
    void watermesh_object::test<5>()
    {
        set_test_name("a 768 m region and the water round it stay within the triangle budget");
        const watermesh::Focus focus = { RX + 384.0, RY + 384.0, 2.0 };
        Mesh mesh;
        for (int i = -2; i <= 4; i++)
        {
            for (int j = -2; j <= 4; j++)
            {
                if (i < 0 || i > 2 || j < 0 || j > 2)
                {
                    add(mesh, RX + i * 256.0, RY + j * 256.0, 256, 256, focus);
                }
            }
        }
        add(mesh, RX, RY, 768, 768, focus);
        ensure("triangles " + std::to_string(mesh.triangles), mesh.triangles <= 600000);
    }

    template<> template<>
    void watermesh_object::test<6>()
    {
        set_test_name("looking down from high up needs no fine mesh");
        Mesh low, high;
        add(low, RX, RY, 768, 768, { RX + 384.0, RY + 384.0, 2.0 });
        add(high, RX, RY, 768, 768, { RX + 384.0, RY + 384.0, 300.0 });
        ensure("fewer triangles", high.triangles * 3 < low.triangles);
    }

    template<> template<>
    void watermesh_object::test<7>()
    {
        set_test_name("the layout number changes exactly when the mesh does");
        const auto same = [](const std::vector<watermesh::Part>& a, const std::vector<watermesh::Part>& b)
        {
            return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const auto& p, const auto& q)
            {
                return p.indices == q.indices
                    && std::equal(p.vertices.begin(), p.vertices.end(), q.vertices.begin(), q.vertices.end(),
                                  [](const auto& v, const auto& w) { return v.x == w.x && v.y == w.y; });
            });
        };
        int changed = 0, unchanged = 0;
        watermesh::Focus before = { RX - 300.0, RY + 100.0, 2.0 };
        for (int step = 0; step < 40; step++)
        {
            watermesh::Focus after = before;
            after.x += 9.0;
            const bool equal = same(watermesh::build(RX, RY, 256, 256, before), watermesh::build(RX, RY, 256, 256, after));
            ensure_equals("layout number", watermesh::layout(RX, RY, 256, 256, before) == watermesh::layout(RX, RY, 256, 256, after), equal);
            (equal ? unchanged : changed)++;
            before = after;
        }
        ensure("saw both", changed > 0 && unchanged > 0);
    }

    template<> template<>
    void watermesh_object::test<8>()
    {
        set_test_name("small moves of the eye do not ask for a new mesh, large ones do");
        const watermesh::Focus focus = { RX, RY, 2.0 };
        ensure("a step", !watermesh::moved(focus, { RX + 3.0, RY - 3.0, 3.0 }));
        ensure("sideways", watermesh::moved(focus, { RX + watermesh::MOVE_METRES + 0.1, RY, 2.0 }));
        ensure("up", watermesh::moved(focus, { RX, RY, 2.1 + watermesh::MOVE_METRES }));
    }
}
