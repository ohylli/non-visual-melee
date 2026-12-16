# 02 Pokémon Stadium's marks and its transformations

Status: ready-for-agent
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
