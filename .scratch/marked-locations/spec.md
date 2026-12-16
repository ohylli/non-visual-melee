# Marked locations

Status: agreed 2026-12-16 (design conversation with the maintainer)

The maintainer agreed:

- **Marked locations**: named parts of a stage, each one or more whole floors, kept short because the name alone is heard mid-fight.
- **Location announcements**: when a fighter comes to stand on a floor of a different marked location, by landing or walking, that fighter's voice says its name: your voice for you, the opponents' voice for everyone else, with a player label when the match started with two or more others.
- **Three switches** in Match announcement settings, all on by default: Your location, Opponents' location and Starting locations (each fighter's location at GO).
- **Three stages to start with**: Battlefield, Pokémon Stadium (its neutral form only) and Princess Peach's Castle. The rest are added later.
- **Stage select** says "No marked locations." for a hovered stage that has none.
- **A stage document**, `STAGES.md`, packaged as `stages.html` beside the guide, describes each marked stage and what each of its names covers.

## Goal

A blind player knows the stage's structure and where every fighter is on it: which floor they themselves stand on, and which floor each opponent lands on, in a word or two, without having to read it from the position cues' pan and pitch. The names are short, the announcements only come with a change, and each side can be switched off.

Builds on the match announcements (`.scratch/match-announcements/spec.md`) and the voices (`.scratch/voices/spec.md`, ADR-0008). Vocabulary is `CONTEXT.md`: marked location, location announcement, starting location, match announcement, voice, player label, platform, stage select's stage tile. What the game knows about floors is in `docs/a11y/gameplay-state.md`, "How a stage is modelled" and "Questions the stage can answer".

## Scope

In:

- **Location announcements** for every player with a HUD panel, in every mode where a marked stage is played: VS, Special Melee, Training, single-player modes and online play. The marks belong to the stage, not the mode.
- **The marks** of Battlefield, Pokémon Stadium's neutral form and Princess Peach's Castle.
- **The three settings rows.**
- **Stage select's note** on the hovered tile.
- **`STAGES.md`**, its packaging, and `ACCESSIBILITY.md`'s list of marked stages.

Out, each a later issue if play asks for it:

