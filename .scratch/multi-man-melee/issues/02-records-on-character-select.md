# 02 Records on character select

Status: ready-for-agent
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
