# Changelog

Changes in this fork relative to [vyneves/vibesim](https://github.com/vyneves/vibesim).
Format based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased] - 2026-12-07

Based on upstream commit `69d59ec`.

### Fixed
- Build with GCC 15.2: avoid `internal compiler error: in nonnull_arg_p` by including `<cstdio>`,
  `<cstdlib>` and `<cstring>` in the global module fragment of `vs.render`, `vs.app` and `vs.ui`.
- Interactive window opening larger than the screen on small displays (for example 1366x768):
  the initial size is now limited to 90% of the smallest connected display. `--screenshot` runs
  keep the requested size.

### Added
- `WSL.md`: why this fork exists, how to build and run on WSL2 + WSLg, and known issues.
- `CHANGELOG.md`.
