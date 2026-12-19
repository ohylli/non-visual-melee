# 05 Play test: marked locations

Status: resolved (2026-12-19)
Type: task
Blocked by: 01, 02, 03, 04

Spec: `.scratch/marked-locations/spec.md`. The maintainer plays Battlefield, Pokémon Stadium with transformations on and Princess Peach's Castle with NVDA, against CPUs and, if a partner is free, online.

## To judge

- Whether the names are understood at once mid-fight, and whether `STAGES.md` explains them well enough beforehand.
- Chatter (open question 2): the opponents' lines in a four-player match, starting locations every match, the Castle's three tower names.
- Whether an announcement comes soon enough after a landing to be useful.
- Pokémon Stadium's silence while transformed and the burst on its return.
- Stage select's "No marked locations." in its place after the name.

## Done when

Each point above is answered in a comment here, what needs a change is filed as an issue of its own, and `CLAUDE.md`'s status line no longer names this issue.

## Comments

### 2026-12-16, code review (agent)

Left for the maintainer from the review of the four implementation commits; the plainly fixable findings are in the review fixes commit.

- **Two settings descriptions promise more than they do** (`match_announcement_settings.cpp`): Your location says "on a stage with marked locations", Opponents' location does not, and Starting locations says "Says where each player stands at GO", though it is silent off a marked stage and for anyone in the air. Read alone, either may sound broken on Final Destination. Recommendation: add the qualifier to both, Starting locations as "Says which marked location each player stands on at GO, as the two location rows set."
- **A label before "left" or "right"** ("P2 left", "CPU 1 left", "teammate P3 left") may be heard as the player leaving the match. A naming question for this play test, beside the tower's three names. Options: a comma after the label, as the pickup lines have ("P2, left"), or "left platform"; recommendation: judge it by ear here first.
- **`CLAUDE.md`'s "Docs" section names only `ACCESSIBILITY.md` and `CHANGELOG.md`**: `STAGES.md` is now a third player document, kept in step with the marks table and linking only by full URL, but only its status line names it. Left to you, as an edit to `CLAUDE.md`. Proposed: "Keep `ACCESSIBILITY.md`, and `STAGES.md` when a marked stage changes, in step ..." and "`ACCESSIBILITY.md`, `STAGES.md` and `CHANGELOG.md` link only by full URL".

### 2026-12-18, settings descriptions fixed (agent)

The first point of the review is fixed: Your location and Opponents' location now open with "On a stage with marked locations, says ...", and Starting locations says "Says which marked location each player stands on at GO, as the two location rows set." The play test can still judge them by ear.

### 2026-12-18, CLAUDE.md's Docs section (agent)

The review's third point is done as proposed: the Docs section now keeps `STAGES.md` in step when a marked stage changes, and names it among the player documents that link only by full URL.

### 2026-12-18, starting locations against a VS CPU (maintainer and agent)

Found in the play test: in Training both starting locations were said at GO, but in VS against a CPU only yours was, on every marked stage; the CPU's came only at its first landing on another marked floor. The cause: fighters can move as soon as GO appears (`fn_8016B7F8` turns their input on), but the announcer starts at the HUD coming on, when the GO graphic ends (`fn_8016B784`), about 39 frames later. A VS CPU has usually jumped by then, so it stood on no marked floor; Training's CPU stands still. Fixed: the announcer now remembers each player's last marked floor before the HUD comes on, and at GO says the floor each stands on or, off one, that remembered floor, kept through the air as a later location is (`MatchAnnouncer::remember_locations`). The maintainer heard it in VS against a CPU, and it works.

### 2026-12-19, play test results (maintainer)

Played with NVDA on the three marked stages against CPUs. Each point to judge:

- **Names and `STAGES.md`**: the names are understood and the stages are described well.
- **Chatter**: with more than two players the announcements are indeed chatty, but that is what the switches are for: a player turns off Opponents' location, for example in Multi-Man Melee, or only Starting locations. No change.
- **Timing**: the announcements come fast enough after a landing.
- **Pokémon Stadium**: silent while transformed and back on its return, as expected.
- **Stage select**: "No marked locations." after the name is fine.
- **A label before "left" or "right"** (the review's naming question): not confusing; clear from context. No comma or "left platform" needed.

Nothing needs a change, so no issue is filed. Online was not played: the feature only reads the snapshot the match announcements already read online, and speaks nothing a peer would hear.
