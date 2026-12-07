# 03 The run's result

Status: ready-for-agent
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
