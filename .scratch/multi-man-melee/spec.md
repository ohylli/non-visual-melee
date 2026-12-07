# Multi-Man Melee: records, the run's result and the KO counter

Status: agreed 2026-12-07 (conversation with the maintainer)

The maintainer agreed:

- The scope: the six Multi-Man modes' records on character select, the number a run ends on, and the HUD's KO counter during the run; first the base port bug that loses a 10-Man or 100-Man clear.
- The end of a run: the announcer's word (Complete, Failure, Game!) is enough for how it ended; the fork says the number the frozen HUD shows, which only the screen gives.

The wording below is a first proposal for the play test to judge.

## Goal

A blind player picks a character for a Multi-Man mode knowing that character's record and the total, hears how many enemies are left or how many they have knocked out as the run goes on, and hears the run's number when it ends: the clear time, or the KOs.

Vocabulary is `CONTEXT.md`: high score, total high score, announcement, coin, portrait, scene. The record panel and its rows come from `.scratch/home-run-contest/` (issue 01 there built it for the Home-Run Contest).

## What the game gives us

From reading `src/melee/gm/gmmultiman.c`, `gm_181A.c`, `gmvs.c`, `src/melee/if/if_2F6E.c` and `src/melee/mn/mncharsel.c`, and from driven runs of 10-Man and Endless Melee on 2026-12-07.

### Flow

- **Two states**, character select then the match (`gm_Mode_10ManVs_States` and the five after it). No stage select and no results scene: about 3 seconds after the run ends, character select is back.
- **Retry** from the pause starts a new run at once, without the run's end.

### The run's state

`lbl_80473594` (`RegClearRecordState`, `gm_181A.c`), read through public functions:

- the KO count, `gm_80181A24()`, kept by the per-tick proc `fn_80181E18` in every mode;
- cleared, `gm_80181A14()`: 10-Man or 100-Man beaten, or 3-Minute or 15-Minute survived;
- the clear time in frames, `gm_80181A34()`, for 10-Man and 100-Man.

### The run's end

- **The end graphic** (`ifStatus_802F7034`, `if_2F6E.c`) is one word, said by the announcer as it shows: "Failure" when you are knocked out in 10-Man (seen), "Game!" when you are knocked out in Endless (seen), and the graphic `gm_8016B33C(7)` asks for on a clear, which the maintainer heard as "Complete".
- **New record** is decided at the match's end by `fn_80182B5C`: it queues sound 0x9C40, believed to be the announcer's "New record!", and a jingle. The same signal marks a new record in Target Test and Event Match.
- **What stays on screen** is the frozen HUD under the word:
  - 10-Man and 100-Man: the timer, counting up, stopped at the clear time on a clear; the counter shows the enemies left.
  - 3-Minute: the timer counting down; 15-Minute: the timer counting up; both with the KO count.
  - Endless and Cruel: no timer, the KO count alone.

### The KO counter

- `ifStock_802FA2D0(n)`, called from `fn_80181E18` each tick, draws "× n" beside a Smash Ball icon at the top left.
- 10-Man and 100-Man: n is the enemies left (10 or 100 less the KOs). The other four modes: n is the KOs.

### The record panel

`mnCharSel_8025C020`, the switch's six Multi-Man cases. The labels are pictures.

- **10-Man and 100-Man**: "HIGH SCORE" is the KOs ("0 KOs") until the character has cleared the mode, then the clear time (`drawTimeText`: "00:41" with the hundredths "23" set apart; hours "1:02:03"; capped at "99:59:59" "99"). The total row is a time, shown only once every character has cleared; its label is not yet seen.
- **3-Minute, 15-Minute, Endless and Cruel**: "HIGH SCORE" and "TOTAL HIGH SCORE", both in KOs.
- KOs are drawn "%d KOs" whatever the number, so "1 KOs".

### The bug (issue 01)

A clear of 10-Man or 100-Man is saved as a failed run with the KO count, and the 100-Man clear's challenger never comes: two writes in `fn_80181E18` go through `lbl_80472ED8`'s GameCube layout, which a 64-bit build does not share.

