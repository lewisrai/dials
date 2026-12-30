# AGENTS.md

## Project

Single-target Pebble watchface for `gabbro` written in C against the Pebble SDK. `src/c/dials.c` is the entire app entrypoint. `package.json` owns the watchface UUID, `gabbro` target, `health` capability, and `FACE` bitmap resource (`resources/face.png`); there is no JS or worker code.

`load()` stacks a transparent full-screen overlay `Layer` over a static `BitmapLayer`. `resources/face.png` holds the black/`#AAAAFF` static dial; `overlay_update()` draws dynamic content (weekday, month digits, hands, and center hub) using `GColorPastelYellow`, `GColorWhite`, and `GColorBlack`. Dial geometry is duplicated between `resources/face.py` and C (`overlay_update()`, `draw_date()`, `draw_number()`, and hand pivots; for example, the subarea center distance of `50`); update both when moving dials.

`draw_hand()` is intentionally integer-only: `int32_t` Q16 fixed-point math with shifts, direct `sin_lookup`/`cos_lookup` calls (the SDK handles trig wrapping), and scanline `graphics_fill_rect` spans. It uses one integer division for `minor_step_p16`; do not introduce floating point.

## Commands

- Build: `.venv/bin/pebble build` (output `build/dials.pbw`).
- Format C: `clang-format -i src/c/dials.c` (`.clang-format` enforces 4-space indentation, left-aligned pointers, and 100 columns).
- No test suite. The Pebble SDK emulator does not work in this environment, so `pebble build` is the available verification step.

`wscript` globs `src/c/**/*.c`, so new C sources need no file-list edit. Do not edit generated files under `build/` (`build/`, `.venv/`, and `.lock-waf_linux_build` are ignored).

## Artwork workflow

- `resources/face.py` is a Krita Scripter script, not a Pebble build input or standalone CPython script. Run it from Krita with an active 260x260 RGBA/U8 document and an unlocked paint layer at the origin; it replaces that layer with black/`#AAAAFF` artwork.
- Save/export the result as `resources/face.png` (`RESOURCE_ID_FACE`) and rebuild. Editing `face.py` alone does not change the watchface.
- Krita's Scripter needs Qt Python bindings. On this Arch-based machine install `python-pyqt6` if Python plugins fail to load; `.venv` cannot run `face.py` because the `krita` module exists only inside Krita.
- Add new Pebble resources under `resources/` and declare them in `package.json` under `pebble.resources.media`.

## Constraints

- Do not change the UUID, `targetPlatforms`, or `capabilities` in `package.json` unless the task requires it; changing the UUID makes it a different watchface, and code using health APIs needs the declared `health` capability.
