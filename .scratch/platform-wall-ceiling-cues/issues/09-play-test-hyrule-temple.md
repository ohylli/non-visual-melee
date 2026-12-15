# 09 Play test: everything together on Hyrule Temple

Status: resolved (2026-12-15)
Type: task
Blocked by: 05, 06, 07, 08

Spec: `.scratch/platform-wall-ceiling-cues/spec.md`. Hyrule Temple (`MELEE_DEBUG_VS_STAGE` 14) has every feature: a pillar and steps to walk into, platforms over solid floor and over other platforms, an overhang above a slope and the cave under the stage. The maintainer plays it with NVDA, every cue on, after the four cues' own play tests have set their values.

## To judge

- Whether the four cues together with the gap and ledge warnings and the position cues let you find your way around a large, complex stage, or crowd each other (open question 1).
- In the cave, with a ceiling above and walls on both sides: readable?
- Anything the single-cue play tests missed.

## Done when

Each point above is answered in a comment here, what needs a change is filed as an issue of its own, and `CLAUDE.md`'s status line for the feature says it was play-tested.

## Comments

### 2026-12-15, resolved (maintainer, written by the agent)

- **Finding your way, or crowding.** The cues work nicely together: each stays distinct beside the others, and together they give a sense of what is around you on a large, complex stage. Open question 1 of the spec, the mix, is answered: nothing needs to yield.
- **The cave.** Readable: the ceiling cue tells you that you are in the tunnel.
- **Anything the single-cue play tests missed.** Nothing found; no issue filed.
