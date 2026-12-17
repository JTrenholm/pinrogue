# PINROGUE STATUS (Keep <= 35 lines)

## Verified Working
- Slices 1.1-1.4: constants, rng, tween, event_bus, tuning, 142-PNG art/font library + icon.png.
- Slice 1.5: pinrogue.3dsx verified on Azahar (256KB stack, Box2D, dual tex3ds, GfxEngine, PixelFont, 9-slice UiKit).

## Locked Files (Do Not Modify Unless Assigned)
- build.ps1, run.ps1, Makefile, third_party/box2d/**, AGENTS.md, src/data/constants.h, tools/**, icon.png

## Architecture Map
- src/data/         : constants.h, assets_dims.h (auto), tuning.h, tables_data.h, items_data.h, boss_data.h
- src/core/         : rng.h, tween.h, event_bus.h, config_io.*, light_show.h, pinball_world.*, boss_system.*, game_state.*, save_system.*
- src/platform_3ds/ : gfx_engine.*, pixel_font.*, ui_kit.*, vfx_engine.*, sfx_engine.*, game_renderer.*, deck_ui.*, dev_menu.*
- tools/            : palette.py, build_assets.py, art_bosses_cards.py, art_ui_icons.py, art_extras.py, font_gen.py

## Exact Next Slice
- Slice 1.6 (Antigravity Orchestrator): VfxEngine, procedural ndsp SfxEngine (silent fail), interactive Polish Showcase main.cpp.
