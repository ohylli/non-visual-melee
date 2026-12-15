# 06 Play test: the platform-above cue

Status: resolved (2026-12-15)
Type: task
Blocked by: 03

Spec: `.scratch/platform-wall-ceiling-cues/spec.md`. The maintainer plays Battlefield, then Kongo Jungle's two-tier trees, with NVDA.

## To judge

- Whether the volume alone says how far up the platform is, well enough to time a jump onto it (open question 3), and how far up it should become audible.
- Whether the cue starting and stopping exactly at a platform's end, with its hold, is enough, or a wider search is wanted (open question 5).
- The cue sounding at once after a drop through, fading as you fall: helpful or noise.
- On Kongo Jungle's lower tier, the platform cue and the platform-above cue together: does the one family, two pitches, read as under and over?

## Done when

Each point above is answered in a comment here, the tuning values changed as heard, and what needs more than a value change is filed as an issue of its own.

## Comments

### 2026-12-09, review (agent)

For the play test to hear, from the review of issues 01 to 04:

- **The hold after rising through a platform.** Jumping up through a platform, the platform-above cue sounds on at its last, nearly full gain for the hold (`above_cues.hold`) while the platform is already under you, so a loud pulse can land as you land, beside the platform cue's start. If it is heard as a false "platform above", ending the hold once the held floor is the floor below you is a small change in `above_cues.cpp`.
- **Battlefield's main floor** has a platform within the cue's range almost everywhere (the side platforms 27 up, the top one 54), so the cue sounds nearly all the time you stand there: part of open question 2's "welcome or tiring", here for this cue.

### 2026-12-12, review of the held sounds (agent)

- **The pulses are now held tones.** The hold above reads the same with the held tone: it sounds on near full gain for the hold as you land on the platform you rose through.
- **Two tones a fifth apart.** On a platform with another floor above, as on Kongo Jungle's lower tier, the platform cue and the platform-above cue are now the same pipe held a fifth apart, where the pulses differed in pace. Listen for whether they stay two cues or fuse into one chord.

### 2026-12-15, resolved (maintainer, written by the agent)

- **Distance by volume.** The volume change is a good enough guide to how far up the platform is; on Battlefield it tells whether you are under a side platform or the top one. How far up it becomes audible needs no change: no tuning value changed.
- **Starting and stopping, and the hold.** How the cue sounds and stops as you jump up to a platform sounds good, the hold included; no wider search is wanted.
- **After a drop through.** The cue fading as you fall is a helpful guide.
- **With the platform cue.** The platform cue and the platform-above cue sounding together stay two distinct cues. How the cue sounds beside the other three is for issue 09.
