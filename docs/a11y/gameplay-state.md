# Gameplay state: what a match knows and where to read it

A primer for the work of making matches accessible. It describes what the game knows during a match and how to read it: the players' damage and stocks, where the fighters are, how a stage's ground, platforms, walls and ledges are modelled, what knocks a fighter out, and the items. It ends with candidate hook points and open questions. It does not decide what any of it should sound like.

Values marked as measured come from a probe run on 2026-10-05: temporary logging added to a debug match on Battlefield and Final Destination, driven by `tools/a11y/drive.py`, then removed. Later measurements name their date or drive script.

## Mental model

A match is a 2D game drawn in 3D. Every fighter, item and piece of ground lives on one flat plane: x runs left to right, y runs bottom to top, and z is always 0. The game advances in ticks of one sixtieth of a second, and every speed is in units per tick.

To the game, the stage is not a picture but a set of line segments: floors to stand on, ceilings, and walls. Some floors are thin platforms that can be jumped up through and dropped down through, and some floor ends are ledges a fighter can hang from. Around everything is a large invisible rectangle, the blast zone: a fighter whose position leaves it is knocked out and loses a stock (a life).

Each tick the game moves every fighter, tests it against the lines, and records the outcome in the fighter's own data: on the ground or in the air, which floor line it stands on, whether it touches a wall, whether it is balancing at an edge. After the tick the fork can read all of this, and can ask the stage its own questions ("is there a floor anywhere below this point?") through the game's collision library.

So making matches accessible is mostly reading: once a tick, look at each fighter, the stage and the items, notice what changed, and decide what is worth saying or sounding. The fork must never change any of it, because online play depends on both machines simulating exactly the same match.

## Engine terms in plain words

