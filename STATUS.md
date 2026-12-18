# PINROGUE STATUS (Keep <= 35 lines)

## Verified Working
- Milestone 1 COMPLETE (Slices 1.1-1.6): 142-PNG art/font + icon.png, Box2D, GfxEngine, PixelFont, 9-slice UiKit, VfxEngine, procedural ndsp SfxEngine verified on Azahar.
- Milestone 2 COMPLETE (Slices 2.1-2.4c): 6-layer GameRenderer (end-pivoted flippers, follow-cam, trails, wireframes), Live DevMenu, pop-up center save post, kickback, 2-ball multiball lock, Hold-A Dive, 3D wireform habitrail.
- Milestone 3 Slice 3.1 COMPLETE: Data catalogs (`balls_data.h`, `items_data.h`, `boss_data.h`) and binary FNV-1a `SaveSystem` (`save_system.*`, `slot_*.sav`, `settings.cfg`).
- Milestone 3 Slice 3.2 COMPLETE: `BossSystem` combat engine (patterns, telegraphed barriers/minions/jam/iron-gate, Victory Portal), `GameState` full roguelite loop (StarterPick, PrepBalls + Dread gauge, Secret Skill-Chain Vault, LevelUpDraft, BossBattle + 3 Hull Hearts, BetweenShop, 2-Board Roulette, RunSummary, launch-point auto-save), dynamic `BossDamaged` SFX, top-screen boss/socket/bezel HUD, and `DeckUi` harness in `main.cpp`.
- Milestone 3 Slice 3.2b COMPLETE: 1.5s Boss Entrance spawn invulnerability + shield ring, calibrated Boss HP (`480-950` + floor scaling) and capped combat damage (`14` base / `65` cap / `95` crit+heavy / `0.30s` cooldown), audited Prep/Boss/DREAD100% ball drain & RunSummary flow, interactive 6-socket Tap-a-Socket blueprint placement UI, tightened XP economy + 1-pick-per-draft + `REROLL (15C)`, and readable `21.5 m/s` ball speed defaults.

## Locked Files (Do Not Modify Unless Assigned)
- build.ps1, run.ps1, Makefile, third_party/box2d/**, AGENTS.md, src/data/constants.h, tools/**, icon.png

## Open Polish Notes
- M3 Slice 3.3: Full Attract/Title/Profile Select UI, Balatro card carousel, Tap-a-Socket Modder, and Settings UI.

## Architecture Map
- src/data/         : constants.h, assets_dims.h (auto), tuning.h, tables_data.h, balls_data.h, items_data.h, boss_data.h
- src/core/         : rng.h, tween.h, event_bus.h, config_io.*, light_show.h, pinball_world*, boss_system*, game_state*, save_system.*
- src/platform_3ds/ : gfx_engine.*, pixel_font.*, ui_kit.*, vfx_engine.*, sfx_engine.*, game_renderer*, deck_ui*, dev_menu.*
- tools/            : palette.py, build_assets.py, art_bosses_cards.py, art_ui_icons.py, art_extras.py, font_gen.py

## Exact Next Slice
- Slice 3.3: Full Title/Profile Menu, Floating Card Carousel, Tap-a-Socket Modder & Settings Screen.
