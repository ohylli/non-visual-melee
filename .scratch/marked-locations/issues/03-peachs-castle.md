# 03 Princess Peach's Castle's marks

Status: ready-for-agent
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
