/**
 * @file fspanelsearchplace.h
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

#ifndef FS_PANELSEARCHPLACE_H
#define FS_PANELSEARCHPLACE_H

#ifdef OPENSIM

#include "fshypergriddestination.h"
#include "llpanel.h"
#include "llpointer.h"

#include <functional>
#include <string>

class LLTextureCtrl;
class LLViewerFetchedTexture;

namespace hypergrid
{
    // Calls back on the main thread with the answer, or with an empty LLSD and the HTTP status if there is none
    void requestPlaceInfo(const std::string& url, const std::function<void(const LLSD& place, S32 http_status)>& callback);

    // The map of the region the place is in. Null if the answer has none. Keep the pointer while it is shown.
    LLPointer<LLViewerFetchedTexture> getPlaceMap(const LLSD& place);
}

class FSPanelSearchPlace : public LLPanel
{
    LOG_CLASS(FSPanelSearchPlace);
public:
    bool postBuild() override;

    // url: see hypergrid::getPlaceInfoURL()
    void showPlace(const std::string& url, const std::string& name);

private:
    void displayPlace(const LLSD& place, S32 http_status);
    void clear() override;

    LLTextureCtrl*                      mSnapshot{ nullptr };
    hypergrid::Destination              mDestination;
    LLPointer<LLViewerFetchedTexture>   mRegionMap;     // keeps the picture loaded by address, not by id
    U32                                 mSerial{ 0 };   // tells a late answer from one for the current place
};

#endif // OPENSIM
#endif // FS_PANELSEARCHPLACE_H