- The cleared flag: `data->record[0].x0 = 1` lands past `lbl_80472ED8`'s end, on `lbl_804D65E0`. The base port fixed it for its issue 4 (`e56c28c8`, 2026-09-15); a decomp sync brought the GameCube form back (`d8f23848`, 2026-09-29). Seen by the maintainer: Link cleared 10-Man and character select shows "HIGH SCORE 10 KOs".
- The clear time: doldecomp's current `fn_80181E18` sets `record[0].x4 = gm_GetFrameCount()` each tick while the mode is 10-Man or 100-Man (`record[0].x8`). The base port's older form writes two fields of `lbl_80472ED8` instead, so the time stays 0.
- No base port pull request or issue covers either, open or closed, as of 2026-12-07.

## Decisions

### The fix

- Both writes go to `lbl_80473594` directly, as `gm_80182554`'s PORT fix does, with a `PORT:` comment. A fix for every player: its own commit on `dev`, unmarked.
- Telling the base port is the maintainer's call, after the fix is checked.

### Records on character select

- As in the Home-Run Contest: each portrait the coin enters adds its character's row, and the opening adds the chosen character's row and the total row.
- The labels: "High score" and "Total high score". The 10-Man and 100-Man total row's label follows the screen once it is seen.
- The values in the screen's form: "10 KOs", "1 KOs"; a time in Event Match's form, a decimal point before the hundredths ("00:41.23", `event_record_words`), with hours where the screen shows them.
- A blank row is left out, so 10-Man says no total until every character has cleared.

### The run's result

- **When:** as the end graphic comes up.
- **The words:** the number the frozen HUD shows that the record panel would show:
  - a 10-Man or 100-Man clear: the clear time, "00:41.23";
  - every other end: the KOs, "3 KOs".
- **Not said:** the end graphic's word and "New record", which the announcer says. If the play test finds the announcer does not say "New record", the fork adds it from the game's own decision.
- **On the screen reader**, interrupting.
- **Character select's opening waits** behind the result when the result is the last thing said, so it does not cut it off.

### The KO counter

- **The words:** 10-Man and 100-Man "9 left", the others "12 KOs": the number with what it counts, which the screen gives only as an icon.
- **When:** at each change; a quick run of changes is said once, at the value it settles on.
- **Where:** on the screen reader, each line interrupting the one before: your voice already carries your damage and item takes, and the screen reader is quieter during a match.
- **A switch**, "KO counter", a row in Match announcement settings beside Your stocks, on by default.
- Silent while paused and after the run's end, whose result says the last count.

### Hosting

- **No hook**, no footprint beyond issue 01's fix: everything is read from public functions and the scene controller, polled from `pc_a11y_match_tick` while the game mode is a Multi-Man mode, each run started afresh by `pc_a11y_scene_entered`.
- **The record panel**: `css_records` in `game_access.c` gains the six modes. `A11yCssRecord` is reshaped for counts and times, as the Home-Run Contest's review asked (its issue 05, comments).
- **The usual gates**: `game_hook_may_speak()` and silence while `pc_net_resim()` is true, though every mode here is offline.

## Out of scope

- **Target Test's records and its end**: `.scratch/home-run-contest/issues/05-stadium-records.md`. The run's result reader should be built so Target Test can join it.
- **The wireframes' damage lines** from Opponents' damage: the play test says whether they need taming in these modes.

## Docs

- `docs/a11y/gameplay-state.md`: a "Multi-Man Melee" section: the run's state, the KO counter, the end and the new-record decision.
- `docs/a11y/native-menus.md`: the record panel's Multi-Man rows.
- `CONTEXT.md`: a "Record panel" entry, as the Home-Run Contest's review recommended, and the run's result.
- `ACCESSIBILITY.md`, `CHANGELOG.md` (the bug fix under Fixed), the `verify` skill and `CLAUDE.md`'s status line, each with the issue that lands it.
