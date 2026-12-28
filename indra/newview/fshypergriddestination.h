/**
 * @file fshypergriddestination.h
 * @brief Address of a place on another OpenSim grid, as listed in a search result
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

#ifndef FS_HYPERGRIDDESTINATION_H
#define FS_HYPERGRIDDESTINATION_H

#include "llformat.h"
#include "llstring.h"
#include "lluri.h"
#include "v3math.h"

#include <regex>
#include <string>

namespace hypergrid
{
    struct Destination
    {
        std::string mGrid;      // host:port
        std::string mRegion;    // unescaped region name
        LLVector3   mPosition;  // region-local, may be beyond 256 m in a var region

        bool isValid() const { return !mGrid.empty() && !mRegion.empty(); }

        // The form OpenSim resolves in a map name request
        std::string getRegionAddress() const { return mGrid + ":" + mRegion; }

        // For people to read
        std::string getDisplayText() const
        {
            return llformat("%s @ %s (%d, %d, %d)", mRegion.c_str(), mGrid.c_str(),
                (S32)mPosition.mV[VX], (S32)mPosition.mV[VY], (S32)mPosition.mV[VZ]);
        }

        std::string getHopURL() const
        {
            return "hop://" + mGrid + "/" + LLURI::escape(mRegion) +
                llformat("/%d/%d/%d", (S32)mPosition.mV[VX], (S32)mPosition.mV[VY], (S32)mPosition.mV[VZ]);
        }
    };

    // The event reply message has no field for the grid. A search service that lists events of many
    // grids puts the address in the last line of the description:
    //   hg.example.org:8002%20Region%20Name/128/128/25
    // Returns an invalid destination if the last line is anything else.
    inline Destination parseEventDestination(const std::string& description)
    {
        constexpr size_t MAX_ADDRESS_LENGTH = 512;
        constexpr F32 MAX_REGION_WIDTH = 16384.f;
        constexpr F32 MAX_HEIGHT = 16384.f;

        std::string line = description;
        LLStringUtil::trim(line);
        if (const auto pos = line.find_last_of("\r\n"); pos != std::string::npos)
        {
            line.erase(0, pos + 1);
        }
        LLStringUtil::trim(line);
        if (line.empty() || line.size() > MAX_ADDRESS_LENGTH)
        {
            return {};
        }

        // [scheme://]host.name:port, separator, region name
        static const std::regex address(R"(^(?:(?:hop|https?)://)?([A-Za-z0-9_-]+(?:\.[A-Za-z0-9_-]+)+:[0-9]{1,5})(?:%20|[ /:])(.+)$)", std::regex::icase);
        static const std::regex coordinates(R"(/([0-9]{1,5})(?:\.[0-9]*)?/([0-9]{1,5})(?:\.[0-9]*)?(?:/([0-9]{1,5})(?:\.[0-9]*)?)?/?$)");

        std::smatch match;
        if (!std::regex_match(line, match, address))
        {
            return {};
        }

        Destination dest;
        dest.mGrid = match[1].str();
        dest.mPosition.set(128.f, 128.f, 25.f);

        std::string region = match[2].str();
        std::smatch coords;
        if (std::regex_search(region, coords, coordinates))
        {
            const F32 x = (F32)std::stoi(coords[1].str());
            const F32 y = (F32)std::stoi(coords[2].str());
            const F32 z = coords[3].matched ? (F32)std::stoi(coords[3].str()) : 25.f;
            if (x < MAX_REGION_WIDTH && y < MAX_REGION_WIDTH && z < MAX_HEIGHT)
            {
                dest.mPosition.set(x, y, z);
            }
            region.erase(coords.position(0));
        }

        region = LLURI::unescape(region);
        LLStringUtil::trim(region);
        // These would make the address mean something else
        if (region.empty() || region.find_first_of("/:=") != std::string::npos || LLStringUtil::containsNonprintable(region))
        {
            return {};
        }
        dest.mRegion = region;
        return dest;
    }

    // The text above the address line that parseEventDestination() reads
    inline std::string removeAddressLine(const std::string& description)
    {
        std::string text = description;
        LLStringUtil::trimTail(text);
        const auto pos = text.find_last_of("\r\n");
        text.erase(pos == std::string::npos ? 0 : pos);
        LLStringUtil::trimTail(text);
        return text;
    }

    // A simulator only knows the parcels of its own grid, and parcel ids of different grids can be
    // equal. The Outworldz search service lists many grids and answers for all of them.
    // Returns an empty string for any other search service.
    inline std::string getPlaceInfoURL(const std::string& search_url, const std::string& parcel_id, const std::string& name)
    {
        static const std::regex service(R"(^https?://(?:www\.)?outworldz\.com(?::[0-9]+)?/search/.*$)", std::regex::icase);
        if (!std::regex_match(search_url, service))
        {
            return {};
        }
        return "https://outworldz.com/Search/PlaceInfo.php?id=" + LLURI::escape(parcel_id) + "&name=" + LLURI::escape(name);
    }

    // LLURLDispatcher looks for the region of a hop:// link on the current grid if it does not know
    // the grid in the link, and rejects a link without a region. The teleport command has neither
    // problem, and asks first. Returns the link unchanged if it is not a hop:// address with a port.
    inline std::string getTeleportCommand(const std::string& link)
    {
        static const std::regex hop(R"(^hop://([A-Za-z0-9_.-]+:[0-9]{1,5})(?:/([^/?#]*)((?:/[0-9]{1,5}(?:\.[0-9]*)?){2,3})?)?/?$)", std::regex::icase);
        std::smatch match;
        if (!std::regex_match(link, match, hop))
        {
            return link;
        }
        return "secondlife:///app/teleport/" + match[1].str() + ":" + match[2].str() + match[3].str();
    }
}

#endif // FS_HYPERGRIDDESTINATION_H
