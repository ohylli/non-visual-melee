# 01 Location announcements on Battlefield

Status: ready-for-agent
Type: task

Spec: `.scratch/marked-locations/spec.md`, all of "Decisions" except "Stage select", with Battlefield's table under "What the game gives us". Read `docs/a11y/gameplay-state.md` ("How a stage is modelled", "The HUD"), `match_announcer.cpp` and `.scratch/match-announcements/spec.md` first: this issue extends the match announcer.

The tracer bullet: the whole path from the snapshot to the voices on one stage, with every rule the other stages share. Issues 02 and 03 add stages to its table; 04 reads the same table on stage select.

## What to build

- **The snapshot**: in `A11yMatchHudPlayer`, each slot's main fighter's ground state and floor line (`coll_data.floor.index` while on the ground, else none), checked against the line count; in `A11yMatchHud`, the stage's `GrKind`.
- **The marks**: a fork-owned table keyed by `GrKind`, each stage a list of names with their floor line ids; Battlefield's four (main 0, 1, 5; left 2; right 4; top 3).
- **The announcer**: each followed player's location by the spec's rules (marked floor, unmarked floor keeps the last, air unchanged, forgotten on a KO), announced on change in that player's voice under a subject range of its own (beside `pickup_subject`), labelled by the match announcements' rule, teammates behind their switch.
- **At GO**: starting locations by the spec, "At GO".
- **The rows**: Your location, Opponents' location and Starting locations in Match announcement settings, after Opponents' stocks, switches on by default.
- **`STAGES.md`** with Battlefield's section, and `stages.html` made by `tools/a11y/make_documents.py` and added to every zip `a11y.yml` makes, beside `readme.html` and `changelog.html`.

## Done when

- Unit tests with hand-written HUD snapshots: landing on each location; walking across a join between lines of one location says nothing; an unmarked floor keeps the last location; the air says nothing; a KO forgets, so the respawn landing on the same floor is said; a newer location replaces a waiting one; labels with two or more others; teammates switch; each of the three switches; starting locations at GO, and with the switch off nothing until the first change; no "you" (four CPUs); an unmarked stage says nothing.
- `tools/a11y/test_make_documents.py` covers `stages.html`.
- A drive script on Battlefield (31): with Link idle-moving (`MELEE_DEBUG_VS=1`), the starting locations at GO, then a jump onto the left platform says "left" in your voice and a drop says "main"; and a `cpu4` run whose CPUs' landings are said in the opponents' voice with labels. It joins the `verify` skill's match level with its expected lines.
- The menu scripts read the three new rows, their step counts updated.
- The build, unit tests and `python tools/check_style.py` pass; the `verify` skill's quick and menus levels.
- Docs: `docs/a11y/gameplay-state.md` gains a short "Marked locations" section (the floor read, the subject range, where the table lives) and the measured line tables move into "Sizes measured"; `ACCESSIBILITY.md` says what location announcements do, lists Battlefield as marked and links `STAGES.md` by full URL; `CHANGELOG.md` under `## Unreleased`, `### New`; `CLAUDE.md`'s status list gains the feature's line, naming its play test, issue 05.
