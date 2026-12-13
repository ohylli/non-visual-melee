# 10 The arm64 Mac build often gets no runner

Status: needs-triage
Type: task

Spec: `.scratch/macos-port/spec.md`. Background: issue 06, whose comment first noted the queue, and the macOS job in `.github/workflows/a11y.yml`.

Parked on 2026-12-13: the maintainer decided not to act on this yet. Read it again when the missing arm64 zip starts to matter, for example once Mac players depend on `ci-latest` or a Mac release, or when GitHub retires `macos-15-intel`.

## The problem

The `macOS (arm64)` job on GitHub's `macos-15` runner is often cancelled before it starts. In the 30 runs of `a11y.yml` up to 2026-12-07, it was cancelled 16 times, failed twice and passed 12 times. Each cancelled job waited about 15 minutes, ran no step and had no runner. Its annotations:

- "The job was not acquired by Runner of type hosted even after multiple attempts"
- "Due to capacity constraints, jobs targeting macOS arm64 runners may experience longer queue times."

The `macOS (x86_64)` job on `macos-15-intel` always got a runner. With a runner, the arm64 build takes about 7 minutes. A cancelled job leaves the arm64 zip out of `ci-latest`. The Windows and Intel zips still publish, as the workflow's header comment says. A rerun of the job (`gh run rerun <run> --job <job id>`) usually gets a runner.

## Alternatives researched (2026-12-13)

Two third-party runner services, used with a `runs-on:` label change:

- **Blacksmith** ([docs](https://docs.blacksmith.sh/blacksmith-runners/overview), [pricing](https://www.blacksmith.sh/pricing)):
  - Mac runners on Apple Silicon M4, macOS 15, 26 and 27 (`blacksmith-6vcpu-macos-15`). The docs say they are available on demand without queueing.
  - Free tier: 3,000 Linux minutes a month per organization, no credit card. A Mac minute counts as 20, so about 150 Mac minutes. After that, $0.08 a minute.
  - At about 22 dev pushes a month and 7 minutes a build, the arm64 job alone would use about the free tier.
  - Its open-source program asks for a permissive licence, which the fork does not have.
  - This is the better fit.
- **Depot** ([runner types](https://depot.dev/docs/github-actions/runner-types), [pricing](https://depot.dev/pricing)):
  - Mac runners on Apple Silicon (M2 for macOS 15, M4 for macOS 26 and 27), $0.08 a minute.
  - No free tier: a 7-day trial, then at least $20 a month.
  - Its docs warn that Mac jobs can queue at busy times, because Apple's licensing keeps its Mac capacity from growing on demand.

Neither offers Intel Macs, so `macOS (x86_64)` stays on GitHub either way. GitHub retires `macos-15-intel`, its last Intel Mac image, in fall 2027. After that the Intel zip needs another answer: cross-compiling, or dropping it.

## The blocker: an organization

Both services work only with repositories owned by a GitHub organization. Blacksmith: "limited to GitHub organizations and not available for personal repositories" ([quickstart](https://docs.blacksmith.sh/introduction/quickstart)). Depot says the same in its [overview](https://depot.dev/docs/github-actions/overview). `ohylli/non-visual-melee` is under a personal account, so it would move to a free organization first.

Before a move, check what it would break:

- **The update check** (the repository named in `src/pc/a11y/update_hooks.cpp`). Released builds ask GitHub's API for `ohylli/non-visual-melee`'s releases. GitHub redirects a transferred repository, but the check must follow that redirect, or released builds stop finding updates.
- **Every other mention** of `ohylli/non-visual-melee`: `ACCESSIBILITY.md`, `CHANGELOG.md`, CLAUDE.md, the `release` skill, `tools/a11y/release_notes.py`, and the tests and canned release lists under `tools/a11y/` and `src/pc/a11y/`.
- **The `upstream` remote** and the `ci-latest` release links.

## Running on a public repository

`a11y.yml` runs only on pushes to `dev` and on `a11y-v*` tags, never on pull requests, so code from a fork's pull request would never reach a paid runner. `linux-a11y.yml` runs on pull requests but would stay on GitHub's runners.

## Done when

The maintainer has decided between these:

- keep GitHub's runners and rerun cancelled jobs;
- move the repository to an organization and the arm64 job to Blacksmith (or Depot), after checking the list above;
- something else, such as building the Mac zips only for releases.

The chosen change is made, and CLAUDE.md's CI paragraph and the `verify` skill are updated to match.
