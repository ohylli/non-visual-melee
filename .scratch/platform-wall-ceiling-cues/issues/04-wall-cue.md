# 04 The wall cue

Status: ready-for-agent
Type: task
Blocked by: 01, 03

Spec: `.scratch/platform-wall-ceiling-cues/spec.md`, "What is beside you", "The wall cue", "The silences", "The sounds", "The settings rows" and "The previews". Read `docs/a11y/cues.md`, "The ledge warning", and `ledge_warning.hpp`: the mapping this cue copies.

## What to build

- **The driver**: from the snapshot's nearest wall each side and the cue's values, two pulsed voices, `wall left` and `wall right`, with the ledge warning's mapping: pan fully to the side at the range, towards the centre down to a pan floor at the wall; gain from a level floor at the range to full at the wall; both linear. The two voices alternate as the ledge warning's do. On the ground and in the air; silent while you hang on a ledge, and with the usual silences.
- **The range** handed to the snapshot is the cue's.
- **The sound**: a noise-based knock, clearly not the ledge warning's chord.
- **The cue**: registered with `add_cue` ("Wall cue") after the ceiling cue: switch on by default, volume, Preview, boost a tuning value; range, level floor, pan floor and pace tuning values.
- **The preview**: a wall nearing on the left, then on the right, as the ledge warning's.

## Done when

- Driver tests: a wall each side, both at once alternating, the pan and gain at the range, the middle and the wall, out of range, hanging on a ledge, in the air, the usual silences; the preview's moments.
- Drive scripts recorded here and joined to the `verify` skill:
  - Onett (9): from player 1's start on the awning the left wall cue sounds and nears with a Left press; a down press to the street keeps it, the wall now rising from the floor.
  - Princess Peach's Castle (4): at the tower's step the ledge warning is silent and the wall cue sounds.
  - Battlefield (31): a ledge hang leaves the wall cue silent, the gap warning sounding.
- The menu scripts read the new rows, their step counts updated.
- The build, unit tests and `python tools/check_style.py` pass; the `verify` skill's quick, menus and online levels with `MELEE_A11Y_CUES=1`.
- `docs/a11y/cues.md` gains "The wall cue"; `ACCESSIBILITY.md` and `CHANGELOG.md` say it; `CLAUDE.md`'s line for the feature names it and its play test, issue 08.
