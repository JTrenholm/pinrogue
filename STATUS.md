# PINROGUE STATUS (Keep <= 35 lines)

## Verified Working
- Step 0: Toolchain, Box2D v2.4.1, Python Pillow .venv, build.ps1, run.ps1.
- Slices 1.1?1.2: constants.h, rng.h, tween.h, event_bus.h, tuning.h.
- Slices 1.3-1.4: Complete 77-sprite + 64-glyph (141 PNG) art/font library; tex3ds packs both atlases cleanly.

## Locked Files (Do Not Modify Unless Assigned)
- build.ps1, run.ps1, third_party/box2d/**, AGENTS.md, src/data/constants.h

## Architecture Map
- src/data/         : constants.h, assets_dims.h (auto), tuning.h, tables_data.h, items_data.h, boss_data.h
- src/core/         : rng.h, tween.h, event_bus.h, config_io.*, light_show.h, pinball_world.*, boss_system.*, game_state.*, save_system.*
- src/platform_3ds/ : gfx_engine.*, pixel_font.*, ui_kit.*, vfx_engine.*, sfx_engine.*, game_renderer.*, deck_ui.*, dev_menu.*
- tools/            : palette.py, build_assets.py, art_bosses_cards.py, font_gen.py

## Exact Next Slice
- Slice 1.5 (Antigravity Orchestrator): Makefile (Box2D + dual tex3ds), gfx_engine, pixel_font, ui_kit, visual harness.
