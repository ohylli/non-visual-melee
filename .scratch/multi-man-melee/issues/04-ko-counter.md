# 04 The KO counter during a run

Status: ready-for-agent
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
