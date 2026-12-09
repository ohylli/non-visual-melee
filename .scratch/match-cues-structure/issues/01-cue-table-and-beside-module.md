# 01 Match cues: a table of cues and a beside-you module

Status: needs-triage
Type: task

Raised by the review of the platform, wall and ceiling cues (`.scratch/platform-wall-ceiling-cues/`, review commit a8006a47), as design debt that predates them and that they grew. Nothing here changes what a player hears. Best looked at once play tests 05 to 08 of that feature have settled which cues stay and how they sound, since they may add or merge cues.

## The problem

### Adding a cue touches about a dozen places in `match_cues.cpp` and `match_cues.hpp`

Each cue is wired by hand in parallel lists that must be kept in step:

- the `add_cue` registration and its values group in the constructor's initialiser list;
- the voice ids as members, and a `VoiceSpec` built and added in the constructor;
- the preview voice, a field of `PreviewVoices` and an `add_voice(preview_of(...))` line;
- the `Preview` enum, the if-chain in `preview_named` and the `switch` in `preview_frame`;
- the voice lists in `silence()` and `stop_preview()`;
- the driver's call and `play(...)` in `tick()`;
- the group indices `test_match_cues.cpp` counts, which shift with every cue inserted.

A cue left out of one list fails quietly: a voice that keeps sounding after a silence, or a preview that never stops.

### The wall cue depends on the ledge warning's module

`beside_targets`, the mapping both cues share (pan from full side at the range towards a pan floor, gain from a level floor to full), lives in `ledge_warning.hpp`. Beside it, `LedgeTargets` and `WallTargets` are the same struct, and the two previews (`ledge_warning_preview`, `wall_cue_preview`) repeat the same left-then-right timing.

## What to consider

- **A cue table.** One entry per cue holding its id, display name, voices, preview voices and preview function, so that registration, `silence()`, `stop_preview()` and the preview's dispatch walk the table instead of hand-kept lists. A new cue becomes one entry plus its driver's call in `tick()`.
- **A beside-you module** (say `beside_cue.hpp`) holding `beside_targets`, one left-and-right targets struct, and the shared left-then-right preview timing, which both the ledge warning and the wall cue use.
- **The tests' group indices**, found by id rather than by position, so inserting a cue no longer shifts them.

## Constraints

- The voices must be added to the engine in the same order with the same specs: the engine's voice budget (`kMaxVoices` in `cue_engine.hpp`) and the alternation between paired voices (the second voice of a pair names the first) depend on it.
- The settings rows must keep their order, ids and values, so existing `a11y.ini` files and the menu drive scripts read the same.
- The ledge warning and the wall cue must sound exactly as before: their driver tests and drive scripts are the check.

## Done when

To be decided at triage: whether to do both parts, one, or neither.
