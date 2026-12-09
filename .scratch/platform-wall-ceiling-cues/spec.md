# Platform, wall and ceiling cues

Status: agreed 2026-12-09 (design conversation with the maintainer)

The maintainer agreed:

- Four new match cues about the stage around you: the **platform cue** (you stand on a platform you can drop through), the **platform-above cue** (a floor straight above you that a jump passes up through), the **ceiling cue** (solid stage straight above you that stops a jump) and the **wall cue** (a wall beside you).
- Above you, only the nearest thing straight above your centre counts: a ceiling plays the ceiling cue, a floor you could jump up through the platform-above cue, never both.
- The above cues and the wall cue sound on the ground and in the air, the stage's underside included; the platform cue only while you stand on a platform.
- Distance is the volume's job; the wall cue pans as the ledge warning does.
- Placeholder sounds made by code for now, which a file from `resources/a11y/` can replace later.
- Each cue on by default, with the usual switch, volume and Preview rows; every distance, level and hold a tuning value in `a11y.ini`, tuned by ear.

The sounds and every value are a first proposal for the play test to judge.

## Goal

A blind player always knows where they stand among the stage's surfaces: that a down press would drop them through the platform underfoot, that a jump from here would land on a platform above or bang into a ceiling and how far up either is, and that a wall is beside them and how near. Each cue has its own switch and volume, and the values behind them can be tuned by ear in `a11y.ini`.

Builds on the match cues (`.scratch/match-cues/spec.md`) and their floor tests (ADR-0006). Vocabulary is `CONTEXT.md`: platform, ceiling, wall, platform cue, platform-above cue, ceiling cue, wall cue, cue, gap warning, ledge warning, position cue, tuning value. What the game knows about the stage is in `docs/a11y/gameplay-state.md`, "How a stage is modelled" and "Questions the stage can answer"; the cue engine and the match cues are in `docs/a11y/cues.md`.

## Scope

In:

- **The four cues**, in every match where the other match cues sound: VS, Special Melee, Training, single-player modes and online play.
- **The snapshot's new facts**: what is nearest straight above you, and the nearest wall each side at your body's height.
- **The settings rows and tuning values**, and the previews.
- **Drive scripts** on the test stages (below) and the docs.

Out, each a later issue if the play test asks for it:

