/**
 * @file fshypergriddestination_test.cpp
 * @brief Tests for the address of events on other OpenSim grids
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
#include "../fshypergriddestination.h"
#include "../test/lltut.h"

namespace tut
{
    struct hgdestination_data {};
    using hgdestination_group = test_group<hgdestination_data>;
    using hgdestination_object = hgdestination_group::object;
    hgdestination_group hgdestination_tests("FSHypergridDestination");

    using hypergrid::parseEventDestination;

    template<> template<>
    void hgdestination_object::test<1>()
    {
        set_test_name("address in the last line, var region position");
        const auto dest = parseEventDestination("Dance!\nhop://other.example.org:8002/Elsewhere/1/2/3\nhg.example.org:8002%20Lonely%20Lands/302/744/24");
        ensure("valid", dest.isValid());
        ensure_equals("grid", dest.mGrid, "hg.example.org:8002");
        ensure_equals("region", dest.mRegion, "Lonely Lands");
        ensure_equals("position", dest.mPosition, LLVector3(302.f, 744.f, 24.f));
        ensure_equals("address", dest.getRegionAddress(), "hg.example.org:8002:Lonely Lands");
        ensure_equals("hop", dest.getHopURL(), "hop://hg.example.org:8002/Lonely%20Lands/302/744/24");
    }

    template<> template<>
    void hgdestination_object::test<2>()
    {
        set_test_name("position is optional, digits and dashes stay in the region name");
        const auto centre = parseEventDestination("text\nexample.com:8002%20Carpe%20Noctem%202");
        ensure_equals("region", centre.mRegion, "Carpe Noctem 2");
        ensure_equals("centre", centre.mPosition, LLVector3(128.f, 128.f, 25.f));
        const auto dashes = parseEventDestination("\nexample.com:8002%20Bar-Bus-Bay/458/50/22\r\n");
        ensure_equals("dashes", dashes.mRegion, "Bar-Bus-Bay");
        ensure_equals("sky", parseEventDestination("example.com:8002%20Dream%20World/96/135/7002").mPosition, LLVector3(96.f, 135.f, 7002.f));
        ensure_equals("out of range", parseEventDestination("example.com:8002%20A/99999/1/1").mPosition, LLVector3(128.f, 128.f, 25.f));
    }

    template<> template<>
    void hgdestination_object::test<3>()
    {
        set_test_name("ordinary text is not an address");
        for (const char* text : { "", "\n\n", "Come and dance", "Doors open 20:00 at the club", "Time:20 my place",
                                  "See https://example.com/page", "example.com:8002", "example.com:8002/", "example.com:8002/%20/1/2/3",
                                  "example.com:8002%20A%2FB/1/2/3", "example.com:8002%20A%3AB/1/2/3", "example.com:8002%20A%0AB/1/2/3",
                                  "example.com:8002%20Region/1/2/3\nwritten by hand below the address" })
        {
            ensure(std::string("reject ") + text, !parseEventDestination(text).isValid());
        }
        ensure("too long", !parseEventDestination("example.com:8002%20" + std::string(2000, 'a')).isValid());
    }

    template<> template<>
    void hgdestination_object::test<4>()
    {
        set_test_name("the address line is left out of the text");
        ensure_equals("readable", hypergrid::parseEventDestination("Play the game!\nthree.example.net:8002%20DreamGrid%20Physx%20Sandbox/301/377/46").getDisplayText(),
            "DreamGrid Physx Sandbox @ three.example.net:8002 (301, 377, 46)");
        using hypergrid::removeAddressLine;
        ensure_equals("last line", removeAddressLine("Dance!\nAll night\n\nexample.com:8002%20A/1/2/3\r\n"), "Dance!\nAll night");
        ensure_equals("only line", removeAddressLine("example.com:8002%20A/1/2/3"), "");
        ensure_equals("empty", removeAddressLine(""), "");
    }

    template<> template<>
    void hgdestination_object::test<5>()
    {
        set_test_name("place details only from the search service that has them");
        using hypergrid::getPlaceInfoURL;
        const std::string id = "00e80300-00e8-0300-8000-000080000000";
        const std::string expected = "https://outworldz.com/Search/PlaceInfo.php?id=" + id + "&name=a.example.com%20B%20%26%20C";
        for (const char* url : { "https://outworldz.com/Search/index.htm?query=[QUERY]", "https://outworldz.com/Search/query.php", "http://www.Outworldz.com/search/" })
        {
            ensure_equals(url, getPlaceInfoURL(url, id, "a.example.com B & C"), expected);
        }
        for (const char* url : { "", "http://10.0.0.1:80/Search/SearchRegions.htm", "https://outworldz.com.example.org/Search/", "https://example.org/outworldz.com/Search/" })
        {
            ensure_equals(std::string("other ") + url, getPlaceInfoURL(url, id, "x"), "");
        }
    }

    template<> template<>
    void hgdestination_object::test<6>()
    {
        set_test_name("hop links become teleport commands");
        using hypergrid::getTeleportCommand;
        ensure_equals("full", getTeleportCommand("hop://hg.example.org:8002/Lonely%20Lands/302/744/24"), "secondlife:///app/teleport/hg.example.org:8002:Lonely%20Lands/302/744/24");
        ensure_equals("region", getTeleportCommand("hop://hg.example.org:8002/Lonely%20Lands"), "secondlife:///app/teleport/hg.example.org:8002:Lonely%20Lands");
        ensure_equals("default region", getTeleportCommand("hop://hg.example.org:8002"), "secondlife:///app/teleport/hg.example.org:8002:");
        ensure_equals("slash", getTeleportCommand("hop://hg.example.org:8002/"), "secondlife:///app/teleport/hg.example.org:8002:");
        for (const char* link : { "", "secondlife:///app/agent/x/about", "hop://example.org/Region", "hop://example.org:8002/app/agent/x/about", "https://example.com:80/A/1/2/3" })
        {
            ensure_equals(std::string("unchanged ") + link, getTeleportCommand(link), link);
        }
    }
}
