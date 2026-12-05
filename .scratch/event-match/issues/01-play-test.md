# 01 Play test by ear

Status: resolved (2026-12-05)
Type: task

The Event Match list went straight to implementation without a spec (`src/pc/a11y/event_match_reader.hpp` describes what it says; the primer is `docs/a11y/native-menus.md`, "Event Match in detail"). The maintainer listens with NVDA and judges the wording.

## What to try

- **The opening.** Open Event Match from 1P Mode: the count of events, the first event, the keys and its description. Back out and in again: the keys are said on the run's first opening only. They come late in a long opening, so a quick first Down cuts them off for the whole run: should they come right after the count of events instead, or again until heard whole?
- **Moving.** Walk the list with Up and Down, and skip with X and Y. Is "Lv. 4, Dino-wrangling" clear, and is the order right: row, fighter, record, then description? Is the fighter's bare name ("Mario") clear, or does it want a word such as "as Mario"?
- **The ends.** The game is silent at the top and bottom of the list, and so is the fork. Is the silence enough, or should the ends be said?
- **Cleared events and records.** With a save holding cleared events (`python tools/a11y/make_save.py events --play`), hear "cleared" and the records: a time as the screen draws it, "01:23 45", and a score as its number. Does the time read well by ear?
- **After an event.** Play an event and come back to the list: the opening says the event just played with its new record.

## Done when

The maintainer's findings are recorded below, each either fixed or filed as its own issue, and `CLAUDE.md`'s status line says Event Match was play-tested.

## Answer

The maintainer played it with NVDA and found it good, with two findings, both fixed:

- **X and Y.** "X and Y to skip nine" left unsaid which way each goes. The screen has no words for the keys (its only hint is a scroll arrow at each end of the list), so the keys now say "X to skip nine down, Y nine up".
- **The time.** "High score, time: 01:01 45" left the maintainer asking what the 45 was: the screen sets the hundredths apart with a space, which by ear sounds like a number of its own. A time is now said with a decimal point, "01:01.45".

The rest stood as built: the opening, the order of an event's parts, the fighter's bare name, the silent ends and the keys on the first opening alone.
