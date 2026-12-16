# Changelog

## v1.0.0 - 2026-12-15

First release.

- Thirteen looks cut together with hard cuts, strobing, film grain, halation, gate weave and film-edge numbers.
- The ECLECTIC DESIGNS title on the frosted blue shot.
- macOS screensaver bundle (universal, macOS 11 or later).
- Windows screensaver (64-bit, all monitors, preview support).
- Linux XScreenSaver module.
- Browser version in `web/index.html`.

Changes to the source in this release:

- **Renamed to Light Leak** (was "Eclectic Designs Screensaver"), after the light leaks that run through
  every shot. Files, folders, the macOS bundle, the Windows `.scr` and the Linux program are renamed to
  match. The ECLECTIC DESIGNS title card is unchanged.
- **Windows build rewritten from Go to C.** `windows/light-leak.c` replaces the Go sources and is
  built with mingw-w64 (`sh windows/build.sh`). It shares `shaders/shaders.h` and the title and
  film-edge-number code with the Linux build, behaves the same as before (`/s`, `/p`, `/c`, `/w`), and now
  shows as "Light Leak" in the Screen Saver list.
- `shaders/gen.py` no longer writes `windows/shaders.go`.
- Added the GitHub Actions workflow the README refers to (`.github/workflows/build.yml`).
- Added `.gitignore` and this changelog.
