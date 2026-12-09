# 02 The platform cue

Status: ready-for-agent
Type: task
Blocked by: 01

Spec: `.scratch/platform-wall-ceiling-cues/spec.md`, "The platform cue", "The silences", "The sounds", "The settings rows" and "The previews". Read `docs/a11y/cues.md` ("Drivers", "The gap warning", "Preview") and `gap_warning.hpp` first: the nearest driver.

## What to build

- **The driver**: a pure function from the snapshot and the cue's values to a pulsed voice's targets, or none: on the ground in play with the floor under your feet flagged as a platform. Centred, at a fixed pace and level.
- **The sound**: the soft, woody placeholder the spec describes, made in `cue_sounds.cpp`, the lower of the platform family (issue 03 adds the higher), in a register clear of the existing cues.
- **The cue**: registered with `add_cue` ("Platform cue") after the ledge warning's rows: switch on by default, volume, Preview, boost a tuning value; its pace and level tuning values. Description in a player's words: it sounds while you stand on a platform you can drop through with a down press.
- **The preview**: a few pulses at its pace and level.

## Done when

- Driver tests with hand-written snapshots: on a platform, on solid floor, in the air, dropping through, and the usual silences (paused, before GO, out, outside a match); the preview's moments.
- A drive script on Battlefield (31), from `match_ledge_battlefield.drive`'s moves: a jump onto a side platform starts the cue, a down press stops it as you drop through, and landing on the main floor leaves it silent. It joins the `verify` skill's level for match cues, with its expected lines.
- The menu scripts read the new rows, their step counts updated.
- The build, unit tests and `python tools/check_style.py` pass; the `verify` skill's quick and menus levels with `MELEE_A11Y_CUES=1`.
- `docs/a11y/cues.md` gains "The platform cue"; `ACCESSIBILITY.md` and `CHANGELOG.md` (under `## Unreleased`, `### New`) say it; `CLAUDE.md`'s status list gains the feature's line, naming its play test, issue 05.
