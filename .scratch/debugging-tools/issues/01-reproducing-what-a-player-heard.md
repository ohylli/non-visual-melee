# 01 Reproducing what a player heard

Status: needs-triage
Type: task

A record of what made one bug hard to reproduce and the tools proposed to make the next one easier. Nothing here is decided: the maintainer returns to it to choose which tools to build, if any, and in what order; each chosen tool then gets an issue of its own.

## The problem being solved

The wall cue's hiss chopped on and off while the maintainer stood still (`.scratch/platform-wall-ceiling-cues/issues/08-play-test-wall-cue.md`, the comments of 2026-12-14). A first fix, a release margin sideways, cured it at Princess Peach's Castle, but the maintainer still heard it on Hyrule Temple with Falco, standing on the slope left of the broken pillar.

The agent had the maintainer's game log, a screenshot and the maintainer's guess (Falco bobbing up and down while idle). The log showed the hiss chopping well inside the range, so the wall was being found and lost rather than crossing the range's edge. Finding out why meant reproducing it in a driven run: the wall turned out to be the pillar's leaning face, its bottom end at head height over the slope, and the search's head-height cast swaying above and below it as the idle animation moved the top of Falco's collision box.

## The pain points

- **Choosing the character.** The debug match (`MELEE_DEBUG_VS`) always gives player 1 Link; `MELEE_DEBUG_VS_FIGHTER_BASE` picks the characters of the four-CPU match only. To measure Falco and the other 25 characters, the agent added a temporary switch to `gmvsmode.c`, a decomp file, and reverted it twice.
- **Seeing what the wall search found.** No log or trace shows your position, your collision box, or what each of the snapshot's casts (floor, ceiling, walls) hit: the distance, the stage line, where. The agent added temporary log lines to `game_access.c` to see them and removed them afterwards.
- **Measuring distance.** The cue trace (`MELEE_A11Y_CUE_TRACE`) records each voice's pan, pitch and gain, not the distance behind them. The agent set the wall cue's level floor to 0 so that the gain gave the distance, and worked it back from there.
- **Standing in the right spot.** A drive script holds the stick for a time, not to a place, so it cannot stop a character at a given point on a slope. The agent never reproduced the maintainer's exact idle spot; it walked Falco across the area and read the temporary log instead.
- **Where the player was.** The maintainer's log said what the cue did but not where they stood; the screenshot told that, and a blind player cannot take one knowing what it shows.

## Proposed tools

### A match trace

A developer switch (beside `MELEE_A11Y_CUE_TRACE`) writing a line a tick of what the match snapshot holds for you: position, collision box, on the ground or in the air, on a ledge, and each cast's result (found, distance, line, the edge casts' too). It reads only, so it is safe online and costs nothing when off. It would have replaced the temporary logging and the level-floor trick, and serves every stage cue, not only the wall cue. The other two tools build on it.

### A marker key for play tests

A key the player presses at the moment something sounds wrong. The log gets a marker line with the stage, the character, the position and what each cast finds then, and the last second or so of the match trace, kept in memory for this. The player reports the moment rather than describing the place, and the agent sees what the cue saw. To decide: which key (free in a match, offline and online), whether it is a tuning value or always on, and whether the marker says anything aloud.

### A walk-to step for drive scripts

A `drive.py` step that holds the stick toward a given position until the match trace says your character is there, then lets go, so a script can return to the spot a marker recorded. It moves the character by stick input alone, as a player would, so it keeps to the rule that the fork never changes game state; setting the position directly (a teleport) would break that rule and is not proposed.

### Choosing player 1's character

A way to give a driven match a character other than Link. Either a reusable drive script that picks a character and stage through Training's character select with steering (fork code only, slower), or a debug match switch for player 1 in `gmvsmode.c` (fast, but a change to a decomp file). The drive script is the one that keeps to the isolation rule.

## Comments
