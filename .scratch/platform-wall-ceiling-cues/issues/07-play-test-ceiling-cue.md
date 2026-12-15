# 07 Play test: the ceiling cue

Status: resolved (2026-12-15)
Type: task
Blocked by: 03

Spec: `.scratch/platform-wall-ceiling-cues/spec.md`. The maintainer plays Yoshi's Island, then Mushroom Kingdom, then recovers under Battlefield and Final Destination, with NVDA.

## To judge

- Whether the volume tells a ceiling 34 above from one 25.5 above (Mushroom Kingdom's two rows), and how high a ceiling should become audible (open question 3).
- Whether the rumble reads as "blocked" against the platform-above cue's "can pass".
- Under the stage while recovering: is the ceiling cue a useful warning before a bonk, and is the mix of the gap warning, the ceiling cue, a wall cue and the position cues readable (open question 1)?
- On Yoshi's Island, the turn blocks going away for a few seconds when hit: is the cue's silence then understood?

## Done when

Each point above is answered in a comment here, the tuning values changed as heard, and what needs more than a value change is filed as an issue of its own.

## Comments

### 2026-12-09, review (agent)

For the play test to hear, from the review of issues 01 to 04:

- **The ceiling cue never reaches full gain.** Both above cues measure the height from your feet (issue 03's choice, `above_height`), where the spec measured a ceiling from the top of your collision box. It keeps the gain from wobbling as the box's top moves on landing, but your head meets a ceiling about a collision box's height short of no height, so the cue tops out near three quarters of its range of gain for Link, less for taller characters, and the same gain means a different headroom for each character. If the play test finds a ceiling's nearness hard to judge, two ways out: full gain at a fixed head height above the feet (a tuning value), or the box's top as it stands, held through animations. The snapshot still carries `A11yAbove.rise` (the box's top to solid stage), which no cue reads; keep it for the second way, or drop it once the reference is settled.

### 2026-12-12, review of the held sounds (agent)

- **Small speakers.** Most of the rumble's energy is below 200 Hz and almost none above 500 Hz, where the old thud kept a band at 450 Hz for small speakers. Listen on laptop speakers or earbuds too: a boost cannot bring back what a speaker cannot play. If it vanishes there, the sound wants some content between 300 and 600 Hz.

### 2026-12-15, play test (maintainer)

- **How high a ceiling should become audible**: the range was too short to hear Mushroom Kingdom's higher bricks from the ground. `ceiling_cue.range` now defaults to 60 (was 50), as the platform-above cue's does, and they sound from the floor too.

### 2026-12-15, resolved (maintainer, written by the agent)

- **Every point to judge.** The cue works nicely: the volume tells the heights apart, the rumble reads as blocked beside the platform-above cue, under the stage it warns before a bonk in a readable mix, and its silence while Yoshi's Island's turn blocks are gone is understood. The range change above is the only tuning value changed.
- **The ceiling cue never reaching full gain.** Left as it is: it can be taken up later if it becomes a problem. `A11yAbove.rise` stays in the snapshot for that.
- **Small speakers.** Not heard: the maintainer has no small speakers. Left until a player reports the rumble vanishing on theirs.
