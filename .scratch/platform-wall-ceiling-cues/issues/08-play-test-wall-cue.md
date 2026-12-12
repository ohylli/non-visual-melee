# 08 Play test: the wall cue

Status: ready-for-human
Type: task
Blocked by: 04

Spec: `.scratch/platform-wall-ceiling-cues/spec.md`. The maintainer plays Onett, then Princess Peach's Castle, then recovers under Battlefield, with NVDA.

## To judge

- How far out the wall cue should start, and whether its pan and gain say how near the wall is, as the ledge warning's do for an edge.
- Whether the hiss tells a wall (safe) from the ledge warning's chord (deadly) at once.
- At Princess Peach's Castle's tower, the ledge warning silent and the wall cue sounding: clear?
- On the stage's underside while recovering: useful, or noise among the other cues (open question 1)?
- Its silence through a ledge hang.

## Done when

Each point above is answered in a comment here, the tuning values changed as heard, and what needs more than a value change is filed as an issue of its own.

## Comments

### 2026-12-09, review (agent)

For the play test to hear, from the review of issues 01 to 04:

- **Getting up from a ledge.** The wall cue is silent only while you grab or hang (`CliffCatch`, `CliffWait`); climbing up, rolling, attacking or jumping from the ledge, the stage's side is still beside your collision box, so a short burst of knocks may come with every get-up (`cues.md` says "Getting up, it may sound again"; no drive run checks it). If it is noise, widen the snapshot's `on_ledge` to the get-up states.
- **Onett's awning**, issue 04's finding: the ledge warning sounds beside the wall cue at player 1's start, a false alarm of the ledge warning's deadly test.

### 2026-12-12, review of the held sounds (agent)

- **Getting up from a ledge**, above, is now a short hiss rather than a burst of knocks.
- **Flutter at the range's edge, heard.** The maintainer has heard the hiss chop on and off while their character idled near the range. The cue has no hold: at the range the gain jumps from silence to the level floor, and the distance is taken from the collision box's side, which the idle animation sways back and forth across the range. To fix before this issue closes: a short hold like the above cues' (`above_cues.hold`), a little hysteresis at the range, or a gain fading to silence over the last few units of the range.
