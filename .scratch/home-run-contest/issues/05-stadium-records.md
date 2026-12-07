# 05 Target Test and Multi-Man Melee records

Status: needs-triage
Type: task
Blocked by: 01

Target Test and the Multi-Man modes show their records in the same character select panel as the Home-Run Contest's high scores, drawn by the same function (`mnCharSel_8025C020`, `src/melee/mn/mncharsel.c`). The panel's rows by mode:

- **Target Test**: the character's targets or time (`gm_8016332C` / `gm_80163374`) and the total time (`gm_801634D4`).
- **Multi-Man Melee**: KOs or time (`gm_8016365C` and the functions after it), by mode.

Issue 01 builds the reading of the panel so each can join it as one addition. To decide when this is taken up:

- each mode's row labels and number formats, read off the screen;
- what their own end screens show and say, which this issue should look at too.

Out of scope for `.scratch/home-run-contest/spec.md`, agreed 2026-11-28.

## Comments

### 2026-12-01, carried from 04's review (agent)

Two points from the review in `04-play-test.md`, left for when this is taken up:

- **"Record panel" against `CONTEXT.md`.** The code names the panel the record panel (`A11yCssRecordPanel`, `css_records`), while `CONTEXT.md`'s High score entry lists "Record" under Avoid. Recommendation: a "Record panel" entry in `CONTEXT.md`, since the panel holds more than high scores once this lands.
- **The record rows' shape.** `A11yCssRecord` (`game_access.h`) carries `unit` on every row though one answer serves the screen, and a `centimetres` value this issue's counts and times will not fit. Recommendation: reshape it here, once the rows are known.

### 2026-12-07, Multi-Man split off (agent)

Multi-Man Melee's records, its run's result and its KO counter have their own spec, `.scratch/multi-man-melee/spec.md`, agreed with the maintainer; its issue 02 takes the record panel's Multi-Man rows and both points above. This issue is left with Target Test's records and its end, which can follow the same shape: Target Test marks a new record with the same signal (`fn_8016C7F0`, `gmvs.c`), and the run's result reader (`.scratch/multi-man-melee/issues/03-run-result.md`) is to be built so Target Test can join it.
