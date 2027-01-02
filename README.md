<img align="left" width="100" height="100" src="doc/dreamstorm_256.png" alt="DreamStorm logo"/>

**[Firestorm](https://www.firestormviewer.org) is a free client for 3D virtual worlds such as Second Life and various OpenSim worlds where users can create, connect and chat with others from around the world.**

> [!IMPORTANT]
> **This is the Outworldz fork, branch `Water`. It is NOT the official Firestorm viewer.**
> It is an unofficial build made by [Outworldz](https://www.outworldz.com) for [DreamGrid](https://www.outworldz.com/DreamGrid/) and other OpenSim grids. Please do not report problems with it to the Firestorm team; open an issue on [this fork](https://github.com/Outworldz/DreamStorm/issues) instead.

## DreamStorm (Firestorm with DreamGrid OceanMotion waves)

**DreamStorm** is the Outworldz name for this build. It draws moving sea waves on OpenSim regions that run the PhysX physics engine with waves turned on. The waves you see are the same waves the simulator uses, so boats and floating objects bob on the crests you see, not on flat water.

### Download

A signed Windows installer is on the [Releases page](https://github.com/Outworldz/DreamStorm/releases) of this fork.

- The installer is Authenticode-signed by Outworldz, so Windows shows Outworldz as the publisher.
- It installs as its own program, **Firestorm-DreamStorm**, next to any normal Firestorm. It does not replace or update the official viewer.
- It shares settings with the official 64-bit Firestorm (`%APPDATA%\Firestorm_x64`).
- This is an OpenSim build (open-source libraries only). It uses OpenAL for sound instead of FMOD, and OpenJPEG for textures instead of KDU, so textures may load a little slower than in the official viewer.

### How to see the waves

1. The region must run PhysX with waves on. In DreamGrid: region settings, Water tab, Sea Waves.
2. In the viewer, keep **Transparent Water** on (Preferences, Graphics). With it off, the water stays flat.
3. Keep your PC clock correct (Windows time sync on). The waves are timed by the clock, so a wrong clock moves the crests away from where the boats are.

The simulator tells the viewer about the waves through the region's simulator features (`OpenSimExtras.PhysXWaves`: Height, Style, Direction). Regions without it, and every Second Life region, show normal flat water.

### Live wave changes and boat wakes

[DreamStorm 7.3.0.82975](https://github.com/Outworldz/DreamStorm/releases/tag/dreamstorm-7.3.0.82975) added both features. Keep **Transparent Water** on for both.

- **Live wave changes:** When a compatible PhysX region sends a live update, DreamStorm redraws the water as wave height, style, or direction changes. You don’t need to leave and re-enter the region. If the region only sends wave settings on entry, re-enter to pick up changes.
- **Boat wakes:** When the region sends PhysX boat-wake data, DreamStorm draws spreading rings on the water, even when the sea is otherwise flat.

### Finer water near the camera

*New since release 7.4.1.83576.*

Moving water is now drawn with points 0.5 m apart near the camera, and further apart in the distance. Before, they were 2 to 4 m apart everywhere, depending on the size of the region. Splashes, ripples and boat wakes are round and smooth, and the water of neighbouring regions meets without gaps.

It draws fewer triangles in total than before. To compare it with the older water, turn off `FSWaterFineMesh` in Debug Settings.

### Sharper waves and wave count

*New since release 7.4.1.83579.*

DreamStorm now draws the PhysX engine's `WaveSteepness` and `WaveCount` settings, so the water still matches the boats when a region changes them. Steepness runs from 0 (round waves) to 0.95 (sharp peaks for surfing); left on automatic, it follows the wave style as before. Count is 1 to 5 waves mixed together; 4 is the normal sea. Live changes show at once. Older DreamStorm versions draw the normal shape.

### Known limits

- Waves are drawn on your own region and on empty water up to about 1 km away. Water further out stays flat, and the waves fade out smoothly between 384 and 768 m.

### Flexible prims: trains, capes and skirts (FlexiFix)

DreamStorm also draws flexible prims better. It all happens in your own viewer: nothing changes on the server, and it works on Second Life and every OpenSim grid.

- **Smoother:** flexible prims are drawn with up to 64 pieces instead of 8, so a long train curves smoothly.
- **On the floor:** a flexible prim you wear rests on the floor you stand on, ground or prim, instead of sinking through it. A train falls in behind you when you walk and stays put when you stop, even on a ramp.
- **Cloth (experimental, off by default):** turn on `DSFlexiCloth`. Round prims hang as a tube (skirts) and keep their flexi shape with a cloth sway; boxes hang as a sheet (capes, trains). Past 16 m from the camera they go back to normal flexi. Legs can still poke through a skirt, and twist is ignored in cloth mode.

The settings are in Debug Settings (Advanced menu, Show Debug Settings, or Ctrl+Alt+Shift+S):

| Setting | What it does | Default |
|---|---|---|
| `DSFlexiExtraRenderSubdivisions` | Extra smoothness, 0 to 3; each step doubles the pieces. 0 = normal viewer. | 3 |
| `DSFlexiFloorFromFootPlane` | Worn flexi prims rest on the floor you stand on. | on |
| `DSFlexiTerrainCollision` | Flexi prims also rest on the ground, even ones nobody wears. | off |
| `DSFlexiGroundFriction` | How much a flexi on the floor resists sliding, 0 (ice) to 1 (stays put). | 1 |
| `DSFlexiFloorOffset` | Extra gap above the floor, in metres. | 0.05 |
| `DSFlexiCloth` | Cloth mode. | off |
| `DSFlexiClothShape` | How closely cloth skirts keep their flexi shape, 0 (loose drape) to 1 (almost normal flexi). | 0.05 |
| `DSFlexiClothMaxDistance` | Past this camera distance, in metres, cloth goes back to normal flexi. | 16 |

With every setting at 0 or off, flexible prims draw exactly as in Firestorm. The flexi data sent by the simulator is unchanged.

### Search across OpenSim grids

*New since release 7.4.0.83532.*

The Outworldz search lists places, land, events and classified ads from many OpenSim grids. DreamStorm can now show and visit results that are on another grid. Your grid must use the Outworldz search. In Second Life, search works as before.

- **Places and Land Sales:** the details of a place on another grid now load instead of staying on "Loading...". You see its description, traffic, maturity rating and location, and the map of its region when the search service has one. If the place is gone or the search does not answer, DreamStorm says so.
- **Events:** **Teleport** and **Map** go to the event on its own grid. If the grid or region can't be reached, you get a message instead of being sent to the wrong place.
- **Classified ads:** an ad from another grid shows which grid and region it is on, and **Teleport** and **Map** take you there.
- **Web tab:** `hop://` links on web pages work when you click them, even links that name only a grid.

**For grid owners:** DreamGrid can share your grid's classified ads with the Outworldz search, so people on other grids can find them. This is new and is part of the next DreamGrid beta. It needs Outworldz search and publicity turned on. New and changed ads are sent within about 5 minutes while the grid is running, and the ads are withdrawn if you turn either one off.

### What changed from Firestorm

All changes are marked `<FS:Outworldz>` in the code.

- `indra/newview/llvowater.h`, `llvowater.cpp`: reads the wave settings and builds the water surface.
- `indra/newview/fswaterwaves.h` (new): the wave math, the same as the PhysX engine's. Its tests are in `indra/newview/tests/fswaterwaves_test.cpp`.
- `indra/newview/fswatermesh.h` (new): the water mesh, fine near the camera and coarse far away. Its tests are in `indra/newview/tests/fswatermesh_test.cpp`.
- `indra/newview/llviewerdisplay.cpp`, `llworld.h`: update that mesh as the camera moves.
- `indra/newview/lldrawpoolwater.cpp`: passes the wave settings to the water shader.
- `indra/newview/llviewerregion.cpp`: rebuilds the water when the wave settings arrive.
- `indra/newview/app_settings/shaders/class1/environment/waterV.glsl`: moves the water surface with the same wave formula the simulator uses.
- `indra/newview/llflexibleobject.h`, `llflexibleobject.cpp`: extra flexi detail, floor collision, and the cloth mode.
- `indra/newview/llflexicloth.h`, `llflexicloth.cpp` (new): a small Verlet cloth solver.
- `indra/llmath/llvolume.h`, `llvolume.cpp`: `LLVolume::regenDeformed()`, so the cloth can move the mesh points.
- `indra/newview/app_settings/settings.xml`: the `DSFlexi*` settings, and `DSWindSmoothing` / `DSWindTurbulence`.
- `indra/newview/llwind.h`, `llwind.cpp`: gusty wind. On a region whose SimulatorFeatures carry `OpenSimExtras.WindGusts` (OpenSim's GustyWind plugin), the wind blends from one update to the next and gets a 1-3 Hz flutter, so flexis, cloth and particles swell and quiver in each gust. Without `WindGusts` the wind is read exactly as before.
- `indra/newview/llviewerregion.cpp`: also reads `WindGusts` when the region's features arrive.
- `indra/newview/fsfloatersearch.h`, `fsfloatersearch.cpp`: search details, region map, Teleport and Map for results on other OpenSim grids.
- `indra/newview/fshypergriddestination.h` (new): reads the grid address from a search result. Its tests are in `indra/newview/tests/fshypergriddestination_test.cpp`.
- `indra/newview/fsworldmapmessage.h`, `fsworldmapmessage.cpp`: finds a region on another grid, and says so if it can't be reached.
- `indra/newview/lleventnotifier.h`, `lleventnotifier.cpp`, `llpaneleventinfo.cpp`: the same for events.
- `indra/newview/llviewermedia.cpp`, `indra/media_plugins/cef/media_plugin_cef.cpp`: clickable `hop://` links on web pages.
- `indra/newview/pipeline.cpp`: sun shadows no longer divide by zero when every shadow point lines up.

### Licence

Firestorm, and so this fork, is under the [GNU Lesser General Public License v2.1](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html) (LGPL).

- The full source for every installer published here is this repository, branch `Water`. Each release names the exact commit it was built from.
- You may use, change and pass on this build under the same licence. If you pass on a changed copy, you must offer its source code too.
- "Firestorm" is the name of the Phoenix Firestorm Project's viewer. This build uses the name only to say what it is based on. It is not made, checked or supported by the Firestorm team.
- Second Life's [Third Party Viewer Policy](https://secondlife.com/corporate/third-party-viewers) applies if you take this viewer to Second Life. The wave changes do nothing there.
- The Firestorm team asks that code used beyond personal use comes from an official release branch. This branch is based on Firestorm's development code (7.4.x), so treat it as a test build.

### Patch for viewer developers

The sea-wave code, without the boat wakes and the finer water that came later, is in one patch file: [`patches/outworldz-sea-waves.patch`](patches/outworldz-sea-waves.patch) (5 files, about 300 lines). It is made against Firestorm `master` at `41c40409d9` (7.2.5 preview) and was checked to apply cleanly to Firestorm `master` on 2026-11-11. It touches only the viewer's water code, so it should also port to other viewers based on the Second Life viewer.

**Apply it with git** (from the top of your Firestorm source tree):

```
curl -LO https://raw.githubusercontent.com/Outworldz/DreamStorm/Water/patches/outworldz-sea-waves.patch
git apply --check outworldz-sea-waves.patch
git apply --3way outworldz-sea-waves.patch
```

1. `--check` only tests it and changes nothing. No output means it fits.
2. `--3way` applies it. If your tree has moved on, git merges the changes and marks any real conflicts in the files for you to fix by hand.
3. Rebuild the viewer as usual. No new libraries, settings or build switches are needed.

**Without git:** `patch -p1 < outworldz-sea-waves.patch`

**Or pull the commits** instead of the file, which keeps the history:

```
git remote add outworldz https://github.com/Outworldz/DreamStorm.git
git fetch outworldz Water
git cherry-pick c52e7e69d6 493fdcab6d
```

**What the simulator must send.** The viewer draws waves only when the region's simulator features contain `OpenSimExtras.PhysXWaves`, a map with:

- `Height`: wave height in metres, crest to trough (0 = flat water).
- `Style`: 0 to 1, from long gentle swell to short steep chop.
- `Direction`: the direction the waves travel, in compass degrees (0 = north, 90 = east).

With no `PhysXWaves` (Second Life, other physics engines, or waves turned off) the patch changes nothing and the water draws exactly as before. The wave formula (a sum of 4 Gerstner waves in grid-wide metres, timed by the Unix clock) is in `LLWaterWaves` in `llvowater.cpp`. It must match the simulator's wave code (`PhysXWaves.cs` in the [Outworldz PhysX physics module for OpenSim](https://github.com/Outworldz/Opensimulator_Physx)) exactly, so boats float on the crests the viewer draws. If you change one, change both.

**The flexi patch.** The flexible-prim code is in its own patch, [`patches/outworldz-flexifix.patch`](patches/outworldz-flexifix.patch) (8 files, about 1,400 lines), made against this fork at `037f6fbb50` (DreamStorm 7.3.0.82944, Firestorm 7.3.0). It does not need the sea-wave patch. Apply it the same way (`git apply --check`, then `git apply --3way`). It adds two files, so add `llflexicloth.cpp` and `llflexicloth.h` to `indra/newview/CMakeLists.txt` if the patch's change there does not apply.

### Building it yourself

The steps are the same as for normal Firestorm, with three differences: clone this fork, use branch `Water`, and use the `ReleaseFS_open` configuration (open-source libraries only, no FMOD or KDU licence needed). Every platform needs [autobuild](https://github.com/secondlife/autobuild) and the build variables:

```
git clone -b Water https://github.com/Outworldz/DreamStorm.git
git clone https://github.com/FirestormViewer/fs-build-variables.git
export AUTOBUILD_VARIABLES_FILE=$PWD/fs-build-variables/variables
cd phoenix-firestorm
```

#### Windows

Follow the [Windows build instructions](doc/building_windows.md). Outworldz builds with Visual Studio 2026:

- autobuild 3.10.2 needs a local patch so that it knows Visual Studio 18 ("Visual Studio 18 2026", toolset v145); set `AUTOBUILD_VSVER=180`. With Visual Studio 2022 no patch is needed.
- Visual Studio's bundled CMake 4 needs `CMAKE_POLICY_VERSION_MINIMUM=3.5`.
- `mt.exe` from Windows SDK 10.0.28000 cannot find `midlrtmd.dll` (link error LNK1327); put the 10.0.26100 SDK `bin\x64` folder on PATH.
- Configure: `autobuild configure -A 64 -c ReleaseFS_open -- --chan DreamStorm -DLL_TESTS:BOOL=FALSE -DPACKAGE:BOOL=ON`
- Build: `autobuild build -A 64 -c ReleaseFS_open --no-configure`
- The installer (`*Setup.exe` in `build-vc*-64/newview/Release`) needs [NSIS](https://nsis.sourceforge.io). Signing runs only when `SIGNTOOL_PATH` is set, or when `DIGICERT_THUMBPRINT` (and `DIGICERTUTIL_PATH`) is set to sign with DigiCertUtil.

#### Outworldz builds: `perl Jenkins.pl`

`Jenkins.pl` at the top of the tree does the whole Windows build the Outworldz way (paths and the certificate thumbprint are at the top of the script). It asks **Beta** or **Release**, or takes `--beta` / `--release`:

Both need a clean tree on `Water`, because the build number must match the commit that is tagged.

- **Beta** builds, signs with the DigiCert USB token, copies the installer to `Outworldz_Installer/DreamStorm/Beta/` on the web server and prints its link. It pushes `Water`, tags `dreamstorm-<version>-beta` and makes a GitHub **pre-release** with the installer, then starts `water-build.yml` for the Mac and Linux files without waiting for it. The download page is not changed.
- **Release** builds and signs, pushes `Water`, tags `dreamstorm-<version>`, makes a normal GitHub release (marked Latest) with the installer, and starts `water-build.yml`, which adds the `.dmg` and `.tar.xz` to that release. When that is done it writes `DreamStorm/download_links.txt` (the download table, with links to the GitHub release), which `DreamStorm/Default.htm` includes with Apache SSI, plus the two update notice files (below), and commits them to the web server's local git (nothing else staged there is committed). Once the live page shows the new links, it deletes the old `.exe` in `Grid/DreamStorm`.
- **Update notice:** a Release asks for one line that says what it fixes (or takes `--fixes "text"`) and writes `DreamStorm/update_note.txt` and `DreamStorm/latest_version.txt`. At the login screen DreamStorm reads `latest_version.txt` (setting `DSUpdateVersionURL`) once per start. If its build number is higher, the splash area shows `DreamStorm/Update.htm` in place of the grid's page, with a Continue link back. A Beta changes none of this.
- `--publish <tag>` redoes only the web page step, for example after re-running a failed Mac/Linux build. `--dry-run` prints what would be done and changes nothing.
- Run `gh auth login` once before the first Release.

#### Linux

Follow the [Linux build instructions](doc/building_linux.md) (written for Ubuntu 22.04/24.04). In short:

```
sudo apt install libgl1-mesa-dev libglu1-mesa-dev libpulse-dev build-essential python3-pip git libssl-dev libxinerama-dev libxrandr-dev libfontconfig-dev libfreetype6-dev cmake
pip install autobuild llsd
autobuild configure -A 64 -c ReleaseFS_open -- --chan DreamStorm -DLL_TESTS:BOOL=FALSE --package
autobuild build -A 64 -c ReleaseFS_open --no-configure
```

- The first build takes about an hour and needs 16 GB of memory or more (add swap, or use fewer cores, if it runs out).
- The result is a `.tar.xz` in `build-linux-x86_64/newview`. Unpack it anywhere and run `./firestorm` from that folder. For a menu entry, run `etc/refresh_desktop_app_entry.sh` from that folder once.

#### macOS

Follow the [macOS build instructions](doc/building_macos.md). In short:

1. Install Xcode (open it once so it finishes setting up), then `brew install cmake` (or the CMake app from cmake.org).
2. `pip3 install autobuild llsd`
3. Configure and build:

```
autobuild configure -A 64 -c ReleaseFS_open -- --chan DreamStorm -DLL_TESTS:BOOL=FALSE --package
autobuild build -A 64 -c ReleaseFS_open --no-configure
```

- The result is a `.dmg` in `build-darwin-*/newview`.
- A self-built Mac viewer is not signed by Apple. The first time, right-click the app and choose **Open**, then **Open** again. If macOS still says it is damaged, run `xattr -dr com.apple.quarantine /Applications/Firestorm*.app` once in Terminal.
- The Mac and Linux builds have not been tested by Outworldz yet. Please report what you find on the [issues page](https://github.com/Outworldz/DreamStorm/issues).

---

This repository contains the official source code for the Firestorm viewer.

## Open Source

Firestorm is a third party viewer derived from the official [Second Life](https://github.com/secondlife/viewer) client. The client codebase has been open source since 2007 and is available under the LGPL license.

## Download

Pre-built versions of the viewer releases for Windows, Mac and Linux can be downloaded from the [official website](https://www.firestormviewer.org/choose-your-platform/).

## Build Instructions

Build instructions for each operating system can be found using the links below and in the official [wiki](https://wiki.firestormviewer.org).

- [Windows](doc/building_windows.md)
- [Mac](doc/building_macos.md)
- [Linux](doc/building_linux.md)

> [!NOTE]
> We do not provide support for compiling the viewer or issues resulting from using a self-compiled viewer. However, there is a self-compilers group within Second Life that can be joined to ask questions related to compiling the viewer: [Firestorm Self Compilers](https://tinyurl.com/firestorm-self-compilers)

## Contribute

Help make Firestorm better! You can get involved with improvements by filing bugs and suggesting enhancements via [JIRA](https://jira.firestormviewer.org) or [creating pull requests](CONTRIBUTING.md).

## Community Respect

This section is guided by the [TPV Policy](https://secondlife.com/corporate/third-party-viewers) and the [Second Life Code of Conduct](https://github.com/secondlife/viewer?tab=coc-ov-file).

Firestorm code is made available during ongoing development, with the **master** branch representing the current nightly build. Developers and self-compilers are encouraged to work on their own forks and contribute back via pull requests, as detailed in the [contributing guide](CONTRIBUTING.md).

If you intend to use our code for your own viewer beyond personal use, please only use code from official release branches (for example, `Firestorm_7.1.13`), rather than from pre-release/preview or nightly builds.
