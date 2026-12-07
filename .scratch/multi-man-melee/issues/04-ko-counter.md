# 04 The KO counter during a run

Status: resolved (2026-12-07)
Type: task
Blocked by: 03

Spec: `.scratch/multi-man-melee/spec.md`, "The KO counter". Read `src/pc/a11y/match_announcer.cpp` and `match_announcement_settings.cpp` first: Your stocks is the nearest announcement.

## Machinery

- **The value** from issue 03's snapshot: the KOs, and the mode, which says whether the HUD counts down (10-Man and 100-Man: 10 or 100 less the KOs) or up.
- **The announcement** on the screen reader, interrupting, at each change: "9 left" in 10-Man and 100-Man, "12 KOs" in the others; a quick run of changes said once at the settled value, as the match announcements settle damage; silent while paused and once the run has ended (issue 03 says the last count).
- **The switch**: "KO counter", a setting row in Match announcement settings beside Your stocks, on by default, under the Match announcements master switch as the other rows are.
- Built into issue 03's reader or beside the match announcer, whichever keeps the run's state in one place.

## Done when

- The spec's "The KO counter" is said, with unit tests: counting down and up, a quick run settled, paused, after the end, the switch and the master switch off.
- A drive script logs the counter in 10-Man after a KO (Link's up special) and "the switch off" by `set`. It joins the `verify` skill's set with the match announcements' scripts.
- The build, unit tests and `python tools/check_style.py` pass. `ACCESSIBILITY.md` (the setting) and `CHANGELOG.md` say it.

## Comments

### 2026-12-07, implementation (agent)

The counter is in `StadiumRunSpeech` (`src/pc/a11y/stadium_run_speech.cpp`), beside the run's result, so the run's state stays in one place: `tick()` takes the `MatchAnnouncementValues` and the time, as `HomeRunSpeech` does. No new hook and no snapshot change: the KOs `gm_80181A24` gives are the count `fn_80181E18` hands the HUD's counter, written on the same tick.

- **The words**: "9 left" in 10-Man and 100-Man (10 or 100 less the KOs), else `kos_words` ("12 KOs", "1 KOs" as the panel draws it), no full stop, like the stock lines; on the screen reader, interrupting. `StadiumRunSpeech::counter(mode, kos)`.
- **Settling**: a count is said once it has held still for the match announcements' settle time (the tuning value `match_announcements.damage_settle`, shared rather than a second tuning value), whenever it differs from the last said. Paused, a settled count waits and is said on the first tick after the unpause.
- **The end**: nothing more once the end graphic is up, and a count still settling is dropped. `cleared` also stops it: the last wireframe's KO in 10-Man or 100-Man sets it on that tick, which may come before the end graphic, so "0 left" is never said; the result says the count. In driven clears the last line was "1 left" (once 3.6 s before the clear's time, so the last KO and the end came within the settle time or with cleared set), never "0 left", and nothing after the result.
- **Each run starts at no KOs**, not from the first count read, so a count left from the last run for a tick before the proc writes it is never said (the getter's value is reset by `gm_80182554` as the match is set up, but the reader does not lean on the order).
- **The switch**: "KO counter" (`match_announcements.ko_counter`, on), a row of Match announcement settings after Opponents' stocks rather than between the two stocks rows, which stay a pair. Under the Match announcements switch; off, every count is taken as said, so turned on mid-run only a later change is said. The result is said whatever the switches say, as before. The submenu's own description ("damage, stocks, teammates, the time left and items") was left as it was.
- **Tests**: `test_stadium_run_speech.cpp`: counting down (10-Man, 100-Man) and up (the four KO modes), the words, a quick run said once settled, paused, the end dropping a settling count (the KO on the end's tick, cleared a few ticks before the end graphic, an Endless knockout), the switch off with a drop mid-settle, the master switch off, and each run starting afresh past a stale count. `nothing_before_the_end` now expects the counter's line. `test_match_announcer.cpp` checks the row's place, label and default; `test_rmlui_page.hpp`'s submenu rows gained it.
- **Drive scripts**: `tools/a11y/ten_man_ko_counter.drive` (`--card=`): Link's held up special until the first counter line ("9 left" seen), `set match_announcements.ko_counter off`, the presses on to the clear with no counter line (`absent`), and the return's opening. It joins the match announcements' set in the `verify` skill. `run_level.py` fails it, `ten_man_clear` and `css_multi_man` on a counter line between a run's result and the next character select opening (`no_count_after_result`). The Accessibility category's scripts (`launcher_a11y`, `port_menu_a11y`, `port_menu_voices`) walk the new row.
- **Verification**: menus level plus the match announcements' set (with `match_items match_items_vs` and `ten_man_ko_counter`), `MELEE_A11Y_CUES=1`: 55 of 58 at first; `ten_man_clear` (Link knocked out at 7 KOs, the counter having said "9 left" to "3 left", then "7 KOs."), `home_run_no_distance` (no opening movie) and `launcher_up_to_date` failed as the known flakes under load and passed on an unchanged rerun. The build with the "Rollback sections" line, `python tools/check_style.py`, unit tests 48 of 49 (`launcher_data`, the known failure; it passed on the first of two runs), and a muted `title` bounded run.
- **Docs**: `ACCESSIBILITY.md` (the counter and its switch; Multi-Man's counter off the not-yet-accessible list), `CHANGELOG.md`, `CLAUDE.md`'s Multi-Man and Accessibility settings lines, `CONTEXT.md` ("KO counter"), `docs/a11y/gameplay-state.md` ("The KO counter", "How the fork reads it") and the `verify` skill.
- **Left open** for the play test (05): whether "9 left" and "12 KOs" read well by ear, whether the settle time suits 100-Man's waves (a steady stream of KOs, each within the settle time of the last, says nothing until it pauses), and whether the counter should be on the screen reader or a voice.
