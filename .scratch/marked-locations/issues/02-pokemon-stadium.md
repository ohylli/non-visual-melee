# 02 Pokémon Stadium's marks and its transformations

Status: resolved (2026-12-16)
Type: task
Blocked by: 01

Spec: `.scratch/marked-locations/spec.md`, "Pokémon Stadium, neutral form" and "A fighter's location" (its transformed rule). Read `docs/a11y/gameplay-state.md`, "Stages that move", for the form and phase.

## What to build

- **The marks**: main (lines 51, 52, 34, 53, 54), left (35), right (36).
- **The transformed rule**: the snapshot gains Pokémon Stadium's form and phase (part 2's `u.stadium.xDE` and `xDC`, found by walking the ground GObj list as `slp.c` does), and the announcer forgets every location and stays silent from the moment the neutral layout starts to sink until it has fully risen again, then says each standing fighter's location at once. Settle the bounding form and phase values from a live run: the spec's timeline has the platforms sinking before line 34 does, so the silence may need to begin before phase 4.

## Done when

- Unit tests: the marks; silence and forgetting across a transformation; the burst of locations once neutral stands again; Hazardless (no transformation) behaves as Battlefield.
- A drive script on Pokémon Stadium (3) with transformations on and `cpu4`, long enough for one transformation and its return (about two minutes), shows locations before, none during, and the burst after; a short run with `MELEE_FROZEN_STADIUM=1` shows locations only. The long run is left out of the quick level if it is too slow for it.
- `STAGES.md` gains Pokémon Stadium's section, saying the transformed forms are not marked; `ACCESSIBILITY.md`'s list of marked stages gains it; the `CHANGELOG.md` line of issue 01 names it, if unreleased.
- The build, unit tests and style check pass; the `verify` skill's quick level.

## Comments

### 2026-12-16, implementation (agent)

Implemented: Pokémon Stadium's marks and the transformations' silence.

- **The marks** (`marked_locations.cpp`): main 51, 52, 34, 53, 54; left 35; right 36; an entry in `kStages` after Battlefield.
- **The snapshot** (`game_access.h`): `A11yMatchHud.stadium_form` and `stadium_phase`, part 2's `u.stadium.xDE` and `xDC`, found by walking the ground GObj list as `slp.c` does (`match_stadium` in `game_access.c`); both -1 on any other stage.
- **The bounds, settled live** (a debug match with four CPUs, temporary logging of the form, the phase and the neutral lines' heights, a transformation to rock and back): phases 1 to 3 (about 5 s) leave the old layout untouched, the form already naming the coming one; phase 4 (about 3 s) sinks it, leaving neutral the platforms first, from 25 to about 1, while line 34 stays at 0, which is the spec's "platforms sinking before line 34"; so the silence begins at phase 4, not before. Phase 5 (about 2 s) sinks the old layout under the floor while the new one rises: leaving neutral, joint 4 goes off at its end; returning, joint 4 comes on at its start, line 34 is level a little past halfway and the platforms reach 25 at its end. Phase 6, one tick, has the new layout whole. Rock lasted about 23 s. So the marks stand at phase 0 or 6 with form 5, at phases 1 to 3 with any other form, and never at 4 or 5: `marks_stand(ground, form, phase)` in `marked_locations.cpp`, true on every other stage. Recorded in the primer's "Stages that move".
- **The announcer** (`MatchAnnouncer::locations`): while the marks do not stand, everyone's location is forgotten and nothing is said; `location_at` gives none then too, so a follow meanwhile (a GAME! a rollback takes back, a panel coming back) starts from none. Once neutral stands again everyone on a marked floor differs from none and is said at once, in slot order, one line each in the voice's queue. The announcer logs `[a11y] locations silent: the stage transforms` and `[a11y] locations again: the stage stands neutral` at the two edges, the drive scripts' only sign of the transformation.
- **Tests.** `test_marked_locations.cpp`: Stadium by ground and tile, its lines (the transformed forms' and the walls' unmarked), and `marks_stand` through a transformation and its return. `test_match_announcer.cpp`: `stadium_hazardless` (starting locations, a landing on each, the main floor's joins, ten seconds of neutral with nothing said) and `stadium_a_transformation` (the marks standing through loading and preview, silence and forgetting through phases 4, 5, 6, rock waiting and the return, the end pieces and a rock floor included, a rollback's restart meanwhile, the two log lines, then the burst with the main floor said again).
- **Drive scripts**: `match_locations_stadium.drive` (four CPUs, transformations on, about two minutes: locations before, the two log lines, none between, which `run_level.py` checks with a `BETWEEN` entry, and the burst after) and `match_locations_stadium_frozen.drive` (Link and an idle Mario with `MELEE_FROZEN_STADIUM=1`, about 15 s: "left" and "right" at GO, "main" on a drop, "left" on a jump straight up, exact counts, and the "locations silent" line absent). The long one is left out of the quick level's set; the `verify` skill says when to add it.
- **Verification**: build; style check; unit tests 52 of 53, `launcher_data` the known sandbox failure; the quick level's match announcements' set with both new scripts, 11 of 11; a bounded `vs` run with `cpu4` on Pokémon Stadium.
- **Docs**: `STAGES.md`'s Pokémon Stadium section (the transformations, the silence, Training and Hazardless stages keeping it neutral); `ACCESSIBILITY.md`'s list; `CHANGELOG.md`'s line from issue 01; the primer's line table under "Sizes measured", the measured timeline under "Stages that move", the silence under "Marked locations"; `CLAUDE.md`'s status line; the `verify` skill.
- **A finding: the burst is long with four players.** On the return, four CPUs standing gave four lines at once in the opponents' voice, each a separate subject, so all four play in turn. As specified; issue 05's play test can say whether it is too much.
- **Left open**: none of this issue's. Open question 1 (disc versions) applies here too.
