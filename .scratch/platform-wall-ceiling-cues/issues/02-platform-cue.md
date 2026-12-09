# 02 The platform cue

Status: resolved (2026-12-09)
Type: task
Blocked by: 01

Spec: `.scratch/platform-wall-ceiling-cues/spec.md`, "The platform cue", "The silences", "The sounds", "The settings rows" and "The previews". Read `docs/a11y/cues.md` ("Drivers", "The gap warning", "Preview") and `gap_warning.hpp` first: the nearest driver.

## What to build

- **The driver**: a pure function from the snapshot and the cue's values to a pulsed voice's targets, or none: on the ground in play with the floor under your feet flagged as a platform. Centred, at a fixed pace and level.
- **The sound**: the soft, woody placeholder the spec describes, made in `cue_sounds.cpp`, the lower of the platform family (issue 03 adds the higher), in a register clear of the existing cues.
- **The cue**: registered with `add_cue` ("Platform cue") after the ledge warning's rows: switch on by default, volume, Preview, boost a tuning value; its pace and level tuning values. Description in a player's words: it sounds while you stand on a platform you can drop through with a down press.
- **The preview**: a few pulses at its pace and level.

## Done when

- Driver tests with hand-written snapshots: on a platform, on solid floor, in the air, dropping through, and the usual silences (paused, before GO, out, outside a match); the preview's moments.
- A drive script on Battlefield (31), from `match_ledge_battlefield.drive`'s moves: a jump onto a side platform starts the cue, a down press stops it as you drop through, and landing on the main floor leaves it silent. It joins the `verify` skill's level for match cues, with its expected lines.
- The menu scripts read the new rows, their step counts updated.
- The build, unit tests and `python tools/check_style.py` pass; the `verify` skill's quick and menus levels with `MELEE_A11Y_CUES=1`.
- `docs/a11y/cues.md` gains "The platform cue"; `ACCESSIBILITY.md` and `CHANGELOG.md` (under `## Unreleased`, `### New`) say it; `CLAUDE.md`'s status list gains the feature's line, naming its play test, issue 05.

## Comments

### 2026-12-09, implementation (agent)

Implemented: the platform cue, a quiet, slow, centred knock while you stand on a platform, registered after the ledge warning with its switch, volume and Preview in Cue and sound settings.

- **The driver** (`platform_cue.hpp`, `platform_cue.cpp`): `on_platform` is issue 01's test, `!you.airborne && below.found && below.platform`; `platform_cue` adds `you_in_play` and returns centred targets at the mapping's pace and level, or none. No state and no hold: dropping through (`Pass`) is in the air, so the cue stops on the tick you leave the platform, and starts again on the tick you land on one. `platform_cue_preview` is `preview_pulses` knocks at its pace and level, centred.
- **Its values**: `platform_cue.interval` (seconds, its lowest setting `kPlatformFastestInterval`) and `platform_cue.level` (%, the knock's gain under the cue's volume), tuning values; `platform_cue.boost` 1. The defaults are a first proposal, in `PlatformMapping`.
- **The sound**: `wood_sound(hz)` in `cue_sounds.cpp`, declared in `cue_sounds.hpp`: a damped tone at `hz` with the next two modes of a wooden bar struck free, 2.76 and 5.40 times higher, each dying faster, 140 ms after the lead-in, peak-normalised to 0.9. The platform cue plays it at 165 Hz (`kPlatformHz` in `match_cues.cpp`), between the gap hum's 120 Hz (heard only in the air, so never beside it) and the opponent's lowest 200 Hz; a run's dump shows it at 165 Hz, centred. Its peak in the mix is well under the other cues' (about -16 dB against their -2 to -6 dB at their own levels), as "quiet" asks; with a low fundamental it may be too quiet on small speakers, which the play test (issue 05) judges through the level.
- **Drive script**: `tools/a11y/match_platform_battlefield.drive` (debug match on Battlefield): the jump onto the left platform starts the cue, Down stops it on the same tick the ledge warning starts over the main floor, and a pause on the main floor shows no platform start on the way. `run_level.py` counts one start and one stop (`PLATFORM_ONCE`). It joins the quick level's match set in the `verify` skill, with its expected lines and a dump check (`--band 140 190 --threshold 0.3`).
- **Menus**: `launcher_a11y.drive` reads the three new rows and plays Preview platform cue to its end on the way up; `port_menu_a11y.drive` reads them and steps nine rows up instead of six to Ledge warning distance.
- **Verification**, quick and menus levels with `MELEE_A11Y_CUES=1`: build with the "Rollback sections" line; `python tools/check_style.py` passes; unit tests 49 of 50, `launcher_data` the known failure (new suite `platform_cue`; `match_cues` gains registration, the knock's shape, start and stop on a drop, and the preview's onsets); the match cues' ten scripts with the new one and `menus` in one call, 50 of 59 at first: the nine failures were the GPU's device lost (`Creating the IDXGISwapChain1 failed ... 0x80070005`) mid-run, all nine passing on an unchanged rerun. A `MELEE_A11Y_CUE_PREVIEW=platform_cue` title run with the dump: two knocks a pace apart, 165 Hz, centred. Online not run: the change reads only the snapshot issue 01 checked online and adds no hook.
- **Met by other scripts**, uncounted: the platform cue starts and stops on each platform Link stands on in `match_gap_battlefield` and `match_ledge_battlefield` (their pauses stop and restart it), on Pichu's in `results_teams` and on Link's in `ten_man_clear`.
- **For issue 03.** The higher sibling of the family is `wood_sound(<higher hz>)` on a voice made as `platform_spec` in `match_cues.cpp` makes the platform cue's (pulsed, fixed pitch, `lowest_pitch` 1, `fastest_interval` its pace's lowest); the platform-above cue's register is free to choose above 165 Hz, keeping clear of the ledge chord's 660 and 880 Hz. The ceiling cue's "duller, muffled thud" is a new builder beside it. Register the two cues right after `m_platform` (before `m_appearance_cue`), so their rows follow the platform cue's, and add their rows to both menu scripts before the item appearance cue's (the port menu's Up count from Preview item's position cue grows by three a cue).
- **Voice budget, for issues 03 and 04.** The engine has 32 voices (`kMaxVoices`); with the platform cue and its preview twin 24 are taken (the match cues' 22 and the two speech voices). Issue 03's two cues with their twins take 28, issue 04's two wall voices with theirs 32: exactly full, so anything more is refused (`cue <name> refused`). Raising `kMaxVoices` costs only the array.
