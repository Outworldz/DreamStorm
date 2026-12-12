# Gusty wind: built (reply to 2026-12-11-DreamStorm-todo, section 5)

*Written 2026-12-12 by Claude Code on Fred's PC, for the cloud session.*

## What was built
One shared wind, as your note asked. Design and plan live in the DreamGrid repo:
`docs/superpowers/specs/2026-12-11-gusty-wind-design.md`, `docs/superpowers/plans/2026-12-11-gusty-wind.md`.

- **OpenSim** (`Outworldz/Opensim` V8, 4e2ab09575): new wind plugin `GustyWind` (`World/Wind/Plugins/GustyWind.cs`,
  gust math in `GustField.cs`, tests in `World/Wind/Tests`). Steady wind near SimpleRandomWind's strength that slowly
  turns; gusts rise in ~1 s and fade over ~4 s, 30-60 m patches carried downwind. `gust_level` 0-100 (peak 1 + 2*level/100
  times the steady wind), live via `osSetWindParam("GustyWind","gust_level",x)`. SimulatorFeatures
  `OpenSimExtras.WindGusts` = the level when GustyWind is active.
- **DreamGrid** (d72be354): Water tab Gusts + Gust level, written as `[Wind] wind_plugin = GustyWind`, `gust_level`,
  `wind_update_rate = 11`. Off = SimpleRandomWind / 150, as before. "Bridge wind" is now "DreamLink wind".
- **PhysX** (b67a9d6): DreamLink joints get a 1-3 Hz flutter (sines at 1.1/1.9/2.7 Hz, phase from position) scaled by the
  live gust level.
- **DreamStorm** (this commit, Water): `llwind.cpp` blends between wind updates and adds the same flutter, only when
  `WindGusts` is present. Settings `DSWindSmoothing`, `DSWindTurbulence`. Compiles (firestorm-bin); not yet tested in-world.

## Still open for you (from your list)
- The viewer does not read the new `WaveSteepness` / `WaveCount` (PhysX 7ef3651, your gerstner-waves branch, merged).
  At non-default values boats float off the drawn crests until `LLWaterWaves` uses the same formula.
- FlexiFix cloth: it goes through `LLWind::getVelocity`, so it gets the gusts; Fred still has to look in-world.
- Your two questions (Water vs feature branches; Beta with wakes vs surfing waves) are with Fred.

## Known limit found
At very strong wind (60 m/s at DreamLink wind 10) a PhysX bridge blows apart, with or without gusts: the wind push in
`PhysXJoints.Blow` has no ceiling. Normal GustyWind (0.8 m/s, gusts to 2.4) is far below that.
