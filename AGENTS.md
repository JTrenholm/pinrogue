# PINROGUE — Studio-Grade 3DS Pinball Roguelite Rules

## Build & Verification (Mandatory)
- NEVER invoke `make` directly in PowerShell. Always compile via:
  `powershell -ExecutionPolicy Bypass -File .\build.ps1`
- Starting from Slice 1.5 onward, every task MUST finish with `.\build.ps1` exiting 0 and producing `pinrogue.3dsx`.
- **2-Strike Rule:** If the exact same compiler/linker error repeats twice, STOP immediately and report the root cause instead of brute-force retrying.

## Three-Tier Constants Discipline (Zero Magic Numbers)
1. **Tier 1 (`src/data/constants.h`):** Immutable hardware/world `constexpr` values inside `namespace cfg` with unit suffixes (`kTopScreenWidthPx`, `kBoardWidthPx`, `kPixelsPerMeter`, pool capacities).
2. **Tier 2 (Derived `constexpr` + `src/data/assets_dims.h`):** Viewport bounds and meter conversions derived from Tier 1; `tools/build_assets.py` auto-generates `src/data/assets_dims.h` so Python sprite sizes and C++ physics bounds never drift.
3. **Tier 3 (`src/data/tuning.h` + `sdmc:/3ds/pinrogue/tuning.cfg`):** Every gameplay-feel knob lives in `TuningConfig` with units in every variable name (`ballSaveSec`, `flipperUpRadPerSec`, `gravityMps2`) and an inline feel-range comment.

## Studio Presentation Non-Negotiables
- **Curated 24-Color Palette:** Every sprite, UI frame, tile, and particle MUST pull from `tools/palette.py` (low-contrast dark slate floor + baked wall AO; brass, cyan, violet, crimson highlights). Zero raw `#FF0000`/`#00FF00` or flat untextured gameplay rectangles.
- **Custom Pixel Font Only:** NEVER use `C2D_Text` default system font. Render all text via `PixelFont` using `romfs:/gfx/font.t3x` (`8x8` bitmap glyphs with 1px dark drop shadows, integer scale `1x`/`2x`).
- **9-Slice UI & Easing:** All panels, buttons, cards, and modals use 9-slice beveled frames and animate with `Tween` easing.
- **6-Layer Top-Screen Render Order:**
  (0) `260x380` baked floor + wall AO -> (1) animated LED table inserts -> (2) offset `(+3,+4)` cast shadows -> (3) gameplay entities with scale-pop/recoil -> (4) particles, ball ribbon trail, shockwave rings, floating pixel damage numbers -> (5) locked `60px` Left/Right metallic cabinet bezels.

## Hardware Layout & Controls
- **Top Screen (`400x240`):** `280x240` viewport (`X: 60..340`) scrolling smoothly via damped vertical look-ahead camera over `260x380` virtual board (`Select` toggles overview/lock).
- **Bottom Touch Screen (`320x240`):** Live Command Deck (Synergy bar, 3 liquid-charge cards `VOLT`/`SPLIT`/`MAGNET`, `MODS`, `DIVE`, `DEV`), switching cleanly to Level-Up Draft, Tap-a-Socket Blueprint, Shop, and 2-Board Roulette.
- **Controls:** `L`/`ZL` Left Flipper, `R`/`ZR` Right Flipper, `Down`/`A` Plunger, `D-Pad`/`CPad` Nudge, `Select` Cam Toggle, `Start` Pause, `L+R+Select` or touch `DEV` = Dev Inspector.

## Architecture & Module Boundaries (~150–350 lines per file)
- `src/core/`: Pure C++17 simulation (`event_bus.h`, `tween.h`, `rng.h`, `config_io.*`, `light_show.h`, `pinball_world.*`, `boss_system.*`, `game_state.*`, `save_system.*`). ZERO `3ds.h`/`citro2d.h` includes.
- `src/data/`: `constants.h`, `assets_dims.h`, `tuning.h`, `tables_data.h`, `items_data.h`, `boss_data.h`.
- `src/platform_3ds/`: `gfx_engine.*`, `pixel_font.*`, `ui_kit.*`, `vfx_engine.*`, `sfx_engine.*`, `game_renderer.*`, `deck_ui.*`, `dev_menu.*`.
- Box2D v2.4.1 (`PIXELS_PER_METER = 32.0f`, 60 FPS fixed step, 2 sub-steps `1/120s`, `bullet = true` on all balls).
- `Makefile` builds Box2D from `third_party/box2d/src/{collision,common,dynamics,rope}`, compiles `gfx/sprites.t3s` and `gfx/font.t3s` via `tex3ds` into `romfs/gfx/*.t3x` + `build/*.h`, links `-lcitro2d -lcitro3d -lctru -lm`.
- `ndsp` audio MUST fail silently if `dspfirm.cdc` is missing—never crash.
- Saves/config live in `sdmc:/3ds/pinrogue/` (mkdir on boot, fail gracefully if read-only).

- **3DS Stack Safety:** Keep extern "C" u32 __stacksize__ = 256 * 1024; in src/main.cpp, and ALWAYS heap-allocate 2World (std::unique_ptr<b2World>)—never place 2World on the stack (its internal 2StackAllocator is 100 KB).
