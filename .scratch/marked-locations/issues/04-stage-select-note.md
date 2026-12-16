# 04 Stage select's "No marked locations."

Status: resolved (2026-12-16)
Type: task
Blocked by: 01

Spec: `.scratch/marked-locations/spec.md`, "Stage select". Read `sss_speech.cpp` and `sss_names.cpp` first.

## What to build

- **The note**: a hovered tile whose stage has no marked locations says "No marked locations." after the stage's name, before its description, read from issue 01's table through the tile's `A11yStage`. Locked tiles, Random's roll and the stage said when the rules skip the screen get none.

## Done when

- Unit tests in the stage select speech suite: a marked stage's tile unchanged, an unmarked one with the note in its place, a locked tile and the Random tile without it.
- The stage select drive scripts' expected lines updated.
- The build, unit tests and style check pass; the `verify` skill's menus level.
- `ACCESSIBILITY.md`'s stage select part mentions the note.

## Comments

### 2026-12-16, implementation (agent)

Implemented: stage select's "No marked locations." on the hovered tile.

- **The note** (`SssSpeech::hover_words` in `sss_speech.cpp`, the words `kNoMarkedLocations` in `sss_names.hpp`): a stage tile that is neither Random nor locked adds "No marked locations." after its name when `marked_stage(A11yStage)` finds no entry, before its description ("Corneria. No marked locations. A fight on the hull ..."). Every hover goes through `hover_words` (a tile entered, a D-pad step at its press, a glide ending elsewhere), so each says it. Random's roll, "Picked ...", "Could not reach ...", the online result and the skipped scene use `tile_words` or the name alone, so they get none, as specified. Battlefield, Pokémon Stadium and Princess Peach's Castle say nothing new.
- **A choice**: a tile whose stage is missing from the names table ("Unknown stage 21") gets the note too, since nothing marks it; that case only arises from a gap in the table.
- **Tests** (`test_sss_speech.cpp`, `marked_locations.cpp` now linked into `sss_speech_test`): the three marked tiles unchanged, Onett with the note between name and description, a locked tile and the Random tile without it, Random's roll and the skipped scene without it. The `described` helper adds the note from the table, so every earlier hover test checks it for its stage; `hover_says_the_name_and_the_description_as_one` and the unknown-stage test spell it out.
- **Drive scripts**: `sss_hover.drive` waits for the note on the unmarked tiles its stick passes; `sss_steps.drive` for it on Icicle Mountain and Kongo Jungle and, with a negative lookahead, for its absence on Princess Peach's Castle and Battlefield. The other scripts that cross stage select match a stage's name as a prefix and still pass unchanged.
- **Verification**: build; `python tools/check_style.py` passes; unit tests 52 of 53, `launcher_data` the known failure; menus level 47 of 49 on the first run, `launcher_a11y` and `launcher_update` timing out on a launcher wait, both passing on an unchanged rerun. The online level was not run: nothing in steering, the pad hook or the online path changed, and `css_net.drive`'s stage waits are prefixes the note does not break.
- **Docs**: `ACCESSIBILITY.md` (the character select and stage select bullet, and the Locations bullet), `CHANGELOG.md`'s marked locations line, `CLAUDE.md`'s Marked locations status line, the `verify` skill's `sss_hover` and `sss_steps` entries.
