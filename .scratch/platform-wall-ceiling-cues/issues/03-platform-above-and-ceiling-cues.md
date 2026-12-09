# 03 The platform-above cue and the ceiling cue

Status: ready-for-agent
Type: task
Blocked by: 01, 02

Spec: `.scratch/platform-wall-ceiling-cues/spec.md`, "What is above you", "The platform-above cue and the ceiling cue", "The silences", "The sounds", "The settings rows" and "The previews". Built together because one decision, the nearest thing above, picks which of the two sounds. Read issue 01's comments for what the snapshot gives, and issue 02's driver.

## What to build

- **One driver for both**, a pure function from the snapshot's nearest thing above and the cues' values to two pulsed voices' targets, at most one sounding: the platform-above cue for a floor above (platform flag or not), the ceiling cue for a ceiling, each within its own range. Gain from its level floor at its range to full at no rise, linear; centred; a fixed pace each.
- **The hold**: something above no longer found keeps its cue sounding at its last level for a few ticks (a tuning value); found again within the hold, it takes over at once; the other cue taking over ends the hold. The gap warning's hold is the model.
- **The search height** handed to the snapshot is the larger of the two ranges.
- **The sounds**: the platform-above cue the higher of the platform family (issue 02's sound), the ceiling cue a duller, muffled thud, both clear of the existing cues.
- **The cues**: registered with `add_cue` ("Platform-above cue", "Ceiling cue") after the platform cue: switch on by default, volume, Preview, boost a tuning value; ranges, level floors, paces and the hold tuning values.
- **The previews**: a few pulses rising from the level floor to full.

## Done when

- Driver tests: a platform above, a bare floor above, a ceiling above, a ceiling nearer than a platform and the other way round, each out of range, the gain at its ends and middle, the hold (kept, ended by a find, ended by the other cue), sounding in the air and on the ground, the usual silences; the previews' moments.
- Drive scripts recorded here and joined to the `verify` skill:
  - Battlefield (31): standing under the top platform the platform-above cue sounds; a drop through a side platform starts it at once and it fades as you fall.
  - Yoshi's Island (16): at player 1's start the ceiling cue sounds; a jump (no attack upward, which switches the turn blocks off) raises its gain.
  - Kongo Jungle (5): on a tree's lower tier, the upper tier above.
- The menu scripts read the new rows, their step counts updated.
- The build, unit tests and `python tools/check_style.py` pass; the `verify` skill's quick and menus levels with `MELEE_A11Y_CUES=1`.
- `docs/a11y/cues.md` gains a section for the two; `ACCESSIBILITY.md` and `CHANGELOG.md` say them; `CLAUDE.md`'s line for the feature names them and their play tests, issues 06 and 07.
