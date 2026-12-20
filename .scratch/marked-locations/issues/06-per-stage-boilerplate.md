# 06 Less boilerplate per marked stage

Status: needs-triage
Type: task

Spec: `.scratch/marked-locations/spec.md`, "Out": "The other stages. Each is a small change once the first three are in". Raised by the code review of the Yoshi's Story, Fountain of Dreams, Jungle Japes and Hyrule Temple commits (2026-12-20).

## The problem

Marking a stage was meant to be a small change: measure its floors, agree the names, add a table entry and a `STAGES.md` section. In practice each of the last four stages touched eleven files, and most of the added lines repeat the previous stage's with a name or a number changed. The repetition costs review time, and copies already drift apart: the review found the verify skill's durations out of step with the drive scripts' headers on three stages, and the Temple run missing a guard every other solo run had.

## What a stage adds today

- **`marked_locations.cpp`**: the stage's table. This is the real content and stays.
- **`test_marked_locations.cpp`**: a `<stage>_by_ground_and_tile()` that differs from the others only in the two enums, though `every_stage()` already checks both lookups for every entry; and a `<stage>_lines()` that mostly restates the table's line ids.
- **`test_match_announcer.cpp`**: an `on_<stage>(Fixture&)` helper that differs only in the ground, and `<stage>_landing_on_each()` and `<stage>_starting_locations()` tests of the same shape for each stage. They mostly test announcer logic that does not depend on the stage.
- **`tools/a11y/match_locations_<stage>_cpu4.drive`**: identical between stages apart from the header's description of the debug starts and the regex of names. Temple's generic `"[a-z ]+"` would serve every stage.
- **`tools/a11y/match_locations_<stage>.drive`**: a solo route for Link. This is stage-specific and stays.
- **`tools/a11y/run_level.py`**: for each stage two `ARGS` entries (both `--muted`), two `ENV` entries (`debug_vs("<n>")` and the `cpu4` form with the same stage number), one `ABSENT` regex of the same shape as the others, and one `COUNT` entry for the solo run.
- **`.claude/skills/verify/SKILL.md`**: four more script names in the match announcements paragraph, written twice there (the list and the quick level's command line), and two bullets, of which the `_cpu4` one is nearly the same for every stage. Each bullet restates its drive script's header (route, debug starts, what `run_level.py` checks).
- **Player docs**: a `STAGES.md` section (stays), the stage added to `ACCESSIBILITY.md`'s list of marked stages (a second copy of `STAGES.md`'s list), and the `CHANGELOG.md` line (stays: it records one release).
- **The primer** (`docs/a11y/gameplay-state.md`, "Sizes measured"): the stage's measurements (stay: coordinates, motion and debug starts are not in the code), whose "Lines" column repeats the table's line ids.

## Directions to weigh

Each is a candidate, not a decision.

- **Tests**: drop the `<stage>_by_ground_and_tile()` functions in favour of `every_stage()` and, if the ground/tile pairing needs its own check, one table of `{ground, stage}` pairs. Replace the `on_<stage>` helpers with one `on_ground(Fixture&, A11yGround)`. Keep the full announcer tests for one stage, and per stage only what it adds (Yoshi's Story's moving cloud, Fountain's sinking platforms, Temple's unmarked lines and every floor marked, the Castle's bridges and switch blocks). Question: is a `<stage>_lines()` test worth keeping when it restates the table, or does `every_stage()` plus a count of floor lines catch the mistakes that matter?
- **One four-CPU script**: `match_locations_cpu4.drive` for every stage, with the generic name regex, and `run_level.py` making `match_locations_<stage>_cpu4` runs from one map of stage names to `MELEE_DEBUG_VS_STAGE` numbers, all sharing one `ABSENT` regex. The debug starts move to the primer, which already records them. Battlefield's existing `match_locations_cpu4` becomes one of these runs.
- **A `locations` group in `run_level.py`**, as `menus` is one: the solo runs and the four-CPU runs, Pokémon Stadium's transforming run left out for its length. The verify skill then names the group instead of listing every script, and the quick level's command line shrinks.
- **The verify skill's bullets**: one bullet for the four-CPU runs, and each solo bullet cut to what its script's header does not say, or to a pointer to the header, so durations and routes have one home.
- **`ACCESSIBILITY.md`**: keep the Pokémon Stadium caveat and point to `STAGES.md` for the list of marked stages, instead of keeping a second list.

## Open questions

- How much announcer coverage per stage is worth keeping? The landing and starting-location tests have caught nothing stage-specific so far, but they are cheap to run.
- Should the solo drive scripts stay one per stage? Each is a real route with its own timing, so probably yes; the question is whether their checks in `run_level.py`'s `COUNT` can share a helper (names said once, the rest never).
- Is the primer's "Lines" column a cache of `marked_locations.cpp` to drop, or worth keeping beside the coordinates it labels?

## Done when

- Marking a new stage touches the table, its tests of what the stage adds, its solo drive script and its `run_level.py` checks, `STAGES.md`, `CHANGELOG.md` and the primer's measurements, and nothing else repeats per stage.
- Every existing location run still passes through `run_level.py`, and the verify skill names them by group.
- The build, unit tests and style check pass.

## Comments
