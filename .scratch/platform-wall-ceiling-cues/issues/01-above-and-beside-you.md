# 01 What is above and beside you, in the snapshot

Status: ready-for-agent
Type: task

Spec: `.scratch/platform-wall-ceiling-cues/spec.md`, "What the game gives us", "What is above you" and "What is beside you". Read ADR-0006 and `docs/a11y/gameplay-state.md`, "Questions the stage can answer", then the floor below you in `A11yMatchState` (`game_access.h`) and its filling in `game_access.c`, the nearest model.

## What to build

- **What is above you**, in `A11yMatchState` beside the floor below you, filled in `a11y_game_match_state` while you are in play: the nearest thing straight above your centre within a search height the caller hands in (as the ledge warning's edge offset is handed in by `CueSystem::tick`), its kind (ceiling, or floor you could jump up through), its line, whether that floor has the platform flag, and the rise: from the top of your collision box to a ceiling, from your feet to a floor's surface.
  - The ceiling by `mpCheckCeiling` straight up from just under the top of your collision box.
  - The nearest floor above by `mpCheckFloor` cast down from the search height towards your feet, repeated from just under each hit until none is left; the last hit is the nearest. Bound the repeats. Skip `coll_data.floor_skip` as the floor cast already does.
  - The nearer wins; a floor level with a ceiling is the ceiling's.
- **The nearest wall each side** within a range handed in: `mpCheckRightWall` cast left and `mpCheckLeftWall` cast right (mind the naming: a `LeftWall` is on your right), each from two heights across your collision box, low and high, the nearer hit of the two kept, with its distance from your collision box's side and its line.
- **Whether you hang on a ledge** (`motion_id` 252 or 253), if the snapshot lacks it, for issue 04.
- Every line id checked against the line count, as the floor below you's are. The casts only from the tick hook (ADR-0006); nothing written.

## Done when

- A drive run on each test stage, with temporary or trace logging of the new facts, shows them right and is recorded here:
  - Battlefield (31): standing under the top platform, a floor above at 54.4 with the platform flag; on a side platform, nothing above; under the stage after a fall, a ceiling.
  - Onett (9): from player 1's start on the awning, a wall on the left about 13 units away, nearing with a Left press.
  - Yoshi's Island (16): from player 1's start, a ceiling 34 above, less your collision box's height.
  - Kongo Jungle (5): on the lower tier of a tree, the upper tier above, about 31.
- The probe's casts leave nothing changed: a debug match run beside a base port build online, or the `verify` skill's online level, passes with the new facts filled.
- The build, unit tests and `python tools/check_style.py` pass. `docs/a11y/gameplay-state.md`, "Questions the stage can answer", gains what the casts showed (the ceiling cast, the wall casts and the repeated floor cast), and `docs/a11y/cues.md`, "The match snapshot", the new facts.
