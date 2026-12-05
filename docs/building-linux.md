# Non-Visual Melee on Linux

Linux support is community-maintained: it was contributed by a Linux player,
and the maintainer, who plays on Windows, does not build or test it. There is
no Linux download of Non-Visual Melee yet: on Linux (x86-64) it is built from
source. It has been built and played on NixOS with Orca; other distributions
have not been tried yet.

Each push to `dev` and each pull request also builds the game on Ubuntu 24.04
in CI (`.github/workflows/linux-a11y.yml`), with Prism built from source as
below, and runs its tests. That build is a check, not a download.

## Building

Non-Visual Melee is built with the base port's instructions in
[building.md](building.md). Beyond those it needs the eSpeak NG development
files (`libespeak-ng-dev` on Debian and Ubuntu).

### Prism, the screen reader library

Prism is downloaded by the build. Its Linux release needs Spiel's client
library (`libspiel-1.0.so.1`), which few distributions ship. Without it, build
Prism from its source without Spiel and pass its install folder to CMake as
`-DA11Y_PRISM_DIR=<folder>`. On NixOS, `nix build github:ethindp/prism/v0.18.2`
builds such a Prism.

## Starting the game

Start the game from a terminal with `build/melee`, or `build/melee <disc
image>` to skip Choose Disc and its file dialog.

## How it speaks

- **Menus** speak through Orca when it is running, otherwise through Speech
  Dispatcher.
- **Match announcements** speak with eSpeak NG voices, played through the
  game's own sound. Your voice and the opponents' voice start as two
  different voices; every eSpeak NG voice can be chosen in Voice settings.

The rest of the game is as the
[Non-Visual Melee guide](https://github.com/ohylli/non-visual-melee/blob/master/ACCESSIBILITY.md)
describes it.