- **Tick** (or frame): one step of the simulation, 1/60 s. The game counts time in ticks, so a 30-tick timer is half a second.
- **World units**: the game's unit of distance. Final Destination's floor is 171 units wide and a fighter is roughly 10 to 20 units tall; [Sizes measured](#sizes-measured) has more.
- **GObj** (`HSD_GObj`): a generic game object with an update function the game calls each tick (see `native-menus.md`). Fighters, items and stage parts are all GObjs, each kind kept on its own linked list.
- **Player slot**: one of the match's six player positions (four for players, two spare), holding who plays, the character, the team and the score.
- **Fighter**: the character on the stage, a GObj whose data is `struct Fighter`. A slot usually has one fighter; Ice Climbers have two, and Zelda and Sheik keep their other form as a sleeping second fighter.
- **Motion state** (the decomp's `motion_id`; the Melee community says action state): what the fighter is doing this tick, as a number: standing, walking, jumping, falling, being hit, hanging on a ledge.
- **HUD** (heads-up display): what is drawn over the match: each player's percent, stock icons and the timer.
- **Knockback**: the push a hit gives; the higher the victim's percent, the farther it flies.
- **Hitstun**: the moment after a hit when the fighter cannot act. **Tumble** is the helpless fall after a strong hit (`DamageFall`).
- **Recovery**: getting back to the stage after being knocked off it, usually with the midair jump and then the up-special move (B with the stick up).
- **Teeter**: the wobble of a fighter stopped at the very end of a floor (`Ottotto` in the decomp, from the Japanese for "whoops").
- **Line**: one straight segment of the stage's collision geometry, with a kind (floor, ceiling, wall) and flags (platform, ledge).
- **Joint**: a group of lines tied to one part of the stage's 3D model, so the lines move when that part moves.
- **Raycast**: a test along a line segment for the first surface it crosses, such as "from here straight down, what floor do I hit first?".
- **Blast zone**: the rectangle outside which a fighter is knocked out. **Stock**: one life in a stock match.
- **Magnifying glass**: the bubble the game draws at the screen's edge for a fighter outside the camera's view.
- **Resimulation**: online, the re-running of recent ticks once a late input arrives (rollback, see `netplay.md`).

## Reading safely

The fork reads game state and never writes it, because rollback re-runs ticks and both machines must compute the same match (CLAUDE.md, "Online compatibility"). Gameplay reading brings traps of its own.

- **Getters are mostly safe.** Field reads and the small `ftLib_*`, `Player_Get*`, `itGet*` and `mpLine*` getters only read. `src/pc/slp.c`, the base port's replay recorder, reads almost every value in this primer once a tick and notes the helpers it had to avoid, so it is the first place to look.
- **Functions that act are not.** Anything that draws a random number (`HSD_Rand`, `HSD_Randi`) changes the simulation: `Stage_80224FDC` (a random item spawn point) and `it_8026C75C` (a random item pick) are examples. Functions that compute a score into a cache, such as `gm_GetMatchEndPlayerScore`, write.
- **Stage raycasts belong between ticks.** They set and clear temporary flags in the collision data; see [Is there ground below?](#is-there-ground-below-over-a-gap).
- **Line ids need a guard.** A line id of -1 means "none". The collision library checks ids only in debug builds, so on the PC passing -1 reads outside the array. Check every id before passing it on. The game's own presence test, `mpLib_80054ED8(id)`, answers false for -1 and for a disabled or hidden line, but loops forever on an id past the end of the array.
- **Bitfields need the game's layout.** `Fighter`, `Item` and the match rules hold bitfields. A fork C file that reads them must be compiled the way `game_access.c` is (`-mno-ms-bitfields`, set in `a11y.cmake`), or every field after the first bitfield is read from the wrong place.
- **Disc structs need GCC.** Structs loaded from the disc (`DISC_STRUCT`, the stage's `MapCollData` among them) are big-endian, read right only through GCC's `scalar_storage_order`; under clang they read byte-swapped. Read them in `game_access.c`, which `a11y.cmake` has GCC compile on every platform, not in C++.
- **Some fields are written by drawing, not by the simulation.** The offscreen flag (`x221F_b0`, `ftLib_IsOffscreen`) is set while the frame is drawn, so it can lag the simulation by a tick.
- **Online, a tick can be a guess.** While `pc_net_resim()` is true the game is re-running old ticks and the fork stays silent. A tick played for the first time may also be predicted: the peer's input for it has not arrived yet, the game guessed, and a later rollback can rewrite it. A hit announced from a predicted tick may turn out never to have happened. slp.c holds each tick's data until the tick is confirmed; speech will have to choose between reacting at once and waiting a few ticks for certainty.

## When to read: after the fighters move

The match's tick runs in `gm_RunSimTick` (`src/melee/gm/gmscene.c`), in this order:

1. The scene's per-tick function, `gm_Scene_Vs_OnFrame` for a VS match (`src/melee/gm/gmvs.c`): timer, pause and match-end logic.
2. `HSD_GObj_RunProcs()`: every GObj's update, which moves the fighters and settles collisions, damage, deaths, items and stage parts.

So code at the start of `gm_Scene_Vs_OnFrame` sees the previous tick's finished state, and code right after `HSD_GObj_RunProcs()` sees this tick's. The base port's replay recorder already sits around that call (`pc_slp_tick_begin` and `pc_slp_tick_end`). `pc_slp_tick_end` receives a bitmask with one bit per GObj list, set for each list the game held still that tick. When the fighters' bit (`1 << HSD_GOBJ_PLINK_FIGHTER`) is set, the fighters did not move: the game is paused, frozen on the GAME! that ends a match, or skipping a tick in a slow-motion mode.

The match scene (`GS_VS`) is shared by VS, Classic, Target Test and more (`native-menus.md`, "Scenes"); Training has its own per-tick function, `gm_Scene_Training_OnFrame`.

### The tick hook

The fork's hook is there: `pc_a11y_match_tick(held_mask)`, right after `pc_slp_tick_end`, with the same mask. It runs in every scene that ticks, menus included, and again for each tick a rollback re-runs, which `hooks.cpp` keeps silent. `a11y_game_match_state` (`game_access.c`) reads the match from it into a snapshot, and the match cues work from that (`cues.md`). In the Training scene it also hands the Training menu to its reader, with the cues on or off (`native-menus.md`, "The Training menu in detail"), and on results it hands the results scene to its reader (`native-menus.md`, "Results in detail"). In every scene it reads the HUD for the match announcements ([The HUD](#the-hud)), which the scene hook resets, each match being a scene of its own. It reads the Home-Run Contest's meter and state the same way ([The Home-Run Contest](#the-home-run-contest)). Whether a match is on is the snapshot's to say: the local player's slot must have a fighter, and that fighter must be on the live fighter list, which is empty outside a match. The second test keeps a slot's pointer from being followed should it outlive its fighter; the player slots are static and survive every scene.

### Pause, freezes and slow motion

The fighters' bit in the held mask does not tell a pause from slow motion, and misses one pause altogether. The game keeps a direct record: a pause word (`gm_80479D58.unk_10.x0`, read with `gm_801A4624()`; `gm_GetDbPauseFlag(bit)` tests one bit), from which `gm_RunSimTick` derives the mask's paused part. Its bits:

| Bit | Set by | Holds the fighters |
|---|---|---|
| 0 | the debug pause (debug builds only) | no, but stops the tick |
| 1 | a VS pause (`gm_DoPauseChecksAndRoutine`) | yes |
| 2 | a Training pause: the Training menu is open | no: the fighters' own update stands still on it (`fighter.c`) |
| 3 | the pause camera | yes |
| 4 | the GAME! or TIME! freeze | yes |
| 5 | a single-player mode's score tally | yes |
| 6 | an event's scripted freeze | yes |

Slow motion (Training's speeds, Slo-Mo Melee, events with a game speed below 1) works differently: the frame timer (`lb_80019880`) runs the simulation on fewer ticks, and a tick it skips holds every GObj list, the fighters' included, with the pause word clear. Measured in Training at half speed, every other tick was held.

So "the match is held still on purpose" is the pause word being nonzero (`A11yMatchState.paused`), and a held mask with a clear pause word is a skipped tick of slow motion. Measured: a VS pause set 0x2 and held the fighters, the GAME! freeze after a last stock 0x10 and held them, and Training's menu set 0x4 with no list held.

### Before GO

The fighters tick from the match's first frame, but their input stays off (`fp->input_disabled`) until GO (`fn_8016B7F8` calls `ftLib_EnableAllInput`). In the debug VS match the fighters stood in `Entry` (322) for about 1.4 seconds before input came on; Training has no Ready and GO, and its fighters' input is on from the start.

## Players and fighters

### Player slots

`StaticPlayer player_slots[6]` (`src/melee/pl/player.c`) holds one row per slot, read through `Player_*` getters:

- `Player_GetPlayerSlotType(slot)`: `Gm_PKind_Human` 0, `Gm_PKind_Cpu` 1, `Gm_PKind_Demo` 2 (the computer players of the title screen's demo), `Gm_PKind_NA` 3 for an empty slot, `Gm_PKind_Boss` 4 (Master Hand and the like).
- `Player_GetPlayerCharacter(slot)`: the `CharacterKind`, the numbering character select uses and the fork already names in `css_names.cpp`.
- `Player_GetTeam`, `Player_GetCpuLevel`, `Player_GetPadPort` (the controller port).
- `Player_GetStocks`, `Player_GetDamage`, `Player_GetFalls`, `Player_GetKOsByPlayerIndex(slot, victim)`, `Player_GetSelfDestructs`.
- `Player_GetEntity(slot)`: the slot's active fighter GObj. `Player_GetEntityAtIndex(slot, 1)` is the second one: Nana for Ice Climbers, the inactive form for Zelda and Sheik.

### Fighters

`GET_FIGHTER(gobj)` (`src/melee/ft/inlines.h`) gives the `struct Fighter` (`src/melee/ft/types.h`). Its identity fields:

- `kind`: a `FighterKind`, a different numbering from `CharacterKind` (Mario is 0, Link 6).
- `player_idx`: the slot.
- `is_sub_fighter`: set on Nana.
- `is_sleeping`: set on a fighter out of play, such as the inactive form of Zelda and Sheik, or a fighter between death and respawn.

There are two ways to walk the fighters: the fighter list, `HSD_GObjPLinkHead[HSD_GOBJ_PLINK_FIGHTER]` and each `->next`, which also meets the sleeping forms and the dead, so filter on `is_sleeping`; or by slot, as slp.c does, taking each slot that is not empty, its `Player_GetEntity`, and Nana.

Zelda and Sheik swap which fighter is active when transforming, and `Player_GetEntity` follows the swap. Ice Climbers (Popo, the lead climber, and Nana, the partner) share one slot, one stock count and one HUD percent (Popo's), though each climber has a percent of its own.

### Which fighter is the player's

Offline, the player on controller 1 is the slot whose pad port is 0. Online, `pc_net_local_player()` (`src/pc/net.c`) returns the local controller port (0 for the host, 1 for the guest), and a VS match puts slot n on port n, so the local fighter is the human slot whose `Player_GetPadPort` equals it.

## Damage percent

- **On the fighter**: `fp->dmg.x1830_percent`, a float, clamped to 999. `ftLib_GetPercent(gobj)` returns it as a whole number.
- **On the slot**: `Player_GetDamage(slot)`, the active fighter's percent as a whole number. The HUD (`ifStatus_802F5B48`, `src/melee/if/ifstatus.c`) reads this every tick without delay, so it is what a sighted player sees.
- **Where it rises**: every hit goes through `Fighter_TakeDamage_8006CC7C(fp, amount)` (`src/melee/ft/fighter.c`), which adds the damage, clamps it, copies it to the slot and records statistics. It is the natural hook for "took damage, and how much", though in a few states it is called without adding anything. A few other things call it directly too, such as damage over time while off screen. It is not told who hit; the last attacker's slot is `fp->dmg.x18c4_source_ply`, 6 meaning none.
- **Where it falls**: healing items lower it a point per tick (`fp->dmg.x18F0` counts the remaining healing down in `fighter.c`), Ness absorbing energy lowers it, and a knockout resets it. These bypass the damage function, so a complete "percent changed" signal comes from comparing the percent with last tick's.
- **Stamina mode** counts hit points down instead: `Player_GetMoreFlagsBit2(slot)` is set in stamina mode, and `Player_GetRemainingHP(slot)`, the stamina minus the damage, is what the HUD shows then.

Measured: a hit raised Link's percent by 3.0 on the tick it landed, and a thrown Proximity Mine took it from 5.0 to 33.0 in one tick.

## Stocks, KOs and respawns

### The knockout

`ftCo_800D3158` (`src/melee/ft/ft_0D31.c`) runs for every fighter each tick right after it moves. It compares the fighter's position with the four blast zone edges and starts a dead state when one is crossed.

- The left, right and bottom edges always knock out.
- The top edge knocks out only a fighter that is on the ground, frozen in ice (or Jigglypuff flying off after its shield breaks), or flying upward from a hit faster than a threshold from the game's data (`p_ftCommonData->x4F0`). A fighter jumping or floating up on its own passes through safely.
- A top knockout is usually a star KO (the fighter flies into the background) or, at random, a screen KO (it hits the camera).

The dead states are motion states 0 to 10 (`DeadDown`, `DeadLeft`, `DeadRight`, `DeadUp`, then the star and screen variants), all caught by `ftLib_IsDead`.

### The stock loss

`ftCo_800D34E0` takes the stock, credits the knockout to the last attacker or counts a self-destruct, and zeroes the slot's percent. It takes a stock only in modes that count them: stock matches (`gm_8016B094()`) and modes such as Multi-Man Melee (`gm_8016B0E8()`). It takes one only for the slot's active fighter, so Nana and the inactive Zelda or Sheik cost nothing. It runs on the knockout tick for side and bottom knockouts, and at the end of the animation for star and screen KOs. It is the natural hook for "lost a stock, knocked out by whom". The last attacker is the same `fp->dmg.x18c4_source_ply`.

Stocks left: `Player_GetStocks(slot)`.

### Respawn

When the dead animation ends, the fighter sleeps (state 11, `is_sleeping` set), then appears on the respawn platform above the stage (`Rebirth`, 12), which descends and waits (`RebirthWait`, 13) until the player moves or time runs out. `ftLib_IsRebirth` covers both. The match's opening entrance is `Entry` to `EntryEnd` (322 to 324, `ftLib_IsEntry`).

Measured on Battlefield: walking off the left edge, Link fell and entered `DeadDown` at y = -110.4 (the bottom edge is at -108.8), and his stock count dropped from 2 to 1 on that same tick. Player 1's respawn platform appeared at (12.8, 135.1) and waited 246 ticks, about four seconds; each player has a respawn point of its own.

A player who loses the last stock sleeps like any other dead fighter, except after the knockout that ends the match: the GAME! freeze stops the fighters before the dead animation finishes. Measured: after Link's last stock in a two-player match, his fighter stayed in the list with `is_sleeping` clear. So test the stock count, not the fighter, to know who is still in.

## Match rules, timer and phases

- **Rules**: `gm_GetStartMeleeRules()` returns the match's `StartMeleeRules` (`src/melee/mn/types.h`). `match_kind` is `MatchKind_Time` 0, `MatchKind_Stock` 1, `MatchKind_Coin` 2 or `MatchKind_Bonus` 3; stamina is a per-player flag, not a kind. Other fields: `is_teams`, `time_limit` in seconds, `item_freq`, `stkind` (the stage), `friendly_fire`. `gm_8016B094()` asks "stock match?" and `gm_8016B168()` "teams?" (`src/melee/gm/gmvs.c`).
- **Time match score**: compute it from `Player_GetKOsByPlayerIndex`, `Player_GetFalls` and `Player_GetSelfDestructs`; the game's own score functions write a cache.
- **Timer**: `gmVs_GetSceneState()` returns the match's `VsSceneState` (`src/melee/gm/types.h`). `timer_seconds` is whole seconds left when counting down and seconds elapsed when counting up, `unk_2C` the ticks within the second, `frame_count` the ticks of play since the GO graphic ended, not counting pauses. The game's announcer already counts down the last five seconds. How it runs and when the HUD shows a whole minute: [The timer on the HUD](#the-timer-on-the-hud).
- **Phases**: `VsSceneState.unk_0` is 0 while the match runs (paused included), 1 during the GAME! or TIME! freeze (the moment the match is decided, when everything stops), 2 while a single-player mode shows its score tally, and 3 when finished. It stays 0 when a match is ended from the pause menu with L+R+A+Start. `match_result` says why the match ended (`MatchOutcome`: timeout, elimination, no contest).
- **Ready and GO**: the match opens with the "Ready" graphic. When it ends, `fn_8016B7F8` enables all input: the GO moment. When GO ends, `fn_8016B784` sets `hud_enabled`, after which the timer runs and pausing works.
- **Pause**: `gm_GetDbPauseFlag(1)` is true while a player has paused; `VsSceneState.pauser` says who.

The phases and pause flag above are the VS scene's. Training keeps its own: it never sets `unk_0`, and pauses through `gm_GetDbPauseFlag(2)`. Training does show GO, and `hud_enabled` comes on as it ends, as in VS. Each match scene's start (`fn_8016DCC0`) zeroes `VsSceneState`, so `hud_enabled` is clear until that match's GO.

`hud_enabled` also goes off mid-match: the pause camera clears it while it is up (`gmcamera.c`), and single-player modes clear it for scripted scenes, such as Master Hand's entrance in Classic (`gm_17C0.c`) and some events (`gmevent.c`).

## The HUD

The HUD at the bottom of the screen has one panel per player: the damage as a whole number, the stock icons in a stock match, and the character's emblem. Over each fighter the game draws a label: "1P" to "4P" by controller port, "CP" for every computer player with no number, or a human's name tag instead. The match announcements (`.scratch/match-announcements/spec.md`) read all of it from one snapshot, `a11y_game_match_hud` (`game_access.c`), filled each tick from the tick hook.

### Which players have a panel

- **Where**: `ifStatus_HudInfo.players[slot]` (`IfDamageState`, `src/melee/if/ifstatus.c`), one per slot. A panel shows while its `HUD_parent_entity` is not null; the fork compares the pointer and never follows it.
- **Made** at the match's start by `ifStatus_802F665C(rules.x0_3)`, which calls `ifStatus_802F6508` for every slot: a panel for each slot below `StartMeleeRules.x0_3`, the panel count, whose slot is not empty, when `rules.x2_6` allows panels (Camera Mode clears it). The count is 4 in VS, 6 in Multi-Man and All-Star, and set per stage or event elsewhere.
- **Kept through a KO and the respawn**: the respawn (`Player_80032070` calls `ifStatus_802F6E1C`) runs `ifStatus_802F6508` again, which reuses the slot's panel. Between the KO and the respawn the digits fly apart (`explode_animation`) but the panel stays.
- **Taken down** by `ifStatus_802F6788`: when `rules.x2_7` is set, 200 ticks after an eliminated player's digits fly apart (`ifStatus_802F5B48`); when a single-player mode removes a fighter (`fn_8016EF98`, `gm_80167320`); and with the whole HUD at the scene's end (`ifStatus_802F6804`).
- **Hidden without going**: `hide_all_digits` hides every panel's digits at once (the pause, Corneria's and Venom's scripted moments). The fork counts a panel as showing through it.
- **Multi-Man's wireframes have panels.** Measured on 2026-10-28 in 10-Man Melee: three wireframes on the stage, each with a panel showing its damage beside yours, the panels in slot order with no number. A single-player mode that spawns a fighter mid-match (`gm_16A2.c`) makes no panel then, but its respawn does, while the slot is below the panel count.

### Damage on the HUD

What the HUD shows is `Player_GetDamage(slot)` (see [Damage percent](#damage-percent)), copied every tick by `ifStatus_802F5B48` and clamped to 0 to 999, in stamina mode `Player_GetRemainingHP` instead (`Player_GetMoreFlagsBit2`). Measured in the debug match and with four CPUs:

- A CPU's attack on you and yours on it each changed the figure on the tick of the hit, and a combo's hits a few ticks apart.
- On Poké Floats a fighter off screen took a point at a time, a second or so apart: off-screen damage goes through `Fighter_TakeDamage_8006CC7C`, so the HUD counts it as a hit.
- Training's menu sets a CPU's damage when it closes: the figure the menu's reader already said appears on the HUD as the menu closes.
- In Multi-Man Melee the next wireframe in a slot often shows 0% where the last one's figure was, with no KO state seen between ([Stocks on the HUD](#stocks-on-the-hud)), so a reader comparing figures sees a fall to 0 (measured in 10-Man Melee). Multi-Man has items, but its rules (`gm_801B69C0`) switch off the Heart Container, the Maxim Tomato and Food; Chansey, from a Poké Ball, still lays healing eggs, and a heal falls a point a tick ([Damage percent](#damage-percent)), so a newcomer's sudden 0 tells apart from a heal's (`MatchAnnouncer::newcomer`).
- Online both copies see the same figures, read after the tick and never during a re-run: in `tools/a11y/match_net.drive` each change of either player's damage and stocks was said on both copies with the same figure, fork against fork, and a fork copy against a base port one said both players' figures, the session in sync.

### A KO

A KO is the fighter's knockout states, motion states 0 to 11 (`DeadDown` to `Sleep`), as the cues' `out` reads them, in stock and timed matches alike: the snapshot's `out`. The damage goes to 0 inside them (`ftCo_800D34E0`), on the KO's tick for a side or bottom KO and at the end of the flight for a star or screen KO, so the damage is never 0 outside them because of the KO. The falls count (`Player_GetFalls`) would also mark it, but the state is there on every tick of the KO, so a tick skipped for a rollback re-run never hides one. Measured: Mario smashed off Final Destination at 25% in the debug match, and nothing was said of his 0% after the respawn. After the KO that ends a match the GAME! freeze stops the fighter mid-flight ([Respawn](#respawn)), so a star KO's damage can still show when the match ends.

### Stocks on the HUD

`Player_GetStocks(slot)`; the panel shows up to five icons, then one icon and a count ([Stocks, KOs and respawns](#stocks-kos-and-respawns)).

- **Which matches show them**: a stock match (`gm_8016B094()`) and the modes that count lives (`rules.x4_2`, `gm_8016B0E8()`: Classic, Adventure, Multi-Man), as `ifStatus_802F6508` gives each panel its stock icons; a timed match shows none. `ftCo_800D34E0` takes a stock at a KO on the same test. The snapshot's `shows_stocks` says it.
- **When the count changes**: on the KO's tick for a side or bottom KO, at the end of the flight for a star or screen KO, and at a team's stock steal, below. Measured in the debug match with three stocks: Mario smashed off the right edge and Link walking off the left each went from 3 to 2 on the tick the cues stopped for the fall.
- **Multi-Man's wireframes** each start with one stock, and the panels show it as one icon each (a Smash Ball, as wireframes have no head icon). A wireframe knocked out hands its slot to the next one (`fn_80181C80`, `gm_181A.c`) in one of two ways, measured in 10-Man Melee. While the mode still has wireframes to send, the next one usually arrives on the KO's tick: the snapshot never sees the slot out, its stocks stay 1 and its damage drops to 0. Otherwise the slot sits out with 0 stocks (measured for the last wireframes of a run). A wireframe sent to it later brings its stocks from 0 to 1, which a reader comparing counts takes for a steal: read from the code and heard in play, though not caught in a driven run. The match announcements treat both as a new player, followed afresh (the snapshot's `multi_man`), so a wireframe's stocks are never said; its KO is the KO counter's ([Multi-Man Melee](#multi-man-melee)).

### A team's stock steal

In a team match a player out of stocks can take one from a teammate, and the count rises.

- **Where**: `fn_8016B918` (`gmvs.c`), run each tick of a VS match with teams (`rules.is_vs` and `is_teams`) from the VS scene's update, before the outcome is checked. A player with 0 stocks whose fighter is still there presses Start (D-pad up with X in a debug ROM) and takes a stock from the first teammate by slot with more than one, if the stock icons' animation has room (`ifStock_802F7EFC`): `Player_LoseStock` on the giver, `Player_SetStocks` one higher on the taker, then `fn_8016719C(taker, 0)`, the respawn.
- **The taker's panel is there on the steal's tick.** In VS a panel is never taken down at an elimination: `rules.x2_7`, which frees it 200 ticks after the digits fly apart, is set only by single-player modes (`gm_17C0.c`), and the steal is VS's alone. The respawn also calls `ifStatus_802F6508`, which makes the panel again or reuses it, on that same tick, before the tick hook. The eliminated fighter stays on the fighter list, sleeping, so the slot stays in the snapshot throughout.
- **Measured** in `tools/a11y/match_stock_steal.drive`: Pichu, out of stocks, pressed Start, and as the press reached the game his count went from 0 to 1 and the CPU teammate's from 3 to 2, both said then.

### The timer on the HUD

The HUD shows "M:SS.cc" at the top; at five seconds left a countdown swaps it for large digits, and the game's announcer counts five to one, then "Time!". The snapshot's `timer`, `timer_counts_up`, `timer_seconds` and `timer_frames` carry it.

- **Which matches have one**: `StartMeleeRules.timer_enabled`, and `timer_counts_up` for one that counts up. VS mode's rules (`gm_80167BC8`) give a time match its time limit and a stock match its stock time limit, each a countdown, and no timer when the limit is unlimited; ranked online forces a countdown (`gmonlinemode.c`); an event takes both flags and its limit from the event's data (`gmevent.c`). Multi-Man and All-Star count up, except 3-Minute Melee, which counts down (`gmMultiman_InitTimedRules`); Home-Run Contest counts down from 10 seconds. Every match scene, the single-player modes', the events' and online included, runs on the one `VsSceneController` (`fn_8016E730` copies the rules into it), so all of them read the same way.
- **How it runs**: `fn_8016CD98` (`gmvs.c`) advances it before the procs, only while `hud_enabled` and not paused. `unk_2C` counts up through each second, 0 to 59, on a countdown too: a countdown starts at `timer_seconds` = the limit and `unk_2C` = 59, and as `unk_2C` wraps to 0 a second comes off. The HUD draws it in a proc (`ifTime_UpdateTimers`) with the hundredths `99 - 99 * unk_2C / 59` (`gm_8016AF0C`), so it shows "N:00.00" while `unk_2C` is 59, the tick before the second comes off, and "N-1:59.99" on the next. TIME! comes at 0 and 59.
- **A whole minute shows** on the tick `timer_seconds` is the minute's seconds and `unk_2C` is 59, which the tick hook sees fresh. Measured in a two-minute VS match on 2026-10-28: "1 minute left" and "30 seconds left" said 30.0 seconds apart, and TIME! 30.0 seconds after the second.
- **Set partway through**: an event of several stages carries its time from one to the next (`time_limit` and, at the match's start, `timer_seconds` and `unk_2C` from the event's state, `gmevent.c`), so a match can start at a time that is not a whole minute; one Adventure stage sets `timer_seconds` as its match starts (`fn_8017C7EC`, `gm_17C0.c`). A countdown with no limit would hold `timer_seconds` at its largest value; no mode starts one.
- **Sudden death has no timer.** `gm_SetupSuddenDeath` (`gm_1B03.c`) clears `timer_enabled`, and VS never sets `rules.x1_0`, the other flag `ifTime_CreateTimers` draws a timer for, so its call in `gm_Scene_SuddenDeath_OnEnter` makes none and nothing advances one.
- **Hidden**: `ifTime_HideTimers` hides it with the rest of the HUD (`ifAll_802F3394`) and in Home-Run Contest after its time runs out; while the HUD is off the timer stands still anyway.

### Labels and name tags

- **The label over the fighter** is the port's ("2P") for a human, "CP" for every computer player, or a human's name tag. In VS and online slot n plays on port n, so the third panel is P3's or the third CPU's; in Multi-Man the panels carry no number.
- **The name tag**: `Player_GetNametagSlotID(slot)`, 120 for none, then `GetPersistentNameData(index)->namedata`, up to eight bytes of Shift-JIS without a terminator, as results reads it; `decode_shift_jis` (`game_text.cpp`) decodes it. Online each copy looks the index up on its own memory card, so the peer's tag is not reliable.
- **Stable through the match**: the slot's tag index is set at the match's start from character select's choice (`gmvs.c`, from `PlayerInitData.nametag`) and to none when a single-player mode spawns a fighter mid-match (`gm_16A2.c`, `gm_181A.c`); a respawn and a team's stock steal leave it.
- **Human or computer**: `Player_GetPlayerSlotType`; a demo player and a boss count as computer players. The title screen's attract loop (game mode `GM_OPENING_MV`, `gmopeningmode.c`) plays its demo fights as CPUs with a HUD, so the snapshot counts no match in that mode. **Team**: `Player_GetTeam(slot)` and `gm_8016B168()` for a team match, as for the cues.

## Position and motion

All on `Fighter`, with `ftLib_*` getters (`src/melee/ft/ftlib.c`) for most.

- **Position**: `cur_pos` (x, y; z is 0), at the fighter's feet. On the ground its y equals the floor's.
- **Speed**: `self_vel` (own movement in the air), `x8c_kb_vel` (knockback), `gr_vel` (speed along the ground), all in units per tick. Measured: Link's dash covered 15.6 units in 12 ticks, about 1.3 units a tick, so crossing Final Destination takes over two seconds.
- **Facing**: `facing_dir`, +1 right and -1 left.
- **Ground or air**: `ground_or_air`, `GA_Ground` 0 or `GA_Air` 1.
- **Jumps**: `x1968_jumpsUsed` against `co_attrs.max_jumps` (2 for most characters, more for Kirby and Jigglypuff). Leaving the ground without jumping counts as the first jump, so a fighter that walks off an edge has only its midair jump left (measured); landing resets the count.
- **Being hit**: `ftLib_IsInHitstun(gobj)`; the freeze on impact (hitlag) is `dmg.x195c_hitlag_frames`.
- **Shield**: `shield_health`.
- **Motion state**: `motion_id`. The shared states are the enum `ftCommon_MotionState` (`src/melee/ft/kinds/ftCommon/forward.h`), where each state's number is its position in the enum. States from 341 up are the character's own (its special moves), listed in each character's directory under `src/melee/ft/kinds/`.

A selection of shared states. The probe saw at least one state of every row except `Sleep` and the ledge rows (252 and up).

| Number | State | Meaning |
|---|---|---|
| 0 to 10 | `DeadDown` and the other dead states | knocked out |
| 11 | `Sleep` | out of play between death and respawn |
| 12 and 13 | `Rebirth`, `RebirthWait` | on the respawn platform |
| 14 | `Wait` | standing |
| 15 to 17 | `WalkSlow` to `WalkFast` | walking |
| 20, 21, 23 | `Dash`, `Run`, `RunBrake` | running |
| 24 | `KneeBend` | about to jump |
| 25 to 28 | `JumpF` to `JumpAerialB` | jumping, from the ground or midair |
| 29 | `Fall` | falling |
| 38 | `DamageFall` | tumble |
| 39 | `Squat` | crouching |
| 42 | `Landing` | landing |
| 75 to 91 | `DamageHi1` to `DamageFlyRoll` | being hit |
| 244 | `Pass` | dropping through a platform |
| 245 and 246 | `Ottotto`, `OttottoWait` | teetering at an edge |
| 252 and 253 | `CliffCatch`, `CliffWait` | grabbing, then hanging on a ledge |
| 254 and up | `CliffClimbSlow` and on | getting up from a ledge |
| 322 to 324 | `Entry` to `EntryEnd` | the match-start entrance |

## How a stage is modelled

### Lines

A stage's collision comes from its archive on the disc and is loaded with the stage (`mpLibLoad` in `src/melee/mp/mplib.c`). Points and lines are copied into runtime arrays: `mpGetGroundCollVtx()` for points (`pos` is the current world position) and `mpGetGroundCollLine()` for lines. A line id is an index into the line array, from 0 to `mpLib_8004D164()->line_count` - 1 (23 lines on Battlefield). Listing every ledge, for example, means walking that range for enabled floors with `LINE_FLAG_LEDGE`.

- **Kind**: `mpLineGetKind(id)` is `CollLine_Floor` 1, `CollLine_Ceiling` 2, `CollLine_RightWall` 4 or `CollLine_LeftWall` 8.
- **Wall naming**: a wall's kind names the way its surface faces, not the side the fighter feels it on. A `LeftWall` line faces left, so it stops a fighter moving right: the wall is on the fighter's right. A `RightWall` is on the fighter's left.
- **Flags**: `mpLineGetFlags(id)`. `LINE_FLAG_PLATFORM` (0x100) marks a platform that can be jumped up through and dropped down through. `LINE_FLAG_LEDGE` (0x200) marks a floor whose end can be hung from. The low byte is the surface material (grass, ice, metal…), which sets friction and footstep sounds.
- **Presence**: the line array's own `flags` hold `LINE_FLAG_ENABLED` and `LINE_FLAG_HIDDEN`; a disabled or hidden line is absent for the moment.
- **Ends**: `mpLineGetV0Pos(id, &pos)` and `mpLineGetV1Pos`. A floor runs from left (v0) to right (v1).
- **Neighbours**: each line knows the line joined to each of its ends (`mpLineGetPrev`, `mpLineGetNext`), so a floor made of several lines can be walked as one surface. The joined line is often a wall or ceiling, where the floor turns down into the stage's side; the result is -1 only when nothing joins.

Battlefield shows the shape of a typical stage. Its main floor is three floor lines joined end to end: a short ledge-flagged piece at the left end, a long unflagged middle, and a ledge-flagged piece at the right end. Only the end pieces carry the ledge flag, because those are what a hanging fighter grabs. Three platform lines float above. The rest of its 23 lines are the ceilings and walls of the stage's underside. Final Destination is the same main floor, wider, with no platforms. The coordinates are in [Sizes measured](#sizes-measured).

### Joints and moving geometry

Every tick `Ground_UpdateMapColl` (`src/melee/gr/ground.c`) moves each joint's points to where its model part now is, so a moving platform carries its lines with it, and `mpGetSpeed` gives a platform's speed under a point. Stages also switch whole joints on and off (Pokémon Stadium's transformations) and single lines on and off, and a moving line can even change kind as it tilts. So line positions, presence and kinds must be read fresh each tick; only the ids stay put.

### Islands

`src/melee/mp/mpisland.c` groups connected floors into islands, one per separate surface (the main stage, each platform). `mpIsland_8005AB54(line)` finds a line's island and `mpIsland_8005ACE8` its current ends. The CPU players use islands to reason about the stage, which makes them a candidate for "which piece of ground is this".

## Stage identity, blast zones, camera and points

- **Which stage**: `stage_info.grkind` (`GrKind`, `src/melee/gr/forward.h`, with English names in its comments) or `Stage_80225194()` for the `StKind` the match rules use. `St_Kind_Last` is Final Destination, not an end marker. Kinds past it are single-player variants (Target Test, Adventure, events) that share a `GrKind` with a VS stage, so a name table keyed by `GrKind` covers every mode. The game has no stage names as text, so the fork will need such a string table, as it has for characters.
- **Blast zones**: `Stage_GetBlastZoneLeftOffset()`, `…Right…`, `…Top…` and `…Bottom…` (`src/melee/gr/stage.c`), in world units. Mute City moves them mid-match, and the scrolling Adventure stages move the camera offset the getters add in, so read them each tick rather than once.
- **The camera's box**: `Stage_GetCamBoundsLeftOffset()` and its siblings: the area the camera may show, well inside the blast zones. Between the camera box and the blast zone, a sighted player sees a fighter only in the magnifying glass.
- **The floors' extent**: `mpLib_80458868[1]` (`mplib.c`) is the bounding box of all enabled floors, platforms included, updated whenever geometry moves: a ready answer to "how big is the stage". The main stage has no marker of its own; it would come from the islands.
- **The main floor**: no marker says which floor is the main one. The lowest enabled floor line across the middle of the blast zones, a solid floor before a platform, followed to its surface's outer ends with `mpFloorGetLeft` and `mpFloorGetRight`, finds it on the tournament stages; the floors' extent alone does not on Yoshi's Story. See [The tournament stages' frames](#the-tournament-stages-frames).
- **Named points**: the stage file holds points read by `Ground_801C2D24(index, &pos)` (`ground.c`): the players' start points (0 to 3), respawn points (4 to 7), item spawn points (0x7F to 0x93), the camera's centre (0x94), and the corners of the camera box (0x95, 0x96) and blast zones (0x97, 0x98). Point 0x7F always reports found, falling back to a stand-in when the stage lacks it, and points 8 and 9 are computed midpoints, not stored ones.

## Questions the stage can answer

### Is there ground below? (over a gap)

`mpCheckFloor(ax, ay, bx, by, 0, &hit, &line, &flags, &normal, -1, -1, -1, NULL, NULL)` (`src/melee/mp/mplib.c`) is a raycast from A to B against every floor, returning the floor nearest to A. It only finds floors crossed from above, so cast from just above the point straight down: from (x, y + 1) to (x, y - 1000). It sees platforms too (`flags` has `LINE_FLAG_PLATFORM`). The CPU players use the same call to judge their recoveries (`ftCo_800A0FB0`, `ftCo_0A01.c`).

Between ticks the call leaves no trace. To skip far-away joints it marks them with a temporary flag and clears the marks before returning, but only if no marks were set when it began. Inside the game's own collision step, marks for that step's fighter are already set, so the call would reuse them and could skip a floor and answer "nothing below" wrongly. So call it only from a hook outside the fighters' update. The same holds for `mpCheckCeiling`, `mpCheckLeftWall`, `mpCheckRightWall` and `mpCheckMultiple`, which mark and clear the joints the same way.

Measured: standing anywhere on Battlefield's main floor, the cast found a main floor line at y = 0. One tick after Link walked off the left edge, at x = -69.6, it found nothing.

**Cast from the collision box, not the feet.** In the air a fighter's collision box (the ECB, environment collision box: the diamond the game tests against the lines) rides above its feet, and the game lands the fighter when the box's bottom point meets a floor. So for a few ticks before landing, the feet (`cur_pos`) are below the floor's surface while the box is still above it. Measured on 2026-10-14: Link falling onto Final Destination's floor had his feet at y = -1.5 to -4.9 while still in the air, the box's bottom 5.9 units above them (`coll_data.ecb.bottom.y`, an offset from `cur_pos`), and a cast from just above his feet found nothing below. Cast from just above `cur_pos.y + coll_data.ecb.bottom.y` instead. On the ground the box's bottom is at the feet.

A floor line's ends reach a unit further for the cast than the line itself where another line joins them (`mpLib_8004ED5C`), so past Final Destination's left edge at -85.6 the cast still meets the floor down to about x = -86.6.

**The fork calls the game's own cast, from the tick hook** (ADR-0006). This settles the read-only question for floor tests. What `mpCheckFloor` writes: its output parameters, and the joints' too-far mark (`CollJoint_TooFar`) with the flag `didCheckBounding` (`mplib.c`). When the flag is clear on entry, it marks every joint outside the cast's box, and every disabled or hidden joint, then clears every joint's mark and the flag before returning. Every user of the marks in the game pairs them the same way: the fighters' collision step sets them for each step and clears them after it (`mpColl_80043754`'s loop, the ledge searches), and a stage load clears them. So between ticks the flag is clear and no joint is marked, and the cast leaves both as it found them: nothing the simulation or a rollback snapshot reads changes. Everything else it calls reads: the lines, points and joints (`mpLib_8004ED5C`, `mpLineGetPrev`, `mpLineGetNext`) and the intersection helpers. Walking the line arrays in fork code would have meant copying the joined-end extension and the joint ranges, for no gain.

"Nothing below" does not by itself mean death: the fighter may still jump or recover back to the stage. It means that falling straight down, the fighter will cross the bottom blast zone.

### How far to the edge? (near an edge)

For a fighter on the ground, `coll_data.floor.index` is the floor line under it. `mpFloorGetLeft(id, &pos)` and `mpFloorGetRight(id, &pos)` follow the joined lines to the surface's outer ends, and the distance to an edge is `cur_pos.x` minus that end's x. This is the test the teeter state itself makes. `floor.index` keeps its last value after the fighter leaves the ground (measured), so read it only while `ground_or_air` is `GA_Ground`.

Measured: standing anywhere on Battlefield's main floor, the ends came back as -68.4 and 68.4; on the right side platform, 20 and 57.6.

The game also gives its own verdict. A fighter that reaches the end of a floor it faces, without the stick pushed hard toward it, stops and teeters (motion 245, then 246), and its `coll_data.env_flags` gets `Collide_Edge` (0x800000) for that tick. A fighter that keeps the stick pushed walks or runs straight off instead. Measured on Final Destination: one dash toward the left edge slid Link to x = -85.6, the very end, and into the teeter. On another run the same dash stopped him at -84.7, short of the edge, with no teeter.

Whether the edge is deadly is the [gap question](#is-there-ground-below-over-a-gap) asked just past it. The ledge warning asks it that way from the tick hook (ADR-0006), for the floor below you on the ground and in the air: the cast starts just above the end's height, a few units outwards (the edge offset, a cue setting), and goes down to the bottom blast zone. The offset must clear the unit a floor reaches past its end where another line joins it, and stay under the 10.8 units from a Battlefield side platform's end to the main floor's end, or the platforms' ends would count as deadly. Two checks come before the cast. The first is the line joined at the end: a wall going up from the end is a step, not an edge, and a cast past it would start inside the stage. On a ledge the joined line is the stage's side, going down. The second is for a floor that runs into the stage without joining any line, its end inside it, where no floor lies below: the game's wall cast (`mpCheckRightWall` leftwards, `mpCheckLeftWall` rightwards) runs just above the end's height from the edge offset inside the end to a unit past it, and a wall it meets, facing the floor, stops the walk: no edge. A wall further out, across a gap past the end, is left to the downward cast.

Measured with that test (offset 5): the main floors' ends are deadly on Final Destination (±85.6), Battlefield (±68.4), Dreamland (±77.3), Fountain of Dreams (±63.3), Pokémon Stadium (±87.8), Yoshi's Story (±56.0), Brinstar (-52.8 and 56.3) and Jungle Japes (-44.9 and 49.9, and both ends of each side floor over the river). The platforms' ends over the main floor are safe; the outer ends of Yoshi's Story's and Brinstar's side platforms, and of Kongo Jungle's left one, reach past the main floor and are deadly. Princess Peach's Castle's roof ends at its central tower (x = ±20.7) and Hyrule Temple's floors at several steps meet a rising wall and are not deadly. Onett's awning (a platform from -62.3 to -38.5) reaches 1.5 units into the Drugstore, whose right face stands at x = -60.8; inside the building no floor lies below, since the street stops at both its walls, and the facing wall keeps that end safe; Mushroom Kingdom's pits make deadly ends in the middle of the stage.

Whether it is a ledge is the ledge flag on the line at that end: follow `mpLineGetPrev` (left) or `mpLineGetNext` (right) from the floor line while the result is another floor, the way `mpFloorGetLeft` and `mpFloorGetRight` do, and test the last line's `LINE_FLAG_LEDGE`.

### Can I drop through this platform?

The fighter is on a platform when it is on the ground and its floor line has `LINE_FLAG_PLATFORM` (`mpColl_IsOnPlatform` asks this through `mpLineGetFlags`, without guarding against a missing floor). Tilting the stick down quickly drops through (`ftCo_80099F1C`, `ftCo_Pass.c`): the fighter enters `Pass` (244) and the game ignores that platform until it has fallen past: it names the platform in `coll_data.floor_skip`, which its collision step passes to `mpCheckFloor` as the line to skip, and so does the fork's own cast. A quick flick down while already crouching drops through too, after a short delay; holding a crouch does not. From below, any platform can be jumped up through.

Measured on Battlefield: a down press on the right platform put Link in `Pass`, and he landed on the main floor 20 ticks later.

### What is above me?

Three casts, all from the tick hook, answer it (`a11y_game_match_state`'s `above`).

- **Solid stage**: `mpCheckCeiling(ax, ay, bx, by, &hit, &line, &flags, &normal, -1, -1)` is the floor cast's twin for ceiling lines. Like it, it meets only lines crossed from their facing side, so cast straight up from just under the top of the collision box (`coll_data.ecb.top.y`, an offset from `cur_pos`). A platform has no ceiling line under it, so this cast passes through platforms as a jump does.
- **A wall leaning out over you**: the stage's side under a ledge often slants in as it goes down (Battlefield's sides, the 6 units under each ledge), so straight above a fighter just under the ledge lies that wall and then the floor on top, with no ceiling between. The ceiling cast misses it and a floor search alone would call the stage's top a floor you could jump up through. `mpCheckLeftWall` and `mpCheckRightWall` cast straight up meet such a wall from its facing side; a vertical wall is never met by a vertical cast (`mpLineIntersectionV` refuses a cast with no width). So solid stage above is the nearer of the ceiling cast's hit and the two wall casts' hits, all cast up the same segment.
- **The nearest floor above**: `mpCheckFloor` meets floors only from above and returns the hit nearest the cast's start, so a single cast down from above finds the highest floor, not the nearest. Cast down from the search height towards the fighter, then again from just under each hit, until none is left: the last hit is the nearest. A bound on the repeats and a check that each hit lies below the last cast's start keep the loop finite (a short line can be met again from just under it, within the intersection test's tolerance). The search stops at the bottom of the collision box plus the cast lift, where the floor below is searched from, so the floor a fighter is about to land on, whose surface the feet can sink below in the air, stays the floor below.

Whichever of solid stage and the floor is nearer wins; a floor level with solid stage is that stage's top. The rise to solid stage is measured from the top of the collision box, to a floor from the feet: the height a jump must gain either way. The platform a fighter drops through is not skipped here, though `coll_data.floor_skip` names it: once it is above the box's bottom it is above you, and a jump would bring you back to it.

Measured on 2026-12-09 with Link, temporary logging, in the debug match:

- **Battlefield**: standing in the middle, the top platform above at 54.4 with the platform flag; on a side platform, nothing; a drop through the left platform finds it above on the first tick of the fall, 3 units up, the rise growing as he falls. Under the stage after a midair jump back from off the right edge, the overhang under the ledge, then the slanted ceiling of the underside, the rise growing as he falls; just past the ledge's end, beyond the overhang's reach, the main floor's end piece, a unit past its line where the cast's extension reaches.
- **Yoshi's Island**: from player 1's start, the block row's ceiling at 34, the rise 34 less the collision box's top, which moves with the animation: about 19 standing, up to 26 on landing, when the box squats.
- **Kongo Jungle**: on the right tree's lower tier, the upper tier 31 above, platform flagged both. A jump that passes up through the lower tier finds the upper one as soon as the lower lies under the box's bottom.

### Is a wall in the way?

Each tick's collision records walls touched. `coll_data.env_flags` has `Collide_LeftWallMask` for a `LeftWall` line (a wall on the fighter's right) and `Collide_RightWallMask` for a wall on its left (`src/melee/mp/forward.h`), and `coll_data.left_facing_wall.index` and `right_facing_wall.index` name the lines. `mpCheckLeftWall` and `mpCheckRightWall` cast sideways the way `mpCheckFloor` casts down, to find a wall before reaching it: `mpCheckRightWall` cast leftwards meets a wall on your left, `mpCheckLeftWall` cast rightwards one on your right (`a11y_game_match_state`'s `wall_left` and `wall_right`). A cast at one height misses a wall shorter than the gap to it, so the fork casts at three heights of the collision box: a little above its bottom, at its widest (the box's side points, `coll_data.ecb.left` and `right`) and a little below its top, keeping the nearest hit. The animation moves the box sideways and up and down even standing still, so a wall at the edge of a cast's reach, or one whose end is level with the box's top or bottom, is met and missed on alternate ticks; the wall cue's release margin answers it (`cues.md`, "The wall cue"). The distance is from the box's side point on that side, so touching the wall is 0.

Walls a fighter walks into are uncommon on the tournament stages: on Battlefield and Final Destination every wall line belongs to the stage's underside, met only when recovering from below. Measured on 2026-12-09 with Link: on Battlefield, falling past the right ledge, the 6-unit side under it beside him on the left, found only while it overlaps the box's height; hanging from the ledge, the same wall about 4 units away. On Onett, from player 1's start on the awning, the Drugstore's face on the left 11 units from the box's side (13 from his centre), nearing with a Left press to touching.

### Can I grab the ledge?

A fighter falling near the end of a ledge-flagged floor catches it (`CliffCatch`, then hangs in `CliffWait`), provided:

- it is falling, not rising;
- its current state allows grabbing (most falls and recoveries do, most attacks do not);
- the ledge is in front of it: the game looks for the left end of a floor when the fighter faces right and the right end when it faces left, so a fighter recovering toward the stage faces the ledge it can grab;
- the stick is not held down;
- no one else holds that ledge, and the fighter did not just let go of one.

The search runs in the fighter's collision step (`mpColl_80044164` for a fighter facing right, `mpColl_800443C4` facing left, `src/melee/mp/mpcoll.c`), in a box sized from the character's ledge-grab reach. Those functions write into the collision data they are handed, so the fork leaves them alone. The ledge's position is the end of the ledge-flagged floor, from `mpFloorGetLeft` or `mpFloorGetRight`, and hanging shows as `motion_id` 252 or 253. The probe did not catch a grab; this section comes from the code.

### Would falling here kill me?

The game already warns of a deadly fall. When a fighter falls past the midpoint between the camera's bottom edge and the bottom blast zone (`Stage_CalcUnkCamY`), it plays sound 96, which the decomp calls the sound you always hear near the bottom blast zone (`ft_PlaySFX` in `fighter.c`): at y = -78 on Battlefield and -110 on Final Destination. It plays once per fall, and is armed again only after the fighter climbs back above a line three quarters of the way up from the blast zone to the camera's bottom edge. The side blast zones kill without such a warning, and the top one only as [described above](#the-knockout).

## Stages that move

The stages' own code is in `src/melee/gr/`, one file per stage. A stage is made of parts, each a GObj with a map id; the union `u` in a part's data holds its state. `Ground_GetMapGObj(i)` returns the part with id i, but parts can share an id, so slp.c, which already reads some of these each tick, walks the stage's GObj list (`HSD_GOBJ_PLINK_GROUND`) and matches each part's `map_id` instead. A short guide; only the first two were read closely:

| Stage | What changes | What to read |
|---|---|---|
| Pokémon Stadium (`grpstadium.c`) | transforms between neutral, fire, grass, water and rock layouts | part 2's `u.stadium`, below |
| Brinstar (`grzebes.c`) | lava rises and falls, and burns | `stage_info.x724`, the lava's surface height (-10000 on other stages); a point below it is in the lava |
| Fountain of Dreams (`grizumi.c`) | side platforms rise and sink | the two parts with id 4, one per side, each `u.izumi3.xD0` the height; slp.c tells the sides apart by their x |
| Dream Land (`groldpupupu.c`) | Whispy's wind pushes fighters | part 7's `u.oldpupupu.xDC` |
| Rainbow Cruise, Icicle Mountain (`grrcruise.c`, `gricemt.c`) | the stage scrolls past | the scroll state in their files |
| Mute City, Big Blue (`grmutecity.c`, `grbigblue.c`) | platforms and a race track with cars | Mute City also rewrites its camera box and blast zones mid-match |
| Others | cars, Arwings, Klaptraps, Shy Guys and more | many are items; see [Items](#items) |

Pokémon Stadium's state: in part 2's `u.stadium`, `xDE` is the form, which changes as a transformation begins: 5 neutral, 3 fire, 4 grass, 9 water, 6 rock. `xDC` is the phase: 0 waiting, 1 loading the next layout from the disc, 2 and 3 the big screen previewing the coming form, 4 the old layout sinking, 5 the new one rising, 6 a final tick of tidying up. A return to neutral skips the loading. The HUD snapshot gives both (`stadium_form`, `stadium_phase`).

Measured on 2026-12-16 with temporary logging in the tick hook, a debug match with four CPUs, the neutral form's lines' heights through a transformation to rock and back:

- **Phases 1 to 3** (about 5 seconds): the old layout stands untouched while the big screen previews the coming form; the form already names the coming one.
- **Phase 4** (about 3 seconds): the old layout sinks. Leaving neutral, the platforms (35, 36) sink first, from 25 to about 1, while the main floor's middle (34) stays at 0; leaving rock, neutral's lines are off throughout.
- **Phase 5** (about 2 seconds): the new layout rises while the old one sinks under the floor. Leaving neutral, 34 and the platforms go down to about -10 and joint 4 switches off at the phase's end; returning, joint 4 comes on at its start, 34 is level at 0 a little past halfway through, and the platforms reach 25 at its end.
- **Phase 6**, one tick: the new layout stands whole; then 0, waiting. The transformed form lasted about 23 seconds before the return began.

So the neutral layout stands whole while the phase is 0 or 6 with the form neutral, or 1 to 3 with the form another (the transformation away from neutral not yet sinking); `marks_stand` in `marked_locations.cpp` decides this for the marked locations.

The game's CPU players already reason about stage danger: `ftCo_800A229C` (`ftCo_0A01.c`, private to that file, so to read rather than call) lists danger areas for Rainbow Cruise, Big Blue, Icicle Mountain, Great Bay, Peach's Castle and Brinstar: prior art for warnings. The base port's frozen Pokémon Stadium option (`pc_is_frozen_stadium_enabled()`) turns the transformations off.

## Marked locations

A marked location is a named part of a stage, one or more whole floors ("main", "left", "top" on Battlefield), and a location announcement says it when a fighter comes to stand on a different one (`.scratch/marked-locations/spec.md`). It rests on three facts.

- **A floor line's id is stable.** `mpLibLoad` copies the stage file's lines in disc order and nothing renumbers them, so an id names the same floor in every run of one disc, though the line moves, switches off or changes kind ([Joints and moving geometry](#joints-and-moving-geometry)). Whether another disc version keeps the order is unchecked.
- **The floor under a fighter needs no cast**: `coll_data.floor.index` while `ground_or_air` is `GA_Ground`, which the fighter's own collision step keeps. In the air it keeps its last value, so it is read on the ground alone. A ledge hang and the respawn platform are `GA_Air` too. The HUD snapshot (`a11y_game_match_hud`) gives each slot's main fighter's `floor`, the id checked against the line count and -1 off the ground, and the match's `ground`, `stage_info.grkind` as the fork's `A11yGround` (`ground_kinds.h`).
- **GO is the HUD coming on**, as for every match announcement, and the fighters can move a little before it: input comes on as GO appears (`fn_8016B7F8`) and the HUD only as the GO graphic ends (`fn_8016B784`). A CPU has often jumped off its start point, or onto another platform, by then. So each player's starting location is the marked floor they stand on as the HUD comes on or, off one, the last marked floor they stood on before it, which the announcer keeps from the ticks before GO (`MatchAnnouncer::remember_locations`).

The marks are a fork-owned table, `marked_locations.cpp`: each stage an entry with its `A11yGround`, its stage select tile's `A11yStage` and its locations, each a name and its line ids, so a match finds it by the ground it plays and stage select by the tile. The match announcer (`MatchAnnouncer::locations`) follows each followed player's location and says a change in their voice, under the player's location subject (`location_subject`, `speech.hpp`), a range of its own beside the pickups', so a newer location replaces one still waiting in the voice and never a damage, stock or pickup line. The measured line ids are in [Sizes measured](#sizes-measured); `STAGES.md` describes each marked stage to players.

Pokémon Stadium is marked in its neutral form only, and its main floor's end pieces stay through every transformation, joined to the transformed form's floors, so a fighter on them would still read as "main". The announcer therefore forgets every location and says nothing while the neutral layout is not standing whole (`marks_stand`, from the form and phase, [Stages that move](#stages-that-move)), logging each end for the drive scripts; once neutral stands again everyone on a marked floor differs from none and is said at once.

Princess Peach's Castle needs no such rule, though its floors move and switch: the lifts are always present and only rise and sink, and the switches' lines come and go under ids of their own. A mark may hold lines that are not always there: the red switch's bridges are in the roofs' marks, so walking from a flat roof onto its bridge says nothing, while the switch blocks left unmarked keep a fighter's last location like any unmarked floor.

Yoshi's Story's cloud, Randall, is a mark of its own though it moves: a platform line, line 0, that keeps its id as it circles, so a fighter riding it stands on line 0 wherever it is. Its path passes through the stage's body, where no one can stand on it, and comes out beside each side, which is where "cloud" is said.

Fountain of Dreams' side platforms need no silence either, though one sinks into the main floor now and then: its line keeps its id and stays enabled just under the solid main floor, where no one can stand on it, so a rider is lowered onto the main floor and hears "main", and the platform's name is said again only when someone lands on it once it has risen.

## Items

### What an item is

Items are GObjs on their own list, `HSD_GObjPLinkHead[HSD_GOBJ_PLINK_ITEM]`; check `gobj->classifier == HSD_GOBJ_CLASS_ITEM` while walking it. The data is `struct Item` (`src/melee/it/types.h`, `GET_ITEM(gobj)`), with:

- `kind`, `pos`, `x40_vel`, `ground_or_air`;
- `owner`: the fighter that last held or threw it, or NULL;
- `x1C`: a serial number counted up from 0 each match, which identifies an item for as long as it lives.

The list holds far more than the item switch's items: projectiles (Fox's laser, Link's arrows, Mario's fireball), Pokémon and their attacks, and many stage hazards. `kind` (`ItemKind`, `src/melee/it/forward.h`, with English names in its comments) sorts them into sections, in this order:

1. Common items, the ones the item switch controls: 0 to 0x22, from `It_Kind_Capsule` to `It_Kind_M_Ball` (the Poké Ball). A test is `kind < It_Kind_L_Gun_Ray`.
2. Item effects, such as the Ray Gun's beam and the Hammer's head.
3. Monsters such as Goombas and ReDeads.
4. Character items: projectiles, turnips, bombs.
5. Pokémon, from `It_PKind_Random` (0xA0) and `It_PKind_Start` up to `It_PKind_Terminate`.
6. Pokémon attacks.
7. More monsters, including stage creatures: Shy Guys, Klaptraps, Koopa shells, Like-Likes.
8. Stage items: Tingle, Whispy's apples, Flat Zone's falling tools, Birdo and her egg, the Arwing and Great Fox lasers.

The sections are marked with `@name` comments in `forward.h`. Kind 0xA0 is also reused for the invisible hit areas of stage hazards such as cars and lava.

`Item_IsGrabbable(gobj)` says whether the item is in a state anyone could pick up: lying loose, not held. Reach and weight are checked separately ([Within reach](#within-reach)). It also covers pickable character items such as Peach's turnips. The Starman and the Super and Poison Mushrooms are never grabbable: they have no pickup callback, since walking into them takes them ([Taking an item](#taking-an-item)). There is no item name text in a match, so the fork names items itself: `item_names.cpp` holds the fork's item names keyed by `ItemKind` (`item_kinds.h`), every common item, the four containers by their trophies' names since no menu shows them. (Training's item menu has names for 30 common items in `SdTrain.dat`, loaded only in Training.)

### Items in the fork's sense

The fork's items (`CONTEXT.md`, `.scratch/items/spec.md`) are those on the list of a common kind and not made by a fighter. `Item_8026862C` clears `xDC8_word.flags.x1` when the spawner is a fighter, which covers character pulls (Peach's Bob-omb, though its kind is common) and Pokémon, whose owner is the ball's thrower; item switch spawns, container contents and Training's spawns have it set. The flag alone is not enough: stage hazards' hit areas (kind 0xA0) have it set too, so the kind test stays. The match snapshot keeps the items (`a11y_game_match_state`, `A11yMatchItem` in `game_access.h`), nearest to you first.

The game caps how many may lie about at once by hold kind: 40 common items and 100 Food (`Item_804A0C64`, from the item data, measured), and 12 Training spawns. A Party Ball drops up to 15 items on one tick (`itkusudama.c`).

### Spawning

Every item is created by `Item_8026862C` (`src/melee/it/item.c`), through `Item_80268B18` for one in the air and `Item_80268B5C` for one on the ground.

- **Item switch spawns** come from a countdown in `fn_8026C88C` (`src/melee/it/itspawn.c`), which picks a kind and a spawn point and creates the item in the air with a sparkle; it then falls to the ground.
- **Containers** (capsules, crates, barrels, eggs) drop their contents through `it_8026F3D4` (`itdrop.c`), with a small hop. A container breaks when it is hit or thrown. Its contents are new items, on the list from the tick it breaks, where it was, rising at 1.25 to 2.5 units a tick; a Capsule leaves the list on the same tick, a Crate a little later, as it plays its breaking. A Party Ball thrown by a CPU opened and dropped four items on one tick, which the fork said as one line and played on four voices (measured with items at Very High on Final Destination, 2026-11-13).
- A spawn count, `it_804D6D0C`, goes up for these and for other things that appear on stage (a Party Ball's contents, Chansey's eggs, Whispy's apples); projectiles do not count.

Measured on Battlefield with items at Very High: a Party Ball appeared at (56, 55.9) above the right platform and settled at (56, 34.0); a Proximity Mine appeared at (-24, 71.8) and landed on the left platform. An item's `pos` is not its bottom: on a platform at y = 27.2, items rested at y = 29.2 to 34.

- **The serial** (`x1C`) comes from a counter, `it_804D6D10`, set to 0 as a match's items are set up and raised for every item made, projectiles included, so serials only grow within a match, and a new item is one whose serial was not there last tick. The counter is game state: online a rollback re-runs it from where its window began, so an item made inside the window (a peer's shot predicted wrong, a container broken on a guessed tick) can take another serial on the corrected timeline, and a serial already seen can name another item. The fork's readers key an item on its serial and kind, which catches a serial reused by another kind; the same item on a shifted serial still counts as new, and a new item of the same kind on a serial seen is still missed.
- **The appearing tick** (the items spec's open question 3): an item shows on the list on the tick it is made, where it came in. An item switch spawn is made before the items' own updates run, so on its first tick it has had one tick of gravity, 0.07 units below its spawn point (measured on Fourside). Training's spawn is made after them, at your feet, and only on its next tick rises about 2.4 units onto the ground's surface.
- **Training's item menu** (open question 5): A on Item makes the item at once, while the menu holds the match. A Training pause stands the fighters still but not the items: while the menu stays open, an item made then settles, and a Mushroom walks off. Not every kind settles where it was made: a Ray Gun lay at your x, but a Food came to rest about 5 units to one side or the other, which side changing from run to run (measured on Final Destination, 2026-11-13), so a cue relative to you places it beside you rather than centred.

### Held, thrown, loose

The item's flag word `xDC8_word.flags` holds its part in a pickup:

- **`x13`, held.** A pickup or a catch (`it_802742F4`) sets it, sets `owner` to the taker (or, for an item with `flags.x0`, keeps the owner and names the taker in `x51C`), clears `x15` and ORs the taker's slot bit into `xF`. A throw or a drop (`it_80273F34`) clears it and keeps `owner`, the thrower.
- **`x14`, thrown.** Set by a throw or a drop, and cleared whenever the item changes state (`Item_80268E5C`): it stays set through a thrown item's bounces (`xD50_landNum` counts them) and off a wall, and clears once the item comes to rest in its state on the ground, where it lies loose again. Measured: a Ray Gun thrown upwards bounced twice with `x14` still set and lay loose 35 ticks after its first landing; a CPU's thrown Super Scope came to rest the same way. A thrown item can also break as it lands (`it_8026DDFC`, a chance that grows with its throws) or fall off the stage.
- **`x15`, grabbable**, with a pickup callback (`Item_IsGrabbable`): set while the item lies loose and again after a throw, so a flying thrown item can be caught, and is in reach of the test below.
- **`xF`, who has held it**, one bit per slot in a four-bit field, so slots 4 and 5 never mark it. Never cleared while the item lives.

So the fork's **loose** is grabbable, or a touch item, and neither held nor thrown. A light item falling in from the item switch is grabbable from its first tick, in the air, and can be in reach. A heavy one is not grabbable until it lands: a Crate dropped from 45 units up became loose about 25 ticks after it appeared, as it touched the floor, and a Party Ball likewise (measured with a temporary probe on Final Destination, 2026-11-13); a Barrel and a Barrel Cannon did the same in the log.

### Taking an item

- **Into the hand.** `ftpickupitem_800948A8(fighter, item)` (`src/melee/ft/kinds/ftCommon/ftpickupitem.c`) is the fighter's side and `Item_8026AB54` the item's; the air catch with Z is `fn_800D6F58` (`ftCo_Attack100.c`) and the dash catch `fn_800D8BFC` (`ftCo_Catch.c`). The item goes to `fp->item_gobj`, or to `fp->x1978` when that hand is full (only a healing item can be taken then). Healing items, the Metal Box and the Cloaking Device sit in the hand through the pickup animation (6 ticks for Food, measured) and are then used up, so they leave the hand without being thrown; the air catch uses them up within the tick. The Hammer and the Warp Star stay in `item_gobj` while the fighter is in their own states, and the Bunny Hood moves to `fp->x197C`, worn. Zelda's and Sheik's change hands the held item to the other form.
- **By touch.** The Starman and the Super and Poison Mushrooms never enter a hand. A fighter's hurtbox meeting one (`ftColl_80077C60`, `ftcoll.c`) sets the item's `xC34_damageDealt`, applies the effect, and the item is gone by the end of the tick. No field meant for it keeps who touched it.
- **The tally.** `pl_8003E17C` raises a per-slot count of items taken, by kind (`x674` in the slot's stale move table, read with `pl_8003E2CC(slot, kind)`, for the results' Items page), on a pickup, a catch and a touch alike, on the same tick as the take. It counts only an item no fighter made, and only on that slot's first hold of it (the `xF` bit), so it misses a re-pickup; it also counts a Metal Box broken by an attack, which applies the metal as a pickup does. Measured: a Super Mushroom you touched and a Poison Mushroom the Training CPU walked into each raised its taker's count on the tick the item left the list; a Ray Gun picked up again after a throw raised nothing.
- **How the fork sees a take** (the answer to the items spec's open question 1). The match HUD snapshot (`a11y_game_match_hud`) gives each slot its three hands by serial (`A11yMatchHudPlayer.hands`) and its tally by kind (`taken`). A reader compares both with last tick's. An item, by serial and kind, new to the slot's hands, taken as a set, is a take of its kind: a pickup, a catch, a re-pickup. The Bunny Hood moving from `item_gobj` to `x197C`, or an item carried through Zelda's change, is no take. Then each kind whose tally rose by more than the slot's hand takes of that kind this tick gives that many takes more: a touch, a healing item used up within the tick, the attacked Metal Box. A tally that falls (a rollback) gives none. The tally names the slot that touched, which the item does not. `ItemTakes` (`item_takes.cpp`) is that reader, one per slot in the match announcer, which says each take as a pickup announcement; the baseline is what the slot holds and has taken at GO, and a slot that leaves the match (its hands unfilled) starts a new baseline when it is back.

### Within reach

`ftpickupitem_800942A0(fighter_gobj, flags)` returns the nearest item the fighter could take now, or NULL. It writes nothing and draws no random number, its callees only reading, so the match snapshot calls it between ticks as it does the floor cast. It tests a box in front of the fighter (`fp->x294_itPickup`: a ground box, an air box and a heavy box, scaled from the character's data), grown by the item's `xBD4_grabRange`, against the item's grab point (`pos` plus `xBCC_unk`, `it_8026B344`); in the air it uses the air box. While the fighter holds an item only healing items and coins qualify. `flags` bit 0 asks for light items and bit 1 heavy ones (crates, barrels). A's pickup on the ground (`ftpickupitem_80094790`) passes 3; the air catch (`ftCo_800D7100`, `ftCo_Attack100.c`) passes 1, and only with empty hands, the button being Z (shield held with A), since A in the air is an aerial. The match snapshot asks as the press would: 3 on the ground, 1 in the air with empty hands, and nothing in the air while you hold an item, as Z then throws it. It does not check whether the fighter can act; its callers do. Measured in Training: an item spawned at Pichu's feet was in reach while he faced it, out of reach once he turned away and in reach again once he turned back, and a thrown item flying in front of him was in reach. A touch item is never in reach.

### Gone, and ammunition

- **Gone**: every item ends in `Item_8026A8EC`. Common items left lying loose count `xD44_lifeTimer` down (about 1400 ticks, 23 seconds, measured), blink near the end and vanish.
- **Ammunition**: `xD4C` on the item, for the Ray Gun, Super Scope, Star Rod, Lip's Stick and Fire Flower (the Hammer uses it for whether its head is still on); the Hammer's time is on the fighter.

### Item rules

`StartMeleeRules.item_freq` is -1 when items are off and 0 to 4 for Very Low to Very High; `Item_80266F3C()` asks "items on?". Stage items and character items exist even with items off. Online, a session plays player 1's VS rules, items included (`netplay.md`, "Rules in a session"); Ranked forces items off (`rankedRules`, `gmonlinemode.c`).

A VS match started from character select has items on at the rules' default frequency, Medium, so the drive scripts' VS matches meet them (a Capsule after about 12 seconds on Fourside, measured); the debug match (`MELEE_DEBUG_VS`) has them off, since `onEnterDebugVs` sets `item_freq` to -1, and no environment variable changes that. At Very High, set on Item Switch's frequency strip, Final Destination gets an item every three or four seconds from spawn points 25 units apart, and a level 9 CPU takes one within about half a minute (`tools/a11y/match_items_vs.drive`).

## The Home-Run Contest

The Home-Run Contest (`GM_HOME_RUN_CONTEST`) is one match per attempt: Fox, or whoever was chosen, against Sandbag in player slot 1, a CPU that never moves by itself, on a platform with the Home-Run Bat lying behind the player. There is no GO, GAME! or TIME!; the timer counts down from 10 seconds and the match ends only once the contest result is final. `gm_180A.c` runs it: its match init (`fn_80181708`) resets the contest state and makes the distance meter, whose proc (`fn_80180C60`) moves the contest on as well as drawing, and a proc of its own (`fn_80181598`) ends the match.

### The stage's frame

The stage's own init (`grHomeRun_8021C754`) stretches the right camera side and the right blast zone to three times their distance from the camera offset, out to where Sandbag can land. Measured on 2026-11-30 with temporary logging in the tick hook, in world units:

- Platform: x from -45.4 to 51.5.
- Camera box: x from -87.2 to 41019.8, y from -150.7 to 171.2.
- Blast zones: x from -364.5 to 41869.1, y from -181.4 to 762.
- Sandbag after a 368.7 Ft. hit: past x = 1190.

The snapshot marks the stage by its ground kind (`stage_info.grkind`, `Gr_Kind_Homerun`); the cues' pan frame there is in `cues.md`, "Drivers".

### The distance and its units

- **The distance** is how far Sandbag is past the platform's end. The stage measures it each tick (`grHomeRun_8021EA30`) and keeps it in centimetres (`Ground_801C57F0(0)`), never below 0.
- **The meter** takes it in tenths of a metre each tick and keeps that (`gm_80180AE4()` hands it back in centimetres). It draws tenths of a foot when the saved language is US (`lbLang_IsSavedLanguageUS`), through a `(f32)` and an `(f64)` division by 0.304788, otherwise tenths of a metre, capped at 9999.9. Character select asks the other question, metres only for Japanese (`native-menus.md`, "The record panel"), so each screen is read in its own unit; on this port a PAL disc reads as US.
- **The tick sound** plays each time the distance passes another whole unit.

### The contest state

`lbl_80472E48`'s bit fields, file-static, by the meter's proc:

- **Watching** (`b76`): time is up (the timer showing 0:00.00, `gm_8016AEEC` and `gm_8016AEFC`), or Sandbag has landed past the edge (`Ground_801C1DC0`, which also sets `b54`). Time-up hides the timer and turns P1's input off (`Player_80031790(0)`), and so does the landing. The match snapshot takes it as the match decided (`cues.md`, "The match snapshot").
- **Final** (`b32`): after a landing, once the distance has held for 60 ticks; after time-up with no landing, once it has held for 120.
- **"No Distance"** (`b10`): final at 0, or final after time-up with no landing, whatever the distance. The match-end proc plays its sounds and moves it on to 2, so it is "nonzero", not 1.
- **The end**: after "No Distance", 240 ticks later or on P1's A after 60; after a distance, the same through its own counter (`xC`), which also raises the character's high score (`x14`, tenths of a metre, saved in centimetres at match exit by `gm_80180BA0`).
- **Paused**, the match-end proc returns at once, so the result's counters stand still.

### The new-record decision

On the tick the result is final and not "No Distance", the meter's proc compares the distance with the character's high score as the contest loaded it (`x14`). Only a greater distance shows the NEW RECORD joint and plays its sounds, once, through the flag `lbl_804D65D4`; an equal one shows nothing (seen in a run). The high score itself is raised only at the match's end, so a comparison of the fork's own, against the saved high score, could race it: the fork reads the game's flag.

### How the fork reads it

`a11y_game_home_run` (`game_access.c`) fills `A11yHomeRun` from the tick hook: whether the contest's match is on (the game mode and a fighter on the live list, since the contest state keeps the last attempt's afterwards, on character select too), the pause word, the meter's tenths and unit computed from `gm_80180AE4()` as the meter computes them, and the three bits. The bits are file-static, so `gm_180A.c` holds one line of the fork's, `gm_a11y_HomeRunState`, marked `a11y`, which packs them. `HomeRunSpeech` (`home_run_speech.cpp`) says the distance announcements and the result.

## Multi-Man Melee

Multi-Man Melee's six modes (`GM_10MAN_VS` to `GM_CRUEL_VS`: 10-Man, 100-Man, 3-Minute, 15-Minute, Endless and Cruel) are each two states, character select and one match, a run: you alone, with one stock, against wireframes the mode spawns in waves. There is no stage select and no results scene; a few seconds after the run ends, character select is back. A retry from the pause (Z) starts a new run at once, a scene of its own, without the run's end. `gm_181A.c` runs the run, its per-tick proc being `fn_80181E18`.

### The run's state

`lbl_80473594` (`RegClearRecordState`), set up as the match starts (`gm_80182554`) with the character and the mode, and read through public getters:

- **The KOs**, `gm_80181A24()`: the wireframes knocked out so far, written by `fn_80181E18` each tick in every mode.
- **Cleared**, `gm_80181A14()`: 10-Man or 100-Man beaten, on the last wireframe's KO, or 3-Minute or 15-Minute survived, when the timer reaches 0:00.
- **The clear time**, `gm_80181A34()`: the match's frame count (`gm_GetFrameCount`), written each tick in 10-Man and 100-Man until the match ends, so it is the frozen timer's time and the time a clear saves as the high score.

`fn_80181E18` writes the cleared flag and the clear time to `lbl_80473594` directly, not through `lbl_80472ED8`'s GameCube layout, which a 64-bit build does not share (`PORT:` comments there).

### The KO counter

`fn_80181E18` also draws the HUD's counter each tick (`ifStock_802FA2D0(n)`): "× n" beside a Smash Ball icon at the top left. In 10-Man and 100-Man n is the wireframes left, 10 or 100 less the KOs; in the other four it is the KOs. The KOs the getter gives are the same count, written by the same proc, so the counter is read from them.

The KOs are reset as the match is set up (`gm_80182554`), but a tick or two of a new run can be read before the proc first writes them, so a reader starts each run from no KOs rather than from the first count it reads. The last wireframe's KO in 10-Man or 100-Man sets cleared on that tick, which may come a tick or two before the end graphic; cleared, like the end, says the run is decided.

### The run's end

The run ends with the match: the mode's own proc asks for an end graphic (`gm_8016B33C`) and ends the match (`gm_8016B328`) on a clear, at 3-Minute's or 15-Minute's time-up and on a fall in Endless and Cruel; a knockout in 10-Man or 100-Man ends it as any stock match ends. On the tick the scene controller sees the end (`fn_8016CFE0`), it shows the end graphic (`ifStatus_802F7034`) and sets its state (`VsSceneState.unk_0`) to 1: "Complete!" on a clear, "Failure" on a 10-Man knockout, "Game!" on an Endless one, each said by the announcer. The HUD stays frozen under it: the timer, stopped at the clear time on a clear, and the counter. A retry or a quit from the pause leaves the match without the end graphic, the state still 0.

### The new-record decision

At the match's end `fn_80182B5C` compares the run with the character's high score: a 10-Man or 100-Man clear faster than the saved time, a 3-Minute or 15-Minute survival with more KOs, or an Endless or Cruel run with more KOs. A new record queues sound 0x9C40 and a jingle; the announcer says "New record!" (heard in the play test). The same sound marks a new record in Target Test and Event Match. The fork says nothing of it, leaving it to the announcer.

### How the fork reads it

`a11y_game_stadium_run` (`game_access.c`) fills `A11yStadiumRun` from the tick hook: the mode while its match is on (one of the six game modes and a fighter on the live list, since character select is the same game mode), the pause word, the end (`gmVs_GetSceneState()->unk_0`), and the three getters. Everything it reads is public, so the run needs no line of the fork's in a decomp file. `StadiumRunSpeech` (`stadium_run_speech.hpp` says what it says and when) reads it for the run's result and the KO counter. Character select comes back as a new scene, so to queue its opening behind a result still being heard the reader keeps Speech's count of announcements after the result: an unchanged count means nothing has been said since.

## Sizes measured

From the probe, in world units.

### Battlefield

- Main floor: x from -68.4 to 68.4, at y = 0. The ledge-flagged end pieces are its outer 8.4 units at each end.
- Platforms: x from -57.6 to -20 and from 20 to 57.6, at y = 27.2; x from -18.8 to 18.8, at y = 54.4.
- Lines: 23, one joint, nothing moves. The floors, as the marked locations name them (measured on 2026-12-16 in debug matches with four CPUs):

  | Location | Lines | x | y |
  |---|---|---|---|
  | main | 0 (left end, ledge), 1 (middle), 5 (right end, ledge) | -68.4 to 68.4 | 0 |
  | left | 2 (platform) | -57.6 to -20 | 27.2 |
  | right | 4 (platform) | 20 to 57.6 | 27.2 |
  | top | 3 (platform) | -18.8 to 18.8 | 54.4 |

- Debug match starts: slot 0 on the main floor, slot 1 on the top platform, slot 2 on the left one, slot 3 above the right one.
- Floors' extent (`mpLib_80458868[1]`): x from -68.4 to 68.4, y from 0 to 54.4.
- Player 1's respawn platform: appears at (12.8, 135.1).
- Camera box: x from -160 to 160, y from -47.2 to 136.
- Blast zones: x from -224 to 224, y from -108.8 to 200.

### Pokémon Stadium

- Lines: 136, 8 joints; the neutral form has joints 4 and 6 on. Its floors, as the marked locations name them (measured on 2026-12-16 in debug matches with four CPUs):

  | Location | Lines | x | y |
  |---|---|---|---|
  | main | 51, 52 (left end pieces, ledge, joint 6), 34 (middle, joint 4), 53, 54 (right end pieces, ledge, joint 6) | -87.75 to 87.75 | 0 |
  | left | 35 (platform, joint 4) | -55 to -25 | 25 |
  | right | 36 (platform, joint 4) | 25 to 55 | 25 |

- A transformation switches joint 4 off, so lines 34, 35 and 36 are gone, and the new form's floors join the end pieces 51 to 54, which stay, into a new main surface ([Stages that move](#stages-that-move) has the timeline).
- Debug match starts: slots 0 and 1 on the left and right platforms, slots 2 and 3 on the main floor near its ends.

### Princess Peach's Castle

- Lines: 51, 15 joints. The stage is the castle's roof, its flat parts at y = 84.25 rather than 0. Its floors, as the marked locations name them (measured on 2026-12-16 in debug matches with four CPUs):

  | Location | Lines | x | y |
  |---|---|---|---|
  | left | 3 (ledge), 4 (slope), 5 (flat roof); with the red switch, 23 and 24 (the bridge) | -96.36 to -20.71 (the bridge to -108.75) | 68.29 up to 84.25 |
  | left step | 6 (the tower's left shoulder, sloped) | -20.7 to -9.3 | 108.15 to 113.57 |
  | tower | 7, 8, 9 (the tower top) | -9.3 to 9.3 | 133.76, peaking at 137.48 |
  | right step | 10 (the right shoulder) | 9.3 to 20.7 | 113.57 to 108.15 |
  | right | 11 (flat roof), 12 (slope), 13 (ledge); with the red switch, 25 and 26 | 20.7 to 96.33 (the bridge to 108.75) | 84.25 down to 68.29 |
  | left lift | 14 (platform, joint 4) | -80.81 to -63.19 | rests at 106.1, rises to about 137 |
  | right lift | 15 (platform, joint 5) | 63.19 to 80.81 | the same |

- The tower's floors are separated by walls a jump must clear: 24 units from the roof to a shoulder, about 20 from a shoulder to the top. Link's running jump from the roof reaches a shoulder, and his jump straight up from a shoulder the top; walking off the top carries him past the other shoulder to the roof below (`match_locations_castle.drive`).
- The lifts rise while a fighter stands on one and sink back after it is left, a cycle of about 6 to 7 seconds; they are always present.
- The red switch (joints 11 to 14, about 21 seconds): a brick block above each flat roof (lines 21 and 22) and a bridge each side, lines 23 (platform) and 24 on the left, 25 and 26 on the right, at the flat roof's height, continuing it outwards past the ledge.
- The green switch (joints 6, 7, 9, 10): a block row off the castle's left side (lines 16 and 17) and a platform each side of the tower at tower-top height (lines 19 and 20).
- Never seen: lines 0, 1, 2 and 18 (joints 0, 1, 2, 8).
- Debug match starts: slots 0 and 1 on the lifts, slots 2 and 3 on the flat roofs. A VS match from character select put player 1 on the left lift too (`match_stock_steal.drive`); the CPUs there had moved before the HUD came on.

### Yoshi's Story

- Lines: 29, all floors and walls, no ceilings. Its floors, as the marked locations name them (measured on 2026-12-19 in debug matches with four CPUs and with Link):

  | Location | Lines | x | y |
  |---|---|---|---|
  | main | 2 (left end, ledge), 3 (middle), 6 (right end, ledge) | -56 to 56 | 0, the end pieces sloping down from x = ±39.2 to -3.5 |
  | left | 1 (platform) | -59.5 to -28 | 23.45 |
  | right | 5 (platform) | 28 to 59.5 | 23.45 |
  | top | 4 (platform) | -15.75 to 15.75 | 42 |
  | cloud | 0 (platform, Randall) | 11.9 wide, moving | -33.25 or -13.65 |

- The side platforms' outer ends reach past the main floor's ends, over the gap. The stage's sides are walls (lines 7 to 17 on the right, 18 to 28 on the left) from the main floor's ends down to y = -136.5, below the bottom blast zone, so there is no underside.
- Randall's loop takes 1200 ticks, 20 seconds, and runs on the match's clock, starting as the fighters appear: from x = -101.85 at y = -33.25 he moves right at about 0.355 units a tick, through the stage's body and out of its right side, rises to y = -13.65 beyond x = 90, moves left through the body again and out of its left side, and sinks to y = -33.25 beyond x = -100. So he is outside, where a fighter can stand on him, beside the right side low going out and high coming back, and beside the left side high going out and low coming back. A fighter riding him back into the stage is scraped off by the wall and falls. Link dashing left off the main floor's left end lands on him from about 15 to 15.35 seconds after the GO announcement (`match_locations_story.drive`).
- Debug match starts: slot 0 on the left platform, slot 1 on the right one, slot 2 on the top platform, slot 3 on the main floor.

### Fountain of Dreams

- Lines: 34: five floors, three platforms, and the ceilings and walls of the basin's underside and its stem. Its floors, as the marked locations name them (measured on 2026-12-19 in debug matches with four CPUs and with Link):

  | Location | Lines | x | y |
  |---|---|---|---|
  | main | 3 (left end, ledge), 4 (short slope), 5 (middle), 6 (short slope), 7 (right end, ledge) | -63.35 to 63.35 | 0, the end pieces raised to 0.62 |
  | left | 0 (platform) | -49.5 to -21 | starts at 16.12, then moves |
  | right | 1 (platform) | 21 to 49.5 | starts at 22.12, then moves |
  | top | 2 (platform) | -14.25 to 14.25 | 42.75 |

- The side platforms move on their own random timers (`grIzumi_801CC358`, the two parts with map id 4): each either drifts to a new height, seen between about 14 and 27, or sinks into the main floor. A sunk platform's line stays enabled at y = -1.31, just under the solid main floor and out of reach, while the platform is hidden, about 25 seconds in the run, then it rises back to its starting height. In the run the first move came about 24 seconds after the match began. A fighter on a sinking platform is lowered onto the main floor.
- Under the main floor the sides (walls 16 to 22 on the right, 23 to 29 on the left) curve inwards to the basin's underside (ceilings 8 to 11, about y = -42 to -49) and a narrow stem (walls 12 to 15 and 30 to 33) down to y = -247, below the bottom blast zone.
- Debug match starts: slot 0 above the left platform, slot 1 above the right one, slot 2 on the main floor's middle, slot 3 above the top platform. Link's jump straight up from the main floor lands on the left platform, and his jump and double jump up and to the right from it on the top platform (`match_locations_fountain.drive`).

### Jungle Japes

- Lines: 21, four joints, nothing moves: the lines stood still through a minute's dumps. Four floors, each one line, and the ceilings and walls of their undersides. Its floors, as the marked locations name them (measured on 2026-12-19 in debug matches with four CPUs and with Link):

  | Location | Lines | x | y |
  |---|---|---|---|
  | main | 0 (the hut's deck, ledge at both ends, joint 0) | -44.94 to 49.9 | 0 |
  | left | 1 (the left pier, ledge at both ends, joint 1) | -101.24 to -71.24 | 12 |
  | right | 2 (the right pier, ledge at both ends, joint 2) | 77.89 to 106.86 | 12 |
  | top | 3 (platform, on the hut's front, joint 3) | -20.49 to 22.17 | 28.1 |

- The piers are solid and thin: each has a ceiling 5 units below it (lines 9 and 10) and a wall at each end (14 and 19, 15 and 20). The deck's underside (ceilings 4 to 8, walls 11 to 13 and 16 to 18) reaches down to y = -12.59. The gaps between the deck and the piers are about 26 units on the left and 28 on the right; the stairs drawn across them are scenery.
- The river (the stage's parameters, `grGarden_YakumonoParam`, read through `Ground_GetYakumonoParam`): its surface at y = -40, below which `grGarden_8020349C` pushes a fighter 3 units a tick to the left. Link walking off the deck's right end fell in and was carried off the left side in about two seconds, a KO. Whether a fighter can jump back out is unchecked.
- The Klaptrap leaps out of the river every 80 ticks plus a random part of up to 640, its joint moved to a random x from -30 to 30 before each leap (`grGarden_80203250`); where that puts it in the world was not measured. Cranky Kong in the hut is background animation.
- Debug match starts: slot 0 above the left pier, slot 1 above the right one, slots 2 and 3 on the deck at x = -30 and 25. Link's jump and double jump up and to the right from the left pier land him on the deck at x = -17.68, and his jump straight up from there on the top platform (`match_locations_japes.drive`).

### Hyrule Temple

- Lines: 91, 11 joints, nothing moves: the lines stood still through a minute's dumps, and the stage's code animates only the background. 42 floors (lines 0 to 41), every one of them in a marked location, as a fighter on an unmarked floor would keep a name that could be far away on a stage this large; the rest are the ceilings and walls of the islands' undersides. Its floors, as the marked locations name them, from left to right and top down (measured on 2026-12-19 in debug matches with four CPUs and with Link):

  | Location | Lines | x | y |
  |---|---|---|---|
  | left | 0 (ledge), 1, 2 to 4 (the raised floor under the gazebo), 5 (the island, joint 0); 6 (the tower top, a step up of 9.6) | -224.82 to -139.23 | 5.18, 9.96 under the gazebo, 14.8 on the tower |
  | gazebo | 26, 27, 28 (platform, the gazebo's roof, joint 7) | -206.64 to -173.43 | 45.44, 48.92 in the middle |
  | bridge | 41 (platform, joint 10), a step down of 6.6 from the tower top | -139.22 to -109.07 | 8.15 |
  | main | 7 (stairs), 8 (landing), 9 (stairs), 10 (the long floor), 11 (a small step), 12, 13 (the middle ledge, joint 0) | -109.07 to -0.5 | 8.15 up to 22.5, then 24.3 |
  | top | 25 (platform, the gallery roof, joint 6) | -80.25 to -5 | 68.54 |
  | valley | 29, 30, 31 (joint 8) | -20.83 to 43.76 | -47.74 up to -8.67 |
  | pillar | 32 (joint 8) | 48.38 to 66.4 | 23.2 |
  | right | 33, 34 (the plank), 35 (past a drop of 8.8 off the plank's end), 36, 37 (ledge, joint 8) | 66.4 to 225.63 | -6.72, the plank rising to 2.04, then -6.8 to -4.77 |
  | slab | 24 (platform, joint 5) | 109.18 to 146.14 | 35.67 down to 27.63 |
  | right lower | 23 (platform, joint 4) | 169.07 to 197.09 | 47.01 |
  | right upper | 22 (platform, joint 3) | 169.07 to 197.09 | 92.2 |
  | shelf | 21 (platform, joint 2) | -146.29 to -125.46, its left part inside the tower | -26.78 |
  | cave | 14 (ledge), 15 (the terrace), 16 to 19 (the slope), 20 (ledge, joint 1) | -134.05 to 8.93 | -88.62, down to -113.21 |
  | bottom | 38 (ledge), 39, 40 (ledge, joint 9) | 28.53 to 60.05 | -143.7 |

- The bridge spans a shaft between the tower (wall 62) and the main floor's underside (wall 82), open below to the cave. The cave's roof is the main floor's underside (ceilings 47 to 51, y -28 rising to -4.6) on the left and the valley's underside (ceilings 52 to 58, y -53 to -82) over its slope; the valley's low end is a short lip (wall 87) above the cave. Walking off the cave terrace's left ledge, or the island's, falls to a KO.
- Blast zones: x from -315 to 315, y from -257.4 to 207. Camera box: x from -279 to 279, y from -201.6 to 180.
- Debug match starts: slot 0 above the main floor's landing, slot 1 above the plank, slot 2 above the top platform, slot 3 above the valley. Link walking left from the landing comes onto the bridge in about a second, and Down there drops him past the shelf onto the cave's terrace at x = -116 (`match_locations_temple.drive`). Link's jump straight up from the ruins floor peaks about 46 above it, short of the right lower platform; his double jump was not reached in the drive runs.
- The four CPUs keep mostly to the main floor, the top platform and the pillar.

### Final Destination

- Main floor: x from -85.6 to 85.6, at y = 0. The ledge-flagged end pieces are its outer 10.6 units at each end.
- Platforms: none.
- Player 1's respawn platform: appears at (16, 112.9).
- Camera box: x from -170 to 170, y from -80 to 114.
- Blast zones: x from -246 to 246, y from -140 to 188.

### The tournament stages' frames

Measured on 2026-10-13 with temporary logging in the tick hook, a debug match of about 40 seconds on each (Final Destination about 15), in world units. "Main floor" is the main floor found as above.

| Stage | Main floor x, at y | Floors' extent, x and y | Camera box top | Blast zones, x and bottom |
|---|---|---|---|---|
| Final Destination | ±85.6, 0 | ±85.6, 0 to 0 | 114 | ±246, -140 |
| Battlefield | ±68.4, 0 | ±68.4, 0 to 54.4 | 136 | ±224, -108.8 |
| Dream Land | ±77.3, 0 | ±77.3, 0 to 51.4 | 190 | ±255, -123 |
| Fountain of Dreams | ±63.3, 0 | ±63.3, -1.3 to 42.8 | 112.5 | ±198.8, -146.2 |
| Pokémon Stadium (neutral) | ±87.8, 0 | ±87.8, 0 to 25 | 120 | ±230, -111 |
| Yoshi's Story | ±56, 0 | from as far as -103 to 59.5, -33.2 to 42 | 118.3 | -175.7 and 173.6, -91 |

- **The extent is enough on five of the six.** On Battlefield, Final Destination, Dream Land and Pokémon Stadium its sides are the main floor's ends and its bottom the main floor. On Fountain of Dreams a side platform sinking into the stage takes the bottom to -1.3 for a while.
- **Not on Yoshi's Story.** Randall, the cloud circling the stage, is an enabled platform line: as it passes under the stage it drags the extent's bottom to -33.2 or -13.6, and beside the stage the extent's side out to about -103. Its blast zones are a little off centre, so the middle the snapshot looks across is x = -1. Yoshi's Story's main floor ends in slopes down to y = -3.5 at x = ±56, which `mpFloorGetLeft` and `mpFloorGetRight` follow. Randall also crosses the stage's middle beneath it, which is why a solid floor wins over a platform there.
- **Not checked**: Pokémon Stadium's other forms (no transformation came within the run) and every stage outside the six.

## Candidate hook points

By what each would signal. Every one except the first runs inside the simulation, so it runs again during resimulation and has to stay silent then.

| Signal | Where | Notes |
|---|---|---|
| A tick has finished | after `HSD_GObj_RunProcs()` in `gm_RunSimTick` (`gmscene.c`), beside `pc_slp_tick_end` | Built: `pc_a11y_match_tick`, see [The tick hook](#the-tick-hook). One hook that polls fighters, stage and items, the polling idiom of ADR-0003, and stays silent during resimulation. |
| Took damage | `Fighter_TakeDamage_8006CC7C` (`fighter.c`) | Has the fighter and the amount. Healing bypasses it. |
| Lost a stock | `ftCo_800D34E0` (`ft_0D31.c`) | Has the fighter and the attacker. Delayed for star and screen KOs. |
| Stage loaded | end of `fn_8016E730` (`gmvs.c`) | The match setup VS and Training share. Blast zones, camera box, points and collision are ready. |
| GO | `fn_8016B7F8` (`gmvs.c`) | Input is enabled here. |
| Item spawned | after `Item_80268B18` in `fn_8026C88C` (`itspawn.c`), or in `Item_8026862C` with filtering | |
| Picked up | `ftpickupitem_800948A8` (`ftpickupitem.c`) | |

Everything in the table can also be had by polling once a tick and comparing with the tick before, which keeps the fork's footprint to one line. A poll runs once, after the tick, so the `pc_net_resim()` gate covers it, and it compares whole states rather than piecing them together from events. Keying items on their serial `x1C` keeps a poll from announcing the same item twice. Neither approach escapes predicted ticks; see [Reading safely](#reading-safely) and [Open questions](#open-questions).

## Open questions

- **Predicted ticks online.** Whether an announcement waits for its tick to be confirmed, at the cost of a few ticks' delay, or speaks at once and occasionally reports a hit that rollback undoes. Still open for the match announcements' stocks, said on their tick, so a KO that rollback undoes is said; their damage waits out the settle time (`.scratch/match-announcements/spec.md`, "Online"). Items' appearances and pickups are said at once too, so a take that rollback undoes is said (`.scratch/items/spec.md`, "Online"); none has been noticed in a run.
- **Ledge grabs and held items** were not observed in the probe: where a held item's `pos` sits is unchecked, and the holder's position is a safe stand-in.
- **Most stages' state fields** beyond Pokémon Stadium and Brinstar are unnamed in the decomp.
