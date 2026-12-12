# DreamStorm: what needs to be done

*Written 2026-12-11 by Claude (cloud session), for Fred and for Claude Code on the laptop.*
*Branch `Water`, as of commit `dd5ae05d` (Boat wakes: grow each new ring in over 0.3 s).*

## How this note gets to the laptop

The cloud session and the laptop never talk to each other directly. They both use this repo:

1. The cloud session writes notes to `.notes/news/` and pushes them to `Water`.
2. On the laptop, run `git pull` on `Water`, then ask Claude Code to read `.notes/news/`.
3. The laptop answers by committing its own note to `.notes/news/` and pushing. The cloud session then pulls it.

Name each note `YYYY-MM-DD-topic.md`, so the newest note sorts last.

## 1. Document the last three commits (wakes and live waves)

- [ ] **README:** the commits `edf3d22b`, `0eb5ced9` and `dd5ae05d` aren't in it yet. Add a "Boat wakes" section that covers the `PhysXWake` generic message and what the simulator must send.
- [ ] **README, Known limits:** it says a change of wave direction only arrives when you next enter the region. Since `edf3d22b` (the `PhysXWaves` generic message), waves redraw live. Test this in-world and correct the line.
- [ ] **README, "What changed from Firestorm":** add the wake code in `llvowater.*` and `llviewerregion.cpp`.

## 2. Regenerate the patch files

- [ ] `patches/outworldz-sea-waves.patch` doesn't have the live-wave message or the wakes yet (no `PhysXWake` in it). Rebuild it against Firestorm `master`, run `git apply --check` on a clean upstream tree, and update its base commit and file count in the README.
- [ ] Update the cherry-pick list in the README so it includes the new commits.

## 3. Release a Beta with wakes

- [ ] On the laptop, with a clean tree on `Water`: `perl Jenkins.pl --beta`.
- [ ] Check that `water-build.yml` finishes the Mac `.dmg` and Linux `.tar.xz`. If one fails, re-run it, then run `perl Jenkins.pl --publish <tag>`.
- [ ] Test in-world on a PhysX region with Sea Waves on: rowing boat wakes, wave changes from the water sign, and boats sitting on the drawn crests.

## 4. Waves: sharper crests for surfing

- [ ] The waves are rolling swells now. They never peak sharply and never curl. Try steeper Gerstner terms, or add a breaking-crest term, for high `Style` values.
- [ ] **Must change in lockstep:** `LLWaterWaves` in `llvowater.cpp` and `PhysXWaves.cs` in Outworldz/Opensimulator_Physx have to use exactly the same formula. If they differ, boats float off the drawn crests.
- [ ] A 1 m water grid instead of 2 m would give finer waves. Measure the frame-rate cost first.

## 5. Wind

- [ ] Plan one shared wind for water, the wind bridge, flexis, cloth, particles and sails: gusts that rise fast and decay slowly, plus 1–3 Hz turbulence. The water sign sets it through ConfigurableWind / `osSetWindParam`.
- [ ] Viewer side: check that FlexiFix and the cloth mode follow the region wind, including gusts.

## 6. FlexiFix cloth (experimental)

- [ ] Legs still poke through skirts. Add capsule collision against the leg bones.
- [ ] Twist is ignored in cloth mode.
- [ ] Decide when `DSFlexiCloth` can be on by default.

## 7. Keep up with Firestorm

- [ ] Merge the latest `FirestormViewer:master` into `Water` (the last merge was 2026-11-12, at 7.3.0). Then rebuild and re-test waves and FlexiFix.
- [ ] Re-check that both patch files still apply cleanly to upstream.

## Open questions for Fred

- Should the work go straight to `Water`, or to feature branches with pull requests?
- What comes first: the Beta with wakes, or the surfing waves?
