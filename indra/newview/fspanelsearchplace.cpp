/**
 * @file fspanelsearchplace.cpp
 * @brief Details of a place on another OpenSim grid, from the search service that lists it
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

#include "llviewerprecompiledheaders.h"

#ifdef OPENSIM
#include "fspanelsearchplace.h"

#include "fsworldmapmessage.h"
#include "llbutton.h"
#include "llcorehttputil.h"
#include "llcoros.h"
#include "lltexturectrl.h"
#include "lltrans.h"
#include "llviewertexture.h"

static LLPanelInjector<FSPanelSearchPlace> t_panel_search_place("panel_search_place");

void hypergrid::requestPlaceInfo(const std::string& url, const std::function<void(const LLSD& place, S32 http_status)>& callback)
{
    LLCoros::instance().launch("hypergrid::requestPlaceInfo",
        [url, callback]()
        {
            constexpr U32 PLACE_INFO_TIMEOUT = 15; // seconds

            LLCoreHttpUtil::HttpCoroutineAdapter adapter("FSPlaceInfo", LLCore::HttpRequest::DEFAULT_POLICY_ID);
            LLCore::HttpRequest::ptr_t request = std::make_shared<LLCore::HttpRequest>();
            LLCore::HttpOptions::ptr_t options = std::make_shared<LLCore::HttpOptions>();
            options->setTimeout(PLACE_INFO_TIMEOUT);
            options->setTransferTimeout(PLACE_INFO_TIMEOUT);
            options->setRetries(0);

            const LLSD result = adapter.getJsonAndSuspend(request, url, options);
            const LLCore::HttpStatus status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(
                result[LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS]);
            if (!status)
            {
                LL_WARNS("Search") << "No place details: " << status.toTerseString() << " " << status.toString() << LL_ENDL;
            }
            callback(status ? result : LLSD(), status.getType());
        });
}

LLPointer<LLViewerFetchedTexture> hypergrid::getPlaceMap(const LLSD& place)
{
    // The parcel picture is an asset of the other grid, which this region can't deliver. The other
    // region serves its own map as a JPEG. The address must end in .jpg, that selects the decoder.
    const std::string url = place["mapimage"].asString();
    if (!LLStringUtil::startsWith(url, "http://") && !LLStringUtil::startsWith(url, "https://"))
    {
        return nullptr;
    }
    return LLViewerTextureManager::getFetchedTextureFromUrl(url, FTT_MAP_TILE, true, LLGLTexture::BOOST_PREVIEW, LLViewerTexture::LOD_TEXTURE);
}

bool FSPanelSearchPlace::postBuild()
{
    mSnapshot = getChild<LLTextureCtrl>("place_snapshot");
    getChild<LLButton>("teleport_btn")->setClickedCallback([this](LLUICtrl*, const LLSD&) { hypergrid::teleportToDestination(mDestination); });
    getChild<LLButton>("map_btn")->setClickedCallback([this](LLUICtrl*, const LLSD&) { hypergrid::showDestinationOnMap(mDestination); });
    clear();
    return true;
}

void FSPanelSearchPlace::clear()
{
    ++mSerial;
    mDestination = {};
    mRegionMap = nullptr;
    mSnapshot->setValue(LLUUID::null);
    for (const char* name : { "place_name", "place_location", "place_rating", "place_traffic", "place_desc" })
    {
        getChild<LLUICtrl>(name)->setValue(LLStringUtil::null);
    }
    getChildView("teleport_btn")->setEnabled(false);
    getChildView("map_btn")->setEnabled(false);
}

void FSPanelSearchPlace::showPlace(const std::string& url, const std::string& name)
{
    clear();
    getChild<LLUICtrl>("place_name")->setValue(name);
    getChild<LLUICtrl>("place_desc")->setValue(LLTrans::getString("LoadingData"));

    hypergrid::requestPlaceInfo(url,
        [handle = getDerivedHandle<FSPanelSearchPlace>(), serial = mSerial](const LLSD& place, S32 http_status)
        {
            // The window may be closed by now, or something else selected
            FSPanelSearchPlace* self = handle.get();
            if (self && self->mSerial == serial)
            {
                self->displayPlace(place, http_status);
            }
        });
}

void FSPanelSearchPlace::displayPlace(const LLSD& place, S32 http_status)
{
    mDestination = hypergrid::parseEventDestination(place["address"].asString());
    if (!mDestination.isValid())
    {
        getChild<LLUICtrl>("place_desc")->setValue(getString(http_status == HTTP_NOT_FOUND ? "place_not_found" : "place_no_answer"));
        return;
    }

    std::string maturity = place["mature"].asString();
    LLStringUtil::toLower(maturity);
    getChild<LLUICtrl>("place_name")->setValue(place["name"].asString());
    getChild<LLUICtrl>("place_location")->setValue(mDestination.getDisplayText());
    getChild<LLUICtrl>("place_rating")->setValue(getString(maturity == "adult" ? "rating_adult" : maturity == "mature" ? "rating_moderate" : "rating_general"));
    getChild<LLUICtrl>("place_traffic")->setValue(llformat("%.0f", place["dwell"].asReal()));
    getChild<LLUICtrl>("place_desc")->setValue(place["description"].asString());
    getChildView("teleport_btn")->setEnabled(true);
    getChildView("map_btn")->setEnabled(true);

    mRegionMap = hypergrid::getPlaceMap(place);
    if (mRegionMap.notNull())
    {
        mSnapshot->setValue(mRegionMap->getID());
    }
}

#endif // OPENSIM
