# 03 Princess Peach's Castle's marks

Status: resolved (2026-12-16)
Type: task
Blocked by: 01

Spec: `.scratch/marked-locations/spec.md`, "Princess Peach's Castle".

## What to build

- **The marks**: left (lines 3, 4, 5, 23, 24), left step (6), tower (7, 8, 9), right step (10), right (11, 12, 13, 25, 26), left lift (14), right lift (15). The red switch's bridges (23 to 26) are part of the roofs; every other switch block stays unmarked.

## Done when

- Unit tests: the marks; walking from a flat roof onto its red bridge says nothing; a switch block keeps the last location.
- A drive script on Princess Peach's Castle (4) with `cpu4`: the starting locations (the lifts and the flat roofs) and the CPUs' landings, labelled. Your own jump from a flat roof to the left step if it can be scripted simply; otherwise the CPUs' lines suffice.
- `STAGES.md` gains the Castle's section: the roof, the tower's three floors, the lifts and how they rise, and that the switch blocks other than the bridges are unmarked; `ACCESSIBILITY.md`'s list gains it; the `CHANGELOG.md` line of issue 01 names it, if unreleased.
- The build, unit tests and style check pass; the `verify` skill's quick level.

## Comments

### 2026-12-16, implementation (agent)

Implemented: Princess Peach's Castle's marks.

- **The marks** (`marked_locations.cpp`): left 3, 4, 5, 23, 24; left step 6; tower 7, 8, 9; right step 10; right 11, 12, 13, 25, 26; left lift 14; right lift 15; an entry in `kStages` after Pokémon Stadium. Nothing else changed: the lifts are always present and the switches' lines have ids of their own, so the stage needs no rule like the Stadium's `marks_stand` (true here, tested).
- **Tests.** `test_marked_locations.cpp`: the Castle by ground and tile, its lines, the switch blocks (16, 17, 19 to 22) and the lines never seen (0, 1, 2, 18) unmarked. `test_match_announcer.cpp`: `castle_landing_on_each` (all seven names, a bridge line and a second tower line among the landings), `castle_walking_onto_a_bridge` (ledge, slope, flat roof and bridge walked on each side, and the tower's three lines, one line said each), `castle_a_switch_block_keeps_the_last` (red brick blocks, green platforms and green blocks keep the last location; back on the same one nothing, on another its name), `castle_starting_locations` (the debug match's starts, labelled).
- **Drive scripts**: `match_locations_castle.drive` (the debug match, Link and an idle Mario: `"left lift"` and `"right lift"` at GO, then Link's own way across the roof: Down onto `"left"`, a running jump onto `"left step"`, a jump straight up nudged right onto `"tower"`, walking off it past the right shoulder to `"right"`, a running jump back onto `"right step"`; each counted once by `run_level.py`, steady over four runs) and `match_locations_castle_cpu4.drive` (four CPUs, labelled, nobody "you"). Both in the `verify` skill's match announcements' set and its quick level's list.
- **A finding: walking off the tower top skips the shoulder.** Link walking right off the top falls past the right shoulder to the roof (his drift carries him over its 11 units), in each of three tries, short taps included. So "right step" comes from a jump up from the roof, not a walk down. A player walking down will hear "tower" then "right" too; as designed, since nothing is said in the air.
- **A finding: the CPUs hop on and off the lifts constantly.** In every four-CPU run, and in `match_stock_steal.drive`'s team match, most location lines were a CPU moving between a lift and the roof below it ("CPU 1 left lift", "CPU 1 left", "CPU 1 left lift" within two seconds), and the CPUs started on the flat roofs were often on a lift by the HUD's tick (CPU 4, which starts on the right flat roof, said "right lift" at GO in every run). This is open question 2's chatter, for issue 05's play test to hear; merging each lift into its roof's location is the obvious remedy if it tires.
- **Open question 3 (start points in a menu-started match)**: in `match_stock_steal.drive`, a VS match from character select with Pichu as player 1 on the Castle, Pichu was on the left lift at GO, as slot 0 is in the debug match (the platform cue started on the match's first tick, so he stood there from the start). The CPUs there had moved before the HUD, so they say nothing about the other slots. Recorded under the primer's "Sizes measured".
- **Verification**: build; `python tools/check_style.py`; unit tests 53 of 53 on a rerun (`launcher_data` failed on the first, the known sandbox failure); quick level: the match announcements' set with both new scripts, 12 of 12, then `match_wall_peachs_castle` and `match_locations_castle` again, 2 of 2; a bounded `vs` run with `cpu4` on the Castle.
- **Docs**: `STAGES.md`'s Princess Peach's Castle section (the roof, the tower's shoulders and top, the lifts and how they rise, the switches, the bridges as part of the roofs and the other switch blocks unmarked); `ACCESSIBILITY.md`'s list; `CHANGELOG.md`'s line; the primer's line table under "Sizes measured" with the lifts, switches and starts, and a paragraph under "Marked locations" on why the Castle needs no silence; `CLAUDE.md`'s status line; the `verify` skill.
- **Not reached by a drive script**: the red bridges and the switch blocks, which come only when a switch is hit; the unit tests cover them. Open question 1 (disc versions) applies here too.
- **For issue 04**: nothing new; the Castle's tile (`A11Y_St_Kind_Castle`) is now marked, so stage select's drive scripts that hover it expect no note.
