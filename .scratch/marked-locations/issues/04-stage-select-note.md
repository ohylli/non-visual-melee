# 04 Stage select's "No marked locations."

Status: ready-for-agent
Type: task
Blocked by: 01

Spec: `.scratch/marked-locations/spec.md`, "Stage select". Read `sss_speech.cpp` and `sss_names.cpp` first.

## What to build

- **The note**: a hovered tile whose stage has no marked locations says "No marked locations." after the stage's name, before its description, read from issue 01's table through the tile's `A11yStage`. Locked tiles, Random's roll and the stage said when the rules skip the screen get none.

## Done when

- Unit tests in the stage select speech suite: a marked stage's tile unchanged, an unmarked one with the note in its place, a locked tile and the Random tile without it.
- The stage select drive scripts' expected lines updated.
- The build, unit tests and style check pass; the `verify` skill's menus level.
- `ACCESSIBILITY.md`'s stage select part mentions the note.
