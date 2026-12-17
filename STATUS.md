# PINROGUE STATUS (Keep <= 35 lines)

## Verified Working
- Step 0: devkitPro 3ds-dev, Azahar, Box2D v2.4.1, Python Pillow .venv, build.ps1, run.ps1, AGENTS.md.

## Locked Files (Do Not Modify Unless Assigned)
- build.ps1, run.ps1, third_party/box2d/**, AGENTS.md

## Architecture Map
- src/data/         : constants.h, assets_dims.h (auto), tuning.h, tables_data.h, items_data.h, boss_data.h
- src/core/         : rng.h, tween.h, event_bus.h, config_io.*, light_show.h, pinball_world.*, boss_system.*, game_state.*, save_system.*
- src/platform_3ds/ : gfx_engine.*, pixel_font.*, ui_kit.*, vfx_engine.*, sfx_engine.*, game_renderer.*, deck_ui.*, dev_menu.*
- tools/            : palette.py, build_assets.py, art_bosses_cards.py, font_gen.py

## Exact Next Slice
- Slice 1.1 (Aider+Qwen 0%): Create src/data/constants.h, src/core/rng.h, src/core/tween.h.
