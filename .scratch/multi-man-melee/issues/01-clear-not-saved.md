# 01 A 10-Man or 100-Man clear is not saved

Status: resolved (2026-12-07)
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

## Comments

### 2026-12-07, implementation (agent)

Both writes in `fn_80181E18` (`src/melee/gm/gm_181A.c`) now go to `lbl_80473594`, each with a `PORT:` comment: the cleared flag on the last row's KO, and the clear time, a switch on `lbl_80473594.x8` setting `lbl_80473594.x4` from `gm_GetFrameCount()` each tick. Its own commit, unmarked. The removed form wrote `lbl_80472ED8.x4`, the run's recycled-row count behind the KO counter, from the frame count on the proc's 34th and 35th ticks; the original never wrote it there.

- **The offsets test reaches `fn_80181E18`.** `tools/test_gamecube_offsets_records.c` stubs the functions the tick calls (game mode, match clock, falls and slot types) and runs one tick on a spawn list at its last row in every Multi-Man mode, with the last enemy down and with one standing: the cleared flag and, in 10-Man and 100-Man alone, the clock land in `lbl_80473594`, and `lbl_80472ED8` is untouched. It failed on the cleared flag before the fix. The test runs on Linux alone (the Linux CI); here it was run through a scratch copy of its script that links each case again with a trapping stub for every symbol the first link missed, PE's linker keeping the references `--gc-sections` drops on Linux. The `verify` skill says how. `scope` and `block` pass the same way.
- **The driven clear.** `tools/a11y/ten_man_clear.drive` (`run_level.py ten_man_clear`, `--card=`; not in the menus level): Stadium's Multi-Man Melee, Link, and two runs, each Up+B held 400 ms and pressed every 0.7 s until your position cue stops. Screenshots of a copy: after the first clear "HIGH SCORE 00:12 55", and "7 KOs" after a run in which Link was knocked out; the frozen timer under "Complete!" matches the panel to the hundredth; a slower second run (14.00 then 18.06) kept 00:14 00, a faster one (18.57 then 16.31) took 00:16 31. Every one of thirteen runs with the held press cleared, in 11 to 19 seconds; unheld presses cleared one in three, Link knocked off at about 90%.
- **For 02 and 03.** The script can tell a clear from a knockout only by screen today: each run ends at `cue your position stop`, and the return says `"10-Man Melee character select. Player 1, Link."`, then `"Ready to fight. Press Start."` queued. 02 adds the high score to that wait; 03 a wait for the result between the stop and the return. The end graphic on a clear reads "Complete!" (seen), the HUD's counter "× 0", and the frozen timer is the clear time, as the spec says.
- **The 100-Man challenger was not checked.** Three runs of 100-Man by the same presses: one ended in "Failure" at 46 KOs (1:43); two stalled near 48 KOs, Link spinning on the top platform with a single wireframe standing idle on a lower one, no damage on either side and no new enemy for minutes, until the presses ran out. The challenger rests on the same cleared flag as the 10-Man time, which the base port's fix for its issue 4 already showed brings Falco, so it is left to the play test (05).
- **Verification.** Quick level: the build with the "Rollback sections" line, `python tools/check_style.py` (the test file clang-formatted), unit tests 47 of 48 (`launcher_data` the known failure), the offsets test's three cases as above, a `title` bounded run, and `run_level.py ten_man_clear css_home_run home_run_result`, 3 of 3.
- **Left open.** Telling the base port is the maintainer's call (spec, "The fix"). The 100-Man stall may be the wireframes' AI failing to reach a platform; not looked into.
