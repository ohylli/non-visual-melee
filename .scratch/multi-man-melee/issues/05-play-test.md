# 05 Play test

Status: resolved (2026-12-07)
Type: task
Blocked by: 02, 03, 04

Spec: `.scratch/multi-man-melee/spec.md`. The maintainer plays the six modes with NVDA.

## To judge

- The record panel's words: "High score 10 KOs", "1 KOs", the time "00:41.23".
- The run's result: whether the number alone, after the announcer's word, is enough; whether the announcer says "New record" so the fork need not; whether character select's opening waiting behind it feels right.
- The KO counter: "9 left" and "12 KOs" by ear, how often it speaks in 100-Man and Endless, and whether the screen reader, beside your voice's damage and item takes, keeps them apart by ear.
- Whether the wireframes' damage lines (Opponents' damage) crowd these modes.
- A 100-Man clear brings its challenger (issue 01), if the maintainer clears one.

## Done when

Each point above is answered in a comment here, and what needs a change is filed as an issue of its own.

## Comments

### 2026-12-07, code review (agent)

The review of issues 01 to 04 (`914a54e9..HEAD`) left these for the play test or the maintainer:

- **The KO counter interrupts every screen reader line, not only its own last one.** In 3-Minute Melee a KO settling while "1 minute left" or "30 seconds left" is being said cuts the time off (`StadiumRunSpeech::count`, `Mode::interrupt`). Options: keep interrupting; queue a counter line when the last announcement was not a counter line (as `result_last` tracks Speech's count). Recommendation: listen for it in 3-Minute first.
- **A 10-Man or 100-Man failure changes the number's frame at the end.** The counter counts down ("3 left"), then the result says the KOs ("7 KOs."), the panel's form, as the spec chose. Judge by ear whether two different numbers about one run, seconds apart, confuse.
- **"Clearing 100-Man brings its challenger" in `CHANGELOG.md`** is not yet seen in this fork (issue 01): it rests on the cleared flag the base port's fix for its issue 4 showed bringing Falco. Recommendation: keep it, and confirm here if a 100-Man clear comes.
- **The "Stadium" names** (`StadiumRunSpeech`, `A11yStadiumRun`, `a11y_game_stadium_run`) cover Multi-Man Melee alone today, chosen so Target Test can join (spec, "Out of scope"); `CONTEXT.md` has no "Stadium" entry. Rename to Multi-Man names if Target Test is to get a reader of its own.

### 2026-12-07, play test (maintainer, NVDA)

- **The record panel**: each character's high score and the total are said correctly on character select.
- **The run's result**: works; the announcer does say "New record", so the fork adds nothing. The opening waiting behind the result raised no complaint.
- **The KO counter**: "9 left" and "12 KOs" work well during a run. No clash with the time left was heard; the review's first point needs no change.
- **The wireframes' damage lines** (Opponents' damage) are quite verbose in these modes, but a player can turn Opponents' damage off: no change.
- **Not reached**: 3-Minute Melee's end (not survived), 15-Minute Melee and 100-Man Melee, so the 100-Man challenger is unseen. They share the reader and the fix checked in the other modes; trusted unless a player reports otherwise. No issue filed.
