/**
 * @file fswatermesh.h
 * @brief The sea mesh: fine near the camera, coarse far away, with no cracks between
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

#ifndef FS_WATERMESH_H
#define FS_WATERMESH_H

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// Water is cut into 32 m tiles that line up with the whole grid, not with a region. The point
// spacing of a tile depends only on where it is and where the eye is, so every region and every
// empty square works out the same spacing for its neighbours' tiles as they do. Where two sizes
// meet, the finer tile uses only the coarser tile's points along that edge: that closes the seam.
namespace watermesh
{
    constexpr int    TILE_METRES  = 32;     // region sizes are multiples of 256
    constexpr double MOVE_METRES  = 8.0;    // how far the eye may go before the mesh is made again
    constexpr size_t MAX_VERTICES = 65535;  // 16-bit indices

    struct Focus
    {
        double x, y;                        // the eye, in grid-wide metres
        double height;                      // above the water
    };

    struct Vertex
    {
        float x, y;                         // metres from the patch's south-west corner
    };

    struct Part                             // one vertex buffer
    {
        std::vector<Vertex>   vertices;
        std::vector<uint16_t> indices;
    };

    // Metres between points of the tile at tile_x, tile_y (grid-wide metres / TILE_METRES).
    // The limits have MOVE_METRES to spare, so 0.5 m holds to 32 m from an eye that has moved.
    inline double spacing(long tile_x, long tile_y, const Focus& focus)
    {
        const double west = double(tile_x) * TILE_METRES, south = double(tile_y) * TILE_METRES;
        const double x = std::clamp(focus.x, west, west + TILE_METRES) - focus.x;
        const double y = std::clamp(focus.y, south, south + TILE_METRES) - focus.y;
        const double distance = std::sqrt(x * x + y * y + focus.height * focus.height) - MOVE_METRES;
        return distance < 32.0  ? 0.5
             : distance < 96.0  ? 1.0
             : distance < 256.0 ? 2.0
             : distance < 768.0 ? 4.0       // the shader has faded the waves out by 768 m
             : TILE_METRES;
    }

    struct Tile
    {
        double size;                        // metres between points
        double south, north, west, east;    // the same along each edge
    };

    inline Tile tileAt(long tile_x, long tile_y, const Focus& focus)
    {
        const double size = spacing(tile_x, tile_y, focus);
        return { size,
                 std::max(size, spacing(tile_x, tile_y - 1, focus)),
                 std::max(size, spacing(tile_x, tile_y + 1, focus)),
                 std::max(size, spacing(tile_x - 1, tile_y, focus)),
                 std::max(size, spacing(tile_x + 1, tile_y, focus)) };
    }

    inline void addTile(Part& part, float left, float bottom, const Tile& tile)
    {
        const int cells = int(TILE_METRES / tile.size);
        const size_t first = part.vertices.size();
        // Sized once and written straight in: this runs while the camera moves.
        part.vertices.resize(first + size_t(cells + 1) * (cells + 1));
        Vertex* vertex = part.vertices.data() + first;
        for (int y = 0; y <= cells; y++)
        {
            for (int x = 0; x <= cells; x++)
            {
                *vertex++ = { left + float(x * tile.size), bottom + float(y * tile.size) };
            }
        }

        // The point to use at x, y: on an edge, the nearest one before it that the neighbour has too.
        const int south = int(tile.south / tile.size), north = int(tile.north / tile.size);
        const int west = int(tile.west / tile.size), east = int(tile.east / tile.size);
        const auto point = [&](int x, int y)
        {
            const int px = y == 0 ? x / south * south : y == cells ? x / north * north : x;
            const int py = x == 0 ? y / west * west : x == cells ? y / east * east : y;
            return uint16_t(first + size_t(py) * (cells + 1) + px);
        };

        const size_t first_index = part.indices.size();
        part.indices.resize(first_index + size_t(cells) * cells * 6);
        uint16_t* index = part.indices.data() + first_index;
        for (int y = 0; y < cells; y++)
        {
            uint16_t sw = point(0, y), nw = point(0, y + 1);
            for (int x = 0; x < cells; x++)
            {
                const uint16_t se = point(x + 1, y), ne = point(x + 1, y + 1);
                // In the last corner both far edges pull points back; the other diagonal keeps the triangles upright.
                const bool corner = x == cells - 1 && y == cells - 1;
                *index++ = sw;
                *index++ = se;
                *index++ = corner ? ne : nw;
                *index++ = corner ? sw : se;
                *index++ = ne;
                *index++ = nw;
                sw = se;
                nw = ne;
            }
        }
    }

    template<typename F>
    void forEachTile(double x0, double y0, int width_x, int width_y, F f)
    {
        const long tile_x = std::lround(x0 / TILE_METRES), tile_y = std::lround(y0 / TILE_METRES);
        for (int y = 0; y < width_y / TILE_METRES; y++)
        {
            for (int x = 0; x < width_x / TILE_METRES; x++)
            {
                f(x, y, tile_x + x, tile_y + y);
            }
        }
    }

    // The water of a patch whose south-west corner is x0, y0 in grid-wide metres.
    inline std::vector<Part> build(double x0, double y0, int width_x, int width_y, const Focus& focus)
    {
        std::vector<Part> parts;
        forEachTile(x0, y0, width_x, width_y, [&](int x, int y, long tile_x, long tile_y)
        {
            const Tile tile = tileAt(tile_x, tile_y, focus);
            const size_t side = size_t(TILE_METRES / tile.size) + 1;
            if (parts.empty() || parts.back().vertices.size() + side * side > MAX_VERTICES)
            {
                parts.emplace_back();
                parts.back().vertices.reserve(MAX_VERTICES);
                parts.back().indices.reserve(MAX_VERTICES * 6);
            }
            addTile(parts.back(), float(x * TILE_METRES), float(y * TILE_METRES), tile);
        });
        return parts;
    }

    // A number that changes when build() would give a different mesh, without making it.
    inline uint64_t layout(double x0, double y0, int width_x, int width_y, const Focus& focus)
    {
        uint64_t hash = 14695981039346656037ull;
        forEachTile(x0, y0, width_x, width_y, [&](int, int, long tile_x, long tile_y)
        {
            const Tile tile = tileAt(tile_x, tile_y, focus);
            for (double metres : { tile.size, tile.south, tile.north, tile.west, tile.east })
            {
                hash = (hash ^ uint64_t(metres * 2.0)) * 1099511628211ull;
            }
        });
        return hash;
    }

    // The eye has gone far enough from where the mesh was made for.
    inline bool moved(const Focus& made_for, const Focus& eye)
    {
        const double x = eye.x - made_for.x, y = eye.y - made_for.y, z = eye.height - made_for.height;
        return x * x + y * y + z * z > MOVE_METRES * MOVE_METRES;
    }
}

#endif // FS_WATERMESH_H
