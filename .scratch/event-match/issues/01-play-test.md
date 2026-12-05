# 01 Play test by ear

Status: ready-for-human
Type: task

The Event Match list went straight to implementation without a spec (`src/pc/a11y/event_match_reader.hpp` describes what it says; the primer is `docs/a11y/native-menus.md`, "Event Match in detail"). The maintainer listens with NVDA and judges the wording.

## What to try

- **The opening.** Open Event Match from 1P Mode: the count of events, the first event, the keys and its description. Back out and in again: the keys are said on the run's first opening only.
- **Moving.** Walk the list with Up and Down, and skip with X and Y. Is "Lv. 4, Dino-wrangling" clear, and is the order right: row, fighter, record, then description? Is the fighter's bare name ("Mario") clear, or does it want a word such as "as Mario"?
- **The ends.** The game is silent at the top and bottom of the list, and so is the fork. Is the silence enough, or should the ends be said?
- **Cleared events and records.** With a save holding cleared events (`python tools/a11y/make_save.py events --play`), hear "cleared" and the records: a time as the screen draws it, "01:23 45", and a score as its number. Does the time read well by ear?
- **After an event.** Play an event and come back to the list: the opening says the event just played with its new record.

## Done when

The maintainer's findings are recorded below, each either fixed or filed as its own issue, and `CLAUDE.md`'s status line says Event Match was play-tested.
