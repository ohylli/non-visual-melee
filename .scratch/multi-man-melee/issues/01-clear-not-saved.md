# 01 A 10-Man or 100-Man clear is not saved

Status: ready-for-agent
Type: task

Spec: `.scratch/multi-man-melee/spec.md`, "The bug (issue 01)" and "The fix". A base port bug, fixed in the fork for every player.

## Machinery

- In `fn_80181E18` (`src/melee/gm/gm_181A.c`), two writes that go through `lbl_80472ED8`'s GameCube layout write `lbl_80473594` directly, each with a `PORT:` comment like `gm_80182554`'s:
  - the cleared flag on the last enemy's KO: `data->record[0].x0 = 1` becomes `lbl_80473594.x0 = 1`, as the base port's own fix for its issue 4 had it (`e56c28c8`);
  - the clear time: the `switch (data->x8)` that sets `data->x4 = gm_GetFrameCount()` becomes a switch on `lbl_80473594.x8` (the mode, 0x21 or 0x22) setting `lbl_80473594.x4`, as doldecomp's current `fn_80181E18` has it (`record[0].x8`, `record[0].x4`).
- If the base port's offsets test (`tools/test_gamecube_offsets_records.c`, run by `tools/test_gamecube_offsets.py`) can reach `fn_80181E18` without the rest of the game, extend it; otherwise the driven run below is the check.
- Its own commit on `dev`, unmarked (CLAUDE.md, "A fix that helps every player is not footprint").

## Done when

- A driven 10-Man Melee clear on `drive.py --card` (a fresh card) returns to character select with Link's row showing a time, not "10 KOs", and a second clear keeps the faster time. The maintainer's tip: Link spamming his up special (Up+B) clears 10-Man. With Accessibility off the time is checked by screenshot; once issue 02 lands, its script reads it.
- `cmake --build build` passes with the "Rollback sections" line, as do the unit tests, `python tools/check_style.py` and the offsets test.
- `CHANGELOG.md` has a line under `## Unreleased`, `### Fixed`: a 10-Man or 100-Man clear is saved with its time again, and clearing 100-Man brings its challenger.
- A comment here says whether the 100-Man clear's challenger was checked, or why not (100 KOs by script may be too long).
