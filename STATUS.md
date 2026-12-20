# PINROGUE STATUS (Keep <= 35 lines)

## Release Status: V1.0 Gold Master (Audit Complete — Pending Final Hardware Smoke Test)
- **Catalogs:** 24 Starter Balls (`balls_data.h`), 185 items (cards/relics/helpers/30 socket pieces), 18 bosses (`OrbitSplit`, `StationaryTurret`, `SiphonDrain`, `MortarBarrage`, `ShieldPlates`), 10 lint-clean biomes (`0` geometry warnings), 60 progressive trials, 96 ball marks, 4-slot Shop (Flip & Flop + Diaballo), Free Play 10-biome arcade high-score mode.
- **Core Loop:** 5-Act 20-floor campaign (Normal / Hard 3-wave Final Boss / Infinite). Surviving the Prep timer converts spare Prep Balls into `+Hull`, `+15% Boss DMG`, and bonus Coins.
- **Secret Portal & Bonus Rooms:** `2 Ramps + Full Drop Bank` once per floor (Voidwalker: `1 Ramp + Drop Bank`, 24s timer, 2x loot) opens the Secret Portal into Coin Rush or Shadow Mini-Boss.
- **1-Use Cards & Card Boost:** Active cards are 1-use (`CARD BOOST` scales next cast; MK II adds `+30%` Echo). Zero recharge-bar jargon; guards block card cast, sacrifice dive, and pause exploits during overlays, bonus rooms, or shooter launch.
- **Controls (Old 3DS & New 2DS XL Compatible):** `L`/`R` (`ZL`/`ZR`) Flippers, `D-Pad` Nudge, `Circle Pad L/R` scroll 1-Use Cards, `X`/`Y` Cast Card, `A` Launch / Hold `A` Sacrifice Dive, `Select` Cam Toggle (`FLLW`/`FULL`), `Start` Pause, `L+ZL+ZR+R+SELECT` hidden Dev Tuner. Footer: `CAM VIEW | PAUSE` (no `DEV`/`WIRE`).
- **Save & Audio:** Binary FNV-1a `SaveSystem` (`kSaveVersion = 4`, unchanged), silent `ndsp` fallback without `dspfirm.cdc`, clean `BgmTrack` transitions across Play/Boss/Shop/Bonus/Summary/Pause/Free Play.

## Verified Passing
- `.\build.ps1` compiles `pinrogue.3dsx` with 0 errors and 0 warnings in `src/`.
- `python tools\lint_tables.py` reports 0 geometry warnings across all 10 biomes.

## Locked Files (Do Not Modify Unless Assigned)
- `build.ps1`, `run.ps1`, `Makefile`, `third_party/box2d/**`, `AGENTS.md`, `src/data/constants.h`, `tools/**`, `icon.png`, `SaveSlot` / `ActiveRunSave` (`kSaveVersion = 4`), `src/data/tables_biomes*.cpp`

## Architecture Map
- `src/data/`         : constants.h, assets_dims.h (auto), tuning.h, tables_data.h, tables_biomes.cpp, tables_biomes2.cpp, tables_floor_gen.cpp, balls_data.h, items_types.h, items_*.inc, items_data.h, boss_data.h, challenges_data.h
- `src/core/`         : rng.h, tween.h, event_bus.h, config_io.*, light_show.h, pinball_world*, boss_system*, challenge_system.*, item_effects*, game_state*, save_system.*
- `src/platform_3ds/` : gfx_engine.*, pixel_font.*, ui_kit.*, vfx_engine.*, sfx_engine.*, game_renderer*, deck_ui*, dev_menu.*
- `tools/`            : palette.py, build_assets.py, art_bosses_cards.py, art_ui_icons.py, art_extras.py, font_gen.py, lint_tables.py
