# PINROGUE STATUS (Keep <= 35 lines)

## Verified Working
- Milestone 1 COMPLETE (Slices 1.1-1.6): 142-PNG art/font + icon.png, Box2D, GfxEngine, PixelFont, 9-slice UiKit, VfxEngine, procedural ndsp SfxEngine verified on Azahar.
- Milestone 2 COMPLETE (Slices 2.1-2.4c): 6-layer GameRenderer (end-pivoted flippers, follow-cam, trails, wireframes), Live DevMenu, pop-up center save post, kickback, 2-ball multiball lock, Hold-A Dive, 3D wireform habitrail.
- Milestone 3 Slice 3.1 COMPLETE: Data catalogs (`balls_data.h`, `items_data.h`, `boss_data.h`) and binary FNV-1a `SaveSystem` (`save_system.*`, `slot_*.sav`, `settings.cfg`).
- Milestone 3 Slice 3.2 COMPLETE: `BossSystem` combat engine (patterns, telegraphed barriers/minions/jam/iron-gate, Victory Portal), `GameState` full roguelite loop (StarterPick, PrepBalls + Dread gauge, Secret Skill-Chain Vault, LevelUpDraft, BossBattle + 3 Hull Hearts, BetweenShop, 2-Board Roulette, RunSummary, launch-point auto-save), dynamic `BossDamaged` SFX, top-screen boss/socket/bezel HUD, and `DeckUi` harness in `main.cpp`.
- Milestone 3 Slice 3.2b COMPLETE: 1.5s Boss Entrance spawn invulnerability + shield ring, calibrated Boss HP (`480-950` + floor scaling) and capped combat damage (`14` base / `65` cap / `95` crit+heavy / `0.30s` cooldown), audited Prep/Boss/DREAD100% ball drain & RunSummary flow, interactive 6-socket Tap-a-Socket blueprint placement UI, tightened XP economy + 1-pick-per-draft + `REROLL (15C)`, and readable `21.5 m/s` ball speed defaults.
- Milestone 3 Slice 3.3 COMPLETE: Attract-mode `AppScreen::Title` (camera sweep + celebratory LightShow + bobbing logo), 3-slot Profile Select + A-Z Name Picker, Main Hub, 6-ball Starter Ball Picker, Meta-Shop (4 upgrades + pool unlocks), 1-shot Tutorial, full `settings.cfg` Settings + Pause + 2.0s Hold-to-Delete Profile, Colorblind mode + SFX volume + Nudge sensitivity, Balatro floating stacked card carousel, tighter XP/combo/ballSave/gravity economy, 5.0s Barrier Pulse threat, and clean `main.cpp` orchestrator.
- Milestone 3 Slice 3.3b COMPLETE: True scaled `FULL` table overview camera (`s = 240/380`, centered in `280px` viewport, 1.0x bezels/Boss HP), bottom-deck `PAUSE` button + 4-option Pause Menu (`RESUME`, `SETTINGS`, `SAVE & QUIT` using last launch-point snapshot, 2-step `ABANDON RUN`), widened `11.5x14` left outlane kickback sensor + positional fallback in `pinball_world_drains.cpp` + re-arm on floor/draft launch, `DECK (X/6)` scrollable carousel inspector inside `LevelUpDraft` & `BetweenShop`, fixed Draft/Shop card art scaling & Starter Ball stat wrap, and 1:1 touch hitbox alignment across carousel/buttons/keyboard.

## Locked Files (Do Not Modify Unless Assigned)
- build.ps1, run.ps1, Makefile, third_party/box2d/**, AGENTS.md, src/data/constants.h, tools/**, icon.png

## Open Polish Notes
- Ready for Azahar beta playtest of Slice 3.3b (`FULL` cam, launch-checkpoint `SAVE & QUIT`, kickback, `DECK` peek, touch alignment).

## Architecture Map
- src/data/         : constants.h, assets_dims.h (auto), tuning.h, tables_data.h, balls_data.h, items_data.h, boss_data.h
- src/core/         : rng.h, tween.h, event_bus.h, config_io.*, light_show.h, pinball_world*, boss_system*, game_state*, save_system.*
- src/platform_3ds/ : gfx_engine.*, pixel_font.*, ui_kit.*, vfx_engine.*, sfx_engine.*, game_renderer*, deck_ui.h, deck_ui_{carousel,menus,meta,play,screens,settings}.cpp, dev_menu.*
- tools/            : palette.py, build_assets.py, art_bosses_cards.py, art_ui_icons.py, art_extras.py, font_gen.py

## Exact Next Slice
- Milestone 4 / Beta Playtest Feedback & Polish.
