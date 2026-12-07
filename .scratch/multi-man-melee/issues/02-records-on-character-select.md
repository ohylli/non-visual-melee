# 02 Records on character select

Status: resolved (2026-12-07)
Type: task
Blocked by: 01

Spec: `.scratch/multi-man-melee/spec.md`, "The record panel" and "Records on character select". Read `.scratch/home-run-contest/issues/01-high-scores.md` first: it built the panel's reading with this issue in mind.

## Machinery

- **The rows' shape.** `A11yCssRecord` (`game_access.h`) carries a distance today. Reshape it so a row holds a distance, a count or a time in frames, with the unit only where a distance needs it (the Home-Run Contest's review, `.scratch/home-run-contest/issues/05-stadium-records.md`, comments).
- **The snapshot.** `css_records` (`game_access.c`) gains the six Multi-Man match types, mirroring `mnCharSel_8025C020`'s cases: `gm_8016365C` / `gm_80163690` / `gm_801636D8` / `gm_80163838` for 10-Man, their 100-Man twins (`gm_801639C0` and after), `gm_Get3MinMultimanHighscore` and its total, and the 15-Minute, Endless and Cruel getters.
- **The words** in `css_speech.cpp`: a panel kind per pair of labels; a count said "10 KOs"; a time in `event_record_words`' form, which grows the hours form and the cap the record panel draws (`drawTimeText`).
- **The 10-Man and 100-Man total row's label**: seen on a save where every character has cleared, by a new `make_save.py` edit, or read from the panel's model if a save is out of reach. Until then the row is left out.
- **`CONTEXT.md`**: a "Record panel" entry, since the panel now holds more than high scores.

## Done when

- The spec's "Records on character select" is said, with unit tests in `test_css_speech.cpp`: each mode's rows, a 10-Man character not cleared and cleared, the total present and blank, the hours form.
- A drive script on `drive.py --card` logs the 10-Man opening and a portrait with "High score 0 KOs", and an Endless opening with both rows; with issue 01 landed, a cleared 10-Man run's return logs the time. It joins the `verify` skill's menus level.
- The build, unit tests and `python tools/check_style.py` pass. `docs/a11y/native-menus.md` describes the Multi-Man rows. `ACCESSIBILITY.md` and `CHANGELOG.md` say it.

## Comments

### 2026-12-07, implementation (agent)

Implemented in `css_speech.cpp` from the existing `pc_a11y_css_frame` hook, the rows in `css_records` (`game_access.c`), the words of a time in the new `src/pc/a11y/time_words.hpp`. No new hook and no footprint.

- **The total row's label is TOTAL HIGH SCORE**, seen on a save from the new `make_save.py multiman` edit (10-Man and 100-Man cleared with every character, each time naming its character: 10-Man 00:NN 45 with NN 10 more than the character's place in `SelectableCharacterKind`, totalling 09:21 25; 100-Man 03:NN 45, totalling 1:20:11 25). So every Multi-Man panel and the Home-Run Contest's share one pair of labels and one panel kind, renamed `A11Y_CSS_HIGH_SCORE_PANEL`; Target Test adds a second if its labels differ. Screenshots of 100-Man on that save show "1:20:11 25" under TOTAL HIGH SCORE, the hours form as `drawTimeText` draws it.
- **The rows' shape.** `A11yCssRecord` is a kind (blank, distance, KOs, time in frames) and one `uint32_t` value; the distance's unit moved to the panel (`A11yCssRecordPanel.unit`), one answer for the screen.
- **The snapshot.** `css_character_record` and `css_total_record` mirror `mnCharSel_8025C020`'s cases: 10-Man and 100-Man ask `gm_8016365C` / `gm_801639C0` whether the character has not cleared, then the KOs (`gm_80163690`, `gm_801639F4`) or the frames from the save word itself (`gmMainLib_8015D6A4`, `gmMainLib_8015D6F8`), since `gm_801636D8` gives only the split digits; the total asks `gm_80163838` / `gm_80163B9C` whether every character has cleared and adds the frames as they do. The KO modes read their getters and totals.
- **Times.** `record_time_words(frames)` in `time_words.hpp`: "00:41.23", from an hour "1:02:03.45", from 100 hours "99:59:59.99", the hours kept in a byte as the game keeps them. `event_record_words` was not grown with hours: Event Match's list draws the minutes' last two digits, which wrap at 60 (`mnEvent_8024D5B0`), so it keeps its form and now shares `time_two_digits` and `time_hundredths` from the same header. Issue 03 says a clear time with `record_time_words`, which needs nothing from the menu code.
- **KOs** are said "0 KOs", "1 KOs", as drawn, in Japanese too, where the panel draws its own word.
- **Found: the Home-Run Contest's ten `css_speech` tests never ran.** `6ae9ce6a` added them without calls in `main()`. They are called now and pass, the metres one adjusted to the panel's unit.
- **Tests.** In `test_css_speech.cpp`, on `record_panel_screen()` and `ten_man_screen()` of `test_css_screen.hpp`: the time words (the hundredths, under and over an hour, the cap); 10-Man's opening on a new save without the blank total; the portraits as the coin enters them, Fox at 0 KOs, Marth cleared with a time, Yoshi at 7 KOs; the opening with every character cleared and the total; 100-Man's total in hours; and each KO mode's opening with and without a character. `test_make_save.py` checks the `multiman` edit.
- **Drive scripts.** `tools/a11y/css_multi_man.drive` (fresh card): 10-Man's opening with no total, "Holding your coin. Fox. High score 0 KOs", B held back to the menu, Endless's opening with the total alone, one Endless run in which Fox walks off the stage, and the return's opening with both rows at 0 KOs. `tools/a11y/css_multi_man_records.drive` (the `multiman` save, made by `run_level.py`): both totals and Fox's times. Both join the menus level. `ten_man_clear.drive`'s returns now wait for "High score" with a time, which only a clear saves (seen "00:26.00" then "00:11.93"), and its search for Link's portrait takes the high score after the name.
- **Verification.** Menus level: the build with the "Rollback sections" line, `python tools/check_style.py`, unit tests 47 of 48 (`launcher_data` the known failure), `run_level.py menus` 48 of 48 on the first run, and `run_level.py ten_man_clear` passing.
- **Left open.** The play test (05): whether "00:41.23" and "1 KOs" read well by ear. The Japanese KO word is not reached by any run.