- **The other stages.** Each is a small change once the first three are in: its floors measured, names agreed, a section in `STAGES.md`.
- **Pokémon Stadium's other forms**: Fire, Grass, Rock and Water stay unmarked, and location announcements are silent while the stage is transformed.
- **Locations in the air.** A location is a floor, so nothing is said while a fighter is in the air, hangs on a ledge or stands on the respawn platform.
- **"Off stage"** for an opponent with no floor below them, the most likely later addition. Your own gap warning already covers you.
- **Splitting one floor** into several locations (a wide main floor's left, centre and right).
- **The Castle's switch blocks** other than the red bridges, which are part of the roofs (below): the red brick blocks, the green block row and the green platforms stay unmarked.
- **Stage select's other lines**: Random's roll and the stage said when the rules skip stage select get no note.

## What the game gives us

Measured on 2026-12-16 with temporary logging in the tick hook, debug matches with four CPUs (`MELEE_DEBUG_VS=cpu4`), removed afterwards. Coordinates are world units, the main floor at y = 0 (Peach's Castle's roof excepted), a floor line's v0 its left end.

### Floors and how a fighter stands on one

- **A floor line's id is stable**: `mpLibLoad` copies the stage file's lines in disc order and nothing renumbers them, so a line id names the same floor in every run of one disc. Lines move, switch on and off and change kind, but their ids stay (`gameplay-state.md`, "Joints and moving geometry"). Not checked across disc versions (below, "Open questions").
- **The floor under a fighter** on the ground is `coll_data.floor.index`; read it only while `ground_or_air` is `GA_Ground`, since it keeps its last value in the air (`gameplay-state.md`, "How far to the edge?"). No cast is needed.
- **Joined lines**: a surface of several floor lines joined end to end is walked across, so a fighter can pass from one line to the next without leaving the ground. A mark is a set of line ids, so whether two joined lines share a name is the mark's choice.

### Battlefield (`GrKind` 36, `StKind` 31)

23 lines, one joint, nothing moves.

| Location | Lines | x | y |
|---|---|---|---|
| main | 0 (left end, ledge), 1 (middle), 5 (right end, ledge) | -68.4 to 68.4 | 0 |
| left | 2 (platform) | -57.6 to -20 | 27.2 |
| right | 4 (platform) | 20 to 57.6 | 27.2 |
| top | 3 (platform) | -18.8 to 18.8 | 54.4 |

Debug match starts: slot 0 main, slot 1 top, slot 2 left, slot 3 above right.

### Pokémon Stadium, neutral form (`GrKind` 16, `StKind` 3)

136 lines, 8 joints. Neutral has joints 4 and 6 on.

| Location | Lines | x | y |
|---|---|---|---|
| main | 51, 52 (left end pieces, ledge, joint 6), 34 (middle, joint 4), 53, 54 (right end pieces, ledge, joint 6) | -87.75 to 87.75 | 0 |
| left | 35 (platform, joint 4) | -55 to -25 | 25 |
| right | 36 (platform, joint 4) | 25 to 55 | 25 |

Debug match starts: slots 0 and 1 on left and right, slots 2 and 3 on main near its ends.

**A transformation** (Water seen live, about 68 s in): the neutral platforms sink first, then line 34 and the platforms sink below the floor while the new form's lines rise; joint 4 switches off, so lines 34, 35 and 36 are gone, and the new form's floors join the end pieces 51 to 54 into a new main surface. The return runs the other way, joint 4 back on and line 34 level at 0 again at its end. With the base port's Hazardless option (`pc_is_frozen_stadium_enabled()`) the stage stays neutral.

**The stage's state** (`gameplay-state.md`, "Stages that move"): part 2's `u.stadium.xDE` is the form (5 neutral) and changes as a transformation begins, while the neutral layout still stands; `xDC` is the phase (0 waiting, 1 loading, 2 and 3 the big screen's preview, 4 the old layout sinking, 5 the new one rising, 6 tidying).

### Princess Peach's Castle (`GrKind` 2, `StKind` 4)

51 lines, 15 joints. The stage is the castle's roof, its flat parts at y = 84.25.

| Location | Lines | x | y |
|---|---|---|---|
| left | 3 (ledge), 4 (slope), 5 (flat roof); with the red switch, 23 and 24 (the bridge) | -96.36 to -20.71 (the bridge to -108.75) | 68.29 up to 84.25 |
| left step | 6 (the tower's left shoulder, sloped) | -20.7 to -9.3 | 108.15 to 113.57 |
| tower | 7, 8, 9 (the tower top) | -9.3 to 9.3 | 133.76, peaking at 137.48 |
| right step | 10 (the right shoulder) | 9.3 to 20.7 | 113.57 to 108.15 |
| right | 11 (flat roof), 12 (slope), 13 (ledge); with the red switch, 25 and 26 | 20.7 to 96.33 (the bridge to 108.75) | 84.25 down to 68.29 |
| left lift | 14 (platform, joint 4) | -80.81 to -63.19 | rests at 106.1, rises to about 137 |
| right lift | 15 (platform, joint 5) | 63.19 to 80.81 | the same |

- **The tower's floors** are separated by walls a jump must clear: 24 units from the roof to a shoulder, about 20 from a shoulder to the top.
- **The lifts** rise while a fighter stands on one and sink back after it is left, a cycle of about 6 to 7 seconds; they are always present.
- **The red switch** (joints 11 to 14, about 21 seconds): a brick block above each flat roof (lines 21 and 22, unmarked) and a bridge each side, lines 23 (platform) and 24 on the left, 25 and 26 on the right, at the flat roof's height, continuing it outwards past the ledge. The bridges join the flat roofs, so they are marked as part of left and right.
- **The green switch** (joints 6, 7, 9, 10): a block row off the castle's left side (lines 16 and 17) and a platform each side of the tower at tower-top height (lines 19 and 20); unmarked.
- **Never seen**: lines 0, 1, 2 and 18 (joints 0, 1, 2, 8); unmarked.

Debug match starts: slots 0 and 1 on the lifts, slots 2 and 3 on the flat roofs.

### The fork's side

- **The HUD snapshot** (`a11y_game_match_hud` in `game_access.c`, `A11yMatchHudPlayer`) covers every slot with a panel, but holds no position or floor; the match snapshot (`a11y_game_match_state`) holds positions for you and the nearest opponent only, and is empty when there is no "you". So each player's floor goes into the HUD snapshot, which the match announcer already reads.
- **The voices' subjects** (`speech.hpp`): a player's slot for damage and stocks, `pickup_subject(slot)` for pickups. A location line is about a different subject, so it needs a range of its own: a newer location replaces one still waiting, and it never replaces a damage, stock or pickup line, nor they it.
- **The announcer** (`MatchAnnouncer` in `match_announcer.cpp`) has the voice choice (`Player::voice()`), the label rule (decided at GO), the teammates switch, and the start at GO, which takes everyone's figures as already said.
- **Stage select** (`sss_speech.cpp`) composes a tile's line from the stage's name and its description (`sss_names.cpp`), keyed by `A11yStage` (`stage_kinds.h`, the `StKind` mirror). The marks are keyed by the stage the match is played on; one table serves both, through the `StKind` the three stages have.

## Decisions

### How the fork attaches

- **No new hooks.** Everything is read from `pc_a11y_match_tick` through the HUD snapshot, with each slot's main fighter's ground state and floor line, the stage's `GrKind`, and Pokémon Stadium's form and phase.
- **It reads, never writes**, and is silent while a rollback re-runs ticks, as every match announcement is.

### The marks

- **A table keyed by stage**, each entry a list of marked locations, each a name and its floor line ids, as in the tables above. Fork-owned, like the other string tables.
- **By `GrKind`**, so a stage's marks hold in every mode that plays it. A single-player variant with its own `GrKind` is a different stage, unmarked until marked.
- **A line id checked against the line count**, as every fork read of lines is.

### A fighter's location

- **On the ground on a marked floor**: that floor's location.
- **On the ground on an unmarked floor**: the fighter keeps their last location, and nothing is said. Stepping onto a switch block and back onto the same roof says nothing.
- **In the air, hanging on a ledge, on the respawn platform**: unchanged, nothing said.
- **Knocked out** (the HUD snapshot's `out`): the location is forgotten, so the first marked floor after the respawn is said, even the one the fighter was knocked off.
- **Pokémon Stadium transformed**: from the moment the neutral layout starts to sink until it has fully risen again, every fighter's location is forgotten and nothing is said. When neutral stands again, each fighter standing on a marked floor has their location said at once, since it differs from none. Which phase and form values bound this is the issue's to settle from a live run (the measured timeline above).

### The announcement

- **When**: on the tick a fighter's location changes to a different marked location, by landing or by walking across a join. No settle time: a newer location replaces one still waiting in that voice, so fast platform hopping ends on the latest floor rather than a backlog.
- **The words**: the location's name alone ("top"), with the player label first when the match is labelled ("P2 top", "teammate P3 left"), by the match announcements' rule. Your own lines are never labelled.
- **The voice**: yours in your voice, everyone else's in the opponents' voice; teammates only with the Teammates switch on.
- **Who**: every player with a HUD panel, the match announcements' rule; with no "you" (four CPUs) everyone is in the opponents' voice, labelled.
- **Online**: said at once, as stocks and pickups are; a rollback could rarely undo a landing already said.

### At GO

- **Starting locations**: at GO each followed player's location is said, if they stand on a marked floor, in their voice. Lines for a side whose own switch is off stay unsaid.
- **With Starting locations off**: the locations at GO are taken as already said, as the damage and stocks are, so the first announcement is the first change.
- **A fighter not yet on a marked floor at GO** has their first marked floor said as an ordinary change.

### The settings rows

- **Match announcement settings**, after Opponents' stocks: **Your location**, **Opponents' location**, **Starting locations**, each a switch, on by default, with a one-line description in a player's words.

### Stage select

- **The hovered tile** of a stage without marked locations says "No marked locations." after the stage's name, before its description. A stage with marks adds nothing; `STAGES.md` lists them.
- **Locked tiles, Random's roll and the stage said when the rules skip the screen** get no note.

### The stage document

- **`STAGES.md`** at the repo root, packaged as `stages.html` by `tools/a11y/make_documents.py` beside `readme.html` and `changelog.html`, in every zip the CI makes.
- **A heading per marked stage**, in the order they were marked; under it a short description of the layout in plain words, left to right and bottom to top, then each marked location with what it covers ("tower: the top of the castle's central tower"). No coordinates. Only marked stages.
- **`ACCESSIBILITY.md`** says what location announcements do, lists the marked stages, and links `STAGES.md` by full URL. Its HTML copy is read from an unzipped folder, so the link is the GitHub URL, as the guide's other links are.

## Test stages

The debug match reaches each (`MELEE_DEBUG_VS_STAGE`: Battlefield 31, Pokémon Stadium 3, Princess Peach's Castle 4), with `MELEE_DEBUG_VS=cpu4` for moving opponents or `1` for an idle one and your own moves, as `tools/a11y/match_platform_battlefield.drive` shows. `MELEE_FROZEN_STADIUM` holds Pokémon Stadium neutral or lets it transform.

## Open questions

1. **Disc versions.** Line ids are stable for one stage file; whether a PAL disc or another NTSC revision has the same line order on these three stages is unchecked. A different order would name the wrong floors. The first player with such a disc tells, or the issue finds a cheap check (the marked lines' positions against the table).
2. **Chatter.** Whether the tower's three names on Peach's Castle, the opponents' lines in a four-player match, or starting locations every match grow tiring once the stages are known. The switches exist for the last two; the tower may become one location.
3. **Start points in a menu-started match.** The debug match puts slot k at start point k; whether a VS match from character select does the same is unchecked and only matters to the drive scripts.