- **Platforms off to the side**: a wider search that finds platforms near you, not only straight above, panned towards them. A position cue for platforms, a bigger feature (option (c) of the conversation's question on "straight above").
- **Your jump reach**: whether the platform or ceiling above is within this character's jumps, from the fighter's jump speed, gravity and jump count. Left out because it ignores up-specials and wall jumps; the distance is fixed units for every character.
- **A platform over nothing**: the platform cue sounding different where dropping through would land you on nothing (Yoshi's Story's side platforms past the main floor, Randall, Kongo Jungle's left platform). The ledge warning already covers a platform's deadly ends, and the gap warning starts the moment you drop into nothing.
- **Your position cue's tick changing on a platform**, an alternative to the platform cue's own voice that adds no layer.
- **Anything beyond the nearest surface above**: a ceiling higher up past a platform says nothing until you stand on that platform.

## What the game gives us

Found by reading the decomp and a probe of all 29 VS stages' collision lines on 2026-12-09 (debug matches, temporary logging, removed).

### The casts

- **`mpCheckFloor`** (`src/melee/mp/mplib.c`), as the gap and ledge warnings use it: a cast from A to B against every floor, platforms included, returning the hit nearest A. It finds only floors crossed from above, so a cast up from you finds nothing; to find the nearest floor above you, cast down from above towards you and repeat from just under each hit until none is left: the last hit is the nearest.
- **`mpCheckCeiling`**, **`mpCheckLeftWall`** and **`mpCheckRightWall`**: the same kind of cast against ceilings, `LeftWall` lines (on the fighter's right) and `RightWall` lines (on the fighter's left), each returning the hit nearest A with its line and flags. The CPU players use all three (`ftCo_0A01.c`, `ftcpuattack.c`).
- **ADR-0006 covers them**: they mark and unmark joints as `mpCheckFloor` does, so called from the tick hook, outside the fighters' update, they leave nothing changed. Called anywhere else they would be wrong.
- **A platform has no ceiling.** A platform is one floor line with `LINE_FLAG_PLATFORM` and no ceiling line under it, so a ceiling cast passes straight through it, as a jump does. Solid stage above you has a real ceiling line under its floor.
- **The collision box** (ECB): `coll_data.ecb` gives its top, bottom, left and right points as offsets from `cur_pos`. In the air its bottom rides above the feet (`gameplay-state.md`, "Is there ground below?").
- **States**: hanging on a ledge is `motion_id` 252 and 253; dropping through a platform is `Pass` (244), with the platform named in `coll_data.floor_skip`.

### The stages

From the probe (counts are in its summary, kept out of the repo; the notable shapes below).

- **The tournament stages** (Battlefield, Final Destination, Dream Land, Fountain of Dreams, Yoshi's Story, Pokémon Stadium's base form) and both Kongo Jungles have every wall and ceiling on the stage's underside: there the wall and ceiling cues speak only while you recover from below.
- **Walls you walk into**: Onett's Drugstore (its right face at x -60.8 rises 44 units from the street and 22 above the awning where player 1 starts, 13 units to the left), Princess Peach's Castle's tower (steps of 24 and 21 units at x ±20.7 and ±9.3), Fourside's central tower, Hyrule Temple's pillar and its 6 to 10 unit steps, Green Greens' block stacks, Venom's decks.
- **Ceilings you jump into**: Yoshi's Island's two rows of blocks, 34 above the main floor, one straight above player 1's start (turn blocks: hit from below, they lose their collision for about 5 seconds); Mushroom Kingdom's block rows, 34 and 25.5 above the floor; Hyrule Temple's overhang (34 above a slope) and cave (42 to 44); Great Bay's left slab (22 above the lower floors); Corneria's ship over its platforms.
- **A platform straight above another**: Kongo Jungle's two-tier trees (about 31 apart), Onett's centre, Hyrule Temple, Yoshi's Island 64. **Platforms over solid floor** that is not the main floor: Onett's roofs, Hyrule Temple.
- **Moving and switching platforms**: Randall on Yoshi's Story, Princess Peach's Castle's rising side platforms, the Great Bay turtle, Corneria's and Venom's ships and Arwings, the scrolling stages. Line positions and presence are read fresh each tick, as the ledge warning's are.
- **A floor you can jump up through but not drop through**: Fourside's UFO, plain floor lines with no platform flag and no ceiling under them.

### The fork's side

- **The match snapshot** (`A11yMatchState`, `a11y_game_match_state` in `game_access.c`) already holds the floor below you and its ends; the new facts go beside them, filled the same way, each line id checked against the line count.
- **The cue engine** has room: `kMaxVoices` and `kMaxCues` are 32 each. The new cues need a voice each, two for the wall cue, and their preview twins.
- **The ledge warning** (`ledge_warning.hpp`) has the mapping the wall cue copies: pan from full side at the warning distance towards the centre down to a pan floor at the edge, gain from a level floor to full, two voices alternating so pulses on both sides never land together.

## Decisions

### How the fork attaches

- **No new hooks.** Everything is read from `pc_a11y_match_tick`, in the match snapshot, with the game's own casts called there between ticks (ADR-0006).
- **It reads, never writes.** Online it stays in step with a base port peer, as the other match cues do, and is silent while a rollback re-runs ticks.

### What is above you

- **The nearest thing straight above your centre decides**, searched up to the farther of the two above cues' ranges:
  - the nearest ceiling, by a ceiling cast straight up from the top of your collision box;
  - the nearest floor above you, by repeated floor casts down towards your feet (above, "The casts"), platforms and bare floors alike;
  - whichever is nearer wins. A ceiling plays the ceiling cue, a floor the platform-above cue, and the other is silent. A floor exactly level with a ceiling is the ceiling's (it is the top of solid stage).
- **A floor above you counts** whether or not it has the platform flag: Fourside's UFO is jumped up through and landed on like a platform.
- **The distance is how far you must rise**: from the top of your collision box to a ceiling, from your feet to a floor's surface. So one volume means the same rise for both cues.
- **Right after dropping through** a platform it is straight above you, and the platform-above cue sounds and fades as you fall: true, and a jump would bring you back.
- **A hold**, as the gap warning's: once something above stops being found, its cue sounds on for a few ticks at its last level, so drifting back and forth under a platform's end does not stutter. Something found again within the hold takes over at once. The other above cue taking over ends the hold.

### What is beside you

- **The nearest wall each side** within the wall cue's range, by wall casts sideways from your body: from two heights across your collision box, low and high, so a waist-high step and a head-high overhang both count; the nearest hit of the two is that side's.
- **Every wall line counts**, those rising from a floor and those of the stage's underside alike.

### The platform cue

- **Sounds all the while you stand on a platform**: on the ground, and the floor under your feet has the platform flag. A down press would drop you through.
- **A quiet, slow pulse, centred**, at a fixed pace and level (tuning values).
- **Silent** in the air, dropping through, and with the usual silences (below).

### The platform-above cue and the ceiling cue

- **Each sounds while the nearest thing above is its kind**, within its own range, on the ground and in the air.
- **Gain** rises linearly from a level floor at the cue's range to full at no distance; centred; a fixed pace. Distance is the gain's alone.
- **Ranges and levels** are each cue's own tuning values, in world units.

### The wall cue

- **The ledge warning's mapping**: a voice per side, `wall left` and `wall right`, pan fully to the side at the cue's range moving towards the centre as you close in and stopping at a pan floor at the wall; gain rising from a level floor at the range to full at the wall; both linear in the distance. The two voices alternate as the ledge warning's do.
- **On the ground and in the air**, the stage's underside included.
- **Silent while you hang on a ledge**, where the stage's side is always beside you; the gap warning sounds through the hang.
- **Beside the ledge warning**: where a floor ends at a wall, as at Princess Peach's Castle's tower, the ledge warning is silent and the wall cue speaks.

### The silences

All four are cues about you: silent outside a match, while paused, before GO and while you are out (`you_in_play`). They stop with the rest while the port menu is open.

### The sounds

Placeholders made by code (`cue_sounds.cpp`), each in a register of its own, apart from the existing cues' (your tick at 750 Hz and up, the opponent's pulse at 200 Hz and up, the ledge chord at 660 and 880 Hz, the gap hum at 120 Hz):

- **The platform cue and the platform-above cue**: one soft, woody family (a short, damped tone), the platform-above cue higher, the platform cue lower.
- **The ceiling cue**: a duller, muffled thud, so "can pass" and "blocked" differ in kind, not only pitch.
- **The wall cue**: a noise-based knock, clearly not the ledge warning's chord: a wall is safe, a ledge deadly.

A file in `resources/a11y/` can replace any of them later, as the item cues' did.

### The settings rows

- **Cue and sound settings**: each cue registered with `add_cue`, in the order platform cue, platform-above cue, ceiling cue, wall cue, after the ledge warning's rows: its switch (on by default), volume and Preview; its boost a tuning value.
- **Tuning values**: each cue's range, level floor and pace; the above cues' hold; the wall cue's pan floor. A value the play test finds to be a matter of taste can become a shown setting then.

### The previews

- **Platform cue**: a few pulses at its pace and level.
- **Platform-above cue** and **ceiling cue**: a few pulses rising from the level floor to full, as something coming near.
- **Wall cue**: a wall nearing on the left, then on the right, as the ledge warning's preview.

## Test stages

- **Platform cues**: Battlefield (single platforms), Kongo Jungle (one platform straight above another).
- **Wall cue**: Onett (the Drugstore's wall from the awning and from the street), then Princess Peach's Castle (the tower's steps).
- **Ceiling cue**: Yoshi's Island (the block row straight above the start; no attack upward, which would switch the turn blocks off), then Mushroom Kingdom (two heights).
- **Hyrule Temple**: a closing play test of everything together; it has every feature, but none near the start.

The debug match switch reaches each (`MELEE_DEBUG_VS_STAGE`: Battlefield 31, Kongo Jungle 5, Onett 9, Princess Peach's Castle 4, Yoshi's Island 16, Mushroom Kingdom 19, Hyrule Temple 14), as `tools/a11y/match_ledge_battlefield.drive` shows.

## Open questions for the play test

1. **The mix.** Recovering under a stage can now play the gap warning, the ceiling cue, a wall cue and the position cues together. Is it readable, or should something yield?
2. **The platform cue's presence.** Is a constant pulse while on a platform welcome, or tiring? The alternatives are in Scope, Out.
3. **Volume alone for distance.** Is the gain's range wide enough to judge a ceiling's height, or does it need pitch or pace too?
4. **A platform over nothing** (Scope, Out).
5. **Straight above only.** Does the cue starting exactly at a platform's end suffice, or is a wider search wanted?
