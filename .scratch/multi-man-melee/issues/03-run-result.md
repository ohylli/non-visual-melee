# 03 The run's result

Status: resolved (2026-12-07)
Type: task
Blocked by: 01

Spec: `.scratch/multi-man-melee/spec.md`, "The run's end" and "The run's result". Read `src/pc/a11y/home_run_speech.cpp` first: the nearest reader, polled from the match tick.

## Machinery

- **The snapshot** in `game_access.c`: the game mode, the run's KOs (`gm_80181A24`), cleared (`gm_80181A14`), the clear time (`gm_80181A34`), and whether the match has ended with its end graphic up (the scene controller's state, `gmVs_GetSceneController()`). No accessor in a decomp file should be needed; if one is, it is one line marked `a11y`.
- **The reader** (new, for example `multi_man_speech.cpp`, which issue 04 shares), polled from `pc_a11y_match_tick` while the mode is one of the six and started afresh by `pc_a11y_scene_entered`. Once per run, as the match ends: the clear time ("00:41.23", `event_record_words`) for a 10-Man or 100-Man clear, else the KOs ("3 KOs"), on the screen reader, interrupting. Shape it so Target Test can add its own result later.
- **Character select's opening waits**: when the run's result is the last thing said, the opening is queued instead of interrupting it, as Ready to fight waits behind the opening (`m_opening_last`, `css_speech.cpp`).
- **New record**: the fork adds nothing; the play test (05) confirms the announcer says it. If the positional sound effects' log of the game's sound starts shows sound 0x9C40 in a driven run, note here whether it came only on a new record.

## Done when

- The spec's "The run's result" is said, and unit tests pass: a clear, a failure, each KO mode, a retry saying nothing, said once per run, nothing outside the six modes, the opening queued behind the result.
- Drive scripts on `drive.py --card` log: a 10-Man run ended by walking off the stage ("0 KOs" then the opening, queued); an Endless run likewise; a 10-Man clear with Link's up special (issue 01's script) saying its time. They join the `verify` skill's menus level, or a level the skill finds better.
- The build, unit tests and `python tools/check_style.py` pass. `docs/a11y/gameplay-state.md` has its "Multi-Man Melee" section. `ACCESSIBILITY.md`, `CHANGELOG.md` and `CLAUDE.md`'s status line are updated, the status line naming issue 05 as the waiting play test.

## Comments

### 2026-12-07, implementation (agent)

The reader is `StadiumRunSpeech` (`src/pc/a11y/stadium_run_speech.cpp`), polled from `pc_a11y_match_tick` and started afresh by `pc_a11y_scene_entered`, on the snapshot `A11yStadiumRun` (`a11y_game_stadium_run`, `game_access.c`). No hook and no decomp line: everything is read from `gm_80181A14`, `gm_80181A24`, `gm_80181A34` and the scene state.

- **The snapshot** holds the run's whole state for issue 04: the mode (`A11yStadiumMode`, none outside the six modes' matches, character select being the same game mode, so a fighter on the live list marks the match), the pause word (which the end's freeze sets too), the end (`gmVs_GetSceneState()->unk_0`, set on the tick `ifStatus_802F7034` shows the end graphic), the KOs, cleared and the clear time in frames. Named for the Stadium so Target Test can add a mode and its own result words in `StadiumRunSpeech::result`.
- **The words**: a 10-Man or 100-Man clear says `record_time_words(clear_frames)` ("00:12.50."), everything else the KOs through `kos_words` ("0 KOs."), the panel's "%d KOs" form now shared with character select from `css_names.hpp`. On the screen reader, interrupting, once a run, whatever the switches say.
- **The opening waits**: `Speech` now counts its announcements (`announcements()`); the reader keeps the count after its result, so `result_last()` holds until anything else is said, across the scene change. `announce_scene` (`hooks.cpp`) then calls `CssReader::opening_waits()`, and `CssSpeech` queues its next opening, once. Ready to fight already waited behind the opening.
- **Seen in driven runs**: the result comes on the tick your position cue stops (a clear) or a few milliseconds after it (a walk-off), so the scripts wait for the result itself, not for the stop. A clear's result matched the high score the return then said to the hundredth ("00:20.95" and "00:20.95"; a second, faster run "00:14.11" became the high score). Character select's opening came about 1.9 seconds after the result, queued.
- **Fox stays chosen across modes**: once Fox is chosen in 10-Man, Endless's character select opens with Fox. So `css_multi_man.drive` runs Endless first (keeping issue 02's "no character" opening) and then goes back Left to 10-Man for its walk-off run.
- **New record and sound 0x9C40**: no log line shows the sound's id (the positional sound effects log fighter sounds by track), so a driven run cannot tell; left to the play test (05).
- **Tests**: `test_stadium_run_speech.cpp` (a clear, the hours form, a failure, each KO mode cleared or not, nothing before the end, a retry saying nothing, once a run, nothing outside the six modes, the result staying last until anything else) and `the_opening_waits_behind_a_runs_result` in `test_css_speech.cpp`.
- **Drive scripts**: `css_multi_man.drive` logs an Endless walk-off ("0 KOs." then the opening queued with both rows) and a 10-Man walk-off ("0 KOs." then the opening queued); `ten_man_clear.drive` waits for each clear's time and checks the first against the return's high score (a named group). `ten_man_clear` joins the menus level. In the first whole menus level Link was knocked out at 8 KOs (the reader said "8 KOs.", the high score then "8 KOs"), and the script went on pressing for 300 presses; its presses now stop at either result and an `absent` step fails a knockout at once, a flake the `verify` skill records. It passed on the rerun.
- **Verification**: menus level plus the match announcements' set, 50 of 54 at first: `ten_man_clear` as above, and `launcher_update`, `launcher_up_to_date` and `home_run_no_distance` timing out under the load, none touched by this change; all four passed on a rerun with `css_multi_man`. The build with the "Rollback sections" line, `python tools/check_style.py`, the unit tests 49 of 49 (`launcher_data`, the known failure, failed on one of two runs), and a muted `title` bounded run.
- **Docs**: `docs/a11y/gameplay-state.md`, "Multi-Man Melee"; `CONTEXT.md`, "Run" and "Run's result"; `ACCESSIBILITY.md`, `CHANGELOG.md`, the `verify` skill and `CLAUDE.md`'s status line.
- **Left open**: the play test (05): whether "00:41.23." and "3 KOs." read well by ear, whether the announcer says "New record" in every mode, and the 3-Minute and 15-Minute time-ups, which no script reaches (the unit tests cover their words).

