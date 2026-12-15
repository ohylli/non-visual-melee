# 08 Play test: the wall cue

Status: resolved (2026-12-15)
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

### 2026-12-14, the flutter fixed (agent)

- **The release margin.** A side already sounding now keeps sounding out to `wall_cue.release_margin` past the range, at the range's pan and level, and starts again only within the range (`WallCue` in `wall_cue.hpp`, primer `docs/a11y/cues.md`, "The wall cue"). A hold in time was rejected: an idle sway stays out of range for longer than a hold should last.
- **Measured, not guessed.** Each of the 26 characters stood idle on Onett's awning for seven seconds, the distance read from the cue trace with the level floor at 0. Ganondorf (4.7 units) and Bowser (4.4) sway the most, Captain Falcon 2.8, Kirby, Jigglypuff and Donkey Kong about 2, Link 0.1, and ten characters not at all. The margin is set just above the widest, at 5.
- **In the game.** Link with the range set to 11, right on his own sway: with no margin the hiss started and stopped 9 times in 8 seconds of standing still; with the margin it started once and held.
- **For the play test:** the hiss should no longer chop while you stand near the range's edge with any character. Walking away, it now goes quiet a few units later than it starts.

### 2026-12-14, the flutter above and below (agent)

- **Heard.** With the release margin in, the maintainer no longer heard the flutter at Princess Peach's Castle, but did at Hyrule Temple with Falco standing on the slope left of the broken pillar, the CPU on the wooden ramp. The log showed the hiss chopping at about 18 units, well inside the range: the wall was found and lost, not crossing the range.
- **The cause.** The pillar's face (line 88) leans over the slope, its bottom end hanging at about head height there. The search casts at the box's feet, middle and head; as the idle animation moves the box's top up and down, the head cast passes over and under the wall's end. Falco's top sways 2.1 units idle; Bowser's 8.7, every other character's under 3.5, and the bottom not at all on the ground.
- **The fix.** The same margin, vertically: two more casts, the release margin above the box's top and below its bottom, keep a wall that already sounds, at their own distance; a wall they alone find never starts the hiss. The margin goes up from 5 to 7 so that Bowser's sway is covered. Walking Falco left down that slope, the box's casts lose the wall at x 28.5, as before, and the edge cast holds it about 10 units further down.
- **For the play test:** Falco idling on that slope, and Bowser anywhere a wall's end is near head height. Walking away sideways, the hiss now stops 7 units past where it starts.

### 2026-12-14, the flutter gone, heard (maintainer, written by the agent)

- **Heard.** With the edge casts and the margin at 7, the maintainer no longer met the flutter with Falco on Hyrule Temple's slope, nor noticed it with Bowser. The flutter is fixed.
- **Still open.** The rest of this play test is not done: the maintainer may still tune how far out the wall cue starts (`wall_cue.range`), and the other points under "To judge" wait for their answers.

### 2026-12-14, the margin casts tied to the sounding wall (agent, from the review)

- **The change.** The casts above the head and below the feet now keep the hiss only for the wall it sounds for, by its face (the wall lines of one kind joined end to end), never another wall met there: an overhang's side above your head or the far face of a pit below your feet no longer keep a hiss whose wall has ended. Where the box's wall and the cast above meet the same face, the nearer decides on every tick, so the leaning pillar holds one level rather than swinging between two.
- **For the play test:** Falco idling on Hyrule Temple's slope left of the broken pillar should still hold the hiss steady, as before.

### 2026-12-14, the hold past the range tied to the sounding wall too (agent, from the review)

- **The change.** Past the range, the box's own casts now keep the hiss only for the wall it sounds for, as the casts above and below already do: walking away from a wall whose end you have passed, another wall just past the range no longer keeps the hiss going at its quietest.
- **Checked on the stage.** A driven run with temporary logging on Hyrule Temple found the leaning pillar's face drawn as one line between two floor lines, and on the slope below it the box's casts and the cast above the head named the same face on every tick, so the hold that cured Falco's flutter still holds there.
- **For the play test:** walking away from a wall whose end you have passed, with another wall just beyond the range, the hiss should stop where the first wall's hold ends, and start again only once the second wall comes within the range: that gap marks a new wall.
- **A known risk, left for the play test to find.** The snapshot keeps only the nearest of the box's three casts, so past the range a nearer face met at another height hides the sounding one and the hold drops. A stepped wall split into faces by a short floor line could then chop the hiss again near the range's edge as the box sways. If it is heard, the fix is the snapshot reporting each box cast's face and distance, as it does the margin casts'; a face renamed mid-match on a stage that switches lines drops the hold the same way, coming back within the range.

### 2026-12-15, the range and the boost tuned by ear (maintainer, written by the agent)

- **The change.** From the maintainer's play test, the wall cue now starts twice as far out, `wall_cue.range` 60 units instead of 30, and is quieter under its volume, `wall_cue.boost` 0.3 instead of 0.5.
- **What it moves.** On Onett's awning the Drugstore wall, about 11 units from Link's start, now sounds nearer the centre and louder at GO, a little under a fifth into the range. At Princess Peach's Castle the tower's first step is already within the range from the left side platform, so the hiss starts at GO rather than once Link steps onto the roof. The drive scripts follow both.

### 2026-12-15, the ledge warning on Onett's awning fixed (agent)

- **The cause, from the stage's lines.** The awning (line 24, a platform from -62.3 to -38.5) joins no other line and reaches 1.5 units into the Drugstore, whose right face (line 48) stands at x -60.8. The deadly test's downward cast, 5 units past the end, started inside the building, where the street stops at both walls and no floor lies below, so the end counted as deadly and the ledge warning sounded on the left anywhere on or above the awning. Every other floor end on Onett was judged right.
- **The fix.** Before its downward cast the deadly test runs the game's wall cast just above the floor, from the edge offset inside the end to a unit past it; a wall facing the floor there stops the walk, so the end is safe (`match_floor_end` in `game_access.c`, primers `cues.md`, "The match snapshot", and `gameplay-state.md`, "How far to the edge?"). `match_wall_onett.drive` now fails on a left ledge warning.
- **For the play test:** on Onett's awning only the wall cue should sound on the left.

### 2026-12-15, resolved (maintainer, written by the agent)

- **Heard.** After the tuning above (the flutter's margins, `wall_cue.range` 60 and `wall_cue.boost` 0.3) the maintainer finds the wall cue works well, and the false ledge warning on Onett's awning is gone.
- **Left open, by the maintainer's choice.** What the play test did not single out stays unfiled, to be taken up only if it becomes a real problem for players: the short hiss on getting up from a ledge, the stepped-wall risk of the hold past the range (the comment of 2026-12-14, "the hold past the range"), and whether the cue is noise on the stage's underside while recovering. How it sounds beside the other three cues is for issue 09.
