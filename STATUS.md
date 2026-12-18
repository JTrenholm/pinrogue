# PINROGUE STATUS (Keep <= 35 lines)

## Verified Working
- Milestone 1 COMPLETE (Slices 1.1-1.6): 142-PNG art/font + icon.png, Box2D, GfxEngine, PixelFont, 9-slice UiKit, VfxEngine, procedural ndsp SfxEngine verified on Azahar.
- Milestone 2 COMPLETE (Slices 2.1-2.4c): 6-layer GameRenderer (end-pivoted flippers, follow-cam, trails, wireframes), Live DevMenu, pop-up center save post, kickback, 2-ball multiball lock, Hold-A Dive, 3D wireform habitrail.
- Milestone 3 Slice 3.1-3.3b COMPLETE: Data catalogs, binary FNV-1a `SaveSystem`, `BossSystem`, `GameState` loop, Attract/Profiles/Hub/BallSelect/MetaShop/Tutorial/Settings/Pause, Balatro carousel, scaled `FULL` cam, launch-point `SAVE & QUIT`, `DECK (X/6)` inspector.
- Milestone 3 Slice 3.4 COMPLETE: 30 new sprites (`bg_{foundry,casino,void,cosmic}`, 5 Mega/Final bosses, 3 mountable pieces `sawblade`/`grav_well`/`coin_mint`, `hazard_gear`, `hazard_warp`, 6 full-art cards, 10 `20x20` item icons).
- Milestone 3 Slice 3.5 COMPLETE: 5 distinct biome layouts (`tables_biomes.cpp`), twin overhead wireform ramps, upper 3rd flippers, rotating gear hazards, linked warp portals (`1.0s` CD), all 7 bosses incl. `AstralWeaverMega` WarpBlink + 3-stage `CosmicCoreFinal` (3-ball Meltdown + Hard/Infinite unlock), 24-item catalog with Sawblade/GravWell/CoinMint/NovaBlast/PinTurret/CursedPact, scalable card/icon compositing, Biome+Mutator Roulette, and `DevMenu` Biome+Boss jumper.

## Locked Files (Do Not Modify Unless Assigned)
- build.ps1, run.ps1, Makefile, third_party/box2d/**, AGENTS.md, src/data/constants.h, tools/**, icon.png

## Open Polish Notes
- Ready for Azahar playtest of all 5 biomes, hazards, 3-stage Floor 20 Final Boss, and new cards/socket pieces.

## Architecture Map
- src/data/         : constants.h, assets_dims.h (auto), tuning.h, tables_data.h, tables_biomes.cpp, balls_data.h, items_data.h, boss_data.h
- src/core/         : rng.h, tween.h, event_bus.h, config_io.*, light_show.h, pinball_world*, boss_system*, game_state*, save_system.*
- src/platform_3ds/ : gfx_engine.*, pixel_font.*, ui_kit.*, vfx_engine.*, sfx_engine.*, game_renderer*, deck_ui*, dev_menu.*
- tools/            : palette.py, build_assets.py, art_bosses_cards.py, art_ui_icons.py, art_extras.py, font_gen.py

## Exact Next Slice
- Milestone 4 / Beta Playtest Feedback & Polish.