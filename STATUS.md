# PINROGUE STATUS (Keep <= 35 lines)

## Verified Working
- Milestone 1 COMPLETE (Slices 1.1-1.6): 142-PNG art/font + icon.png, Box2D, GfxEngine, PixelFont, 9-slice UiKit, VfxEngine, procedural ndsp SfxEngine verified on Azahar.
- Milestone 2 Slice 2.4c COMPLETE: Tangent inlane-to-flipper seams, pop-up center save post, dynamic left outlane energy kickback, 2-ball multiball lock, per-ball Ball Save gating, Hold-A Dive sacrifice, 3D wireform habitrail depth, recessed sockets, and rebalanced XP/card unlocks.

## Locked Files (Do Not Modify Unless Assigned)
- build.ps1, run.ps1, Makefile, third_party/box2d/**, AGENTS.md, src/data/constants.h, tools/**, icon.png

## Open Polish Notes
- M2 GameRenderer: rotate flipper_l/r around pivot rivet end (not sprite center).
- M3 SfxEngine: vary BossDamaged sound by multiplier, ball type, and powerup tag.

## Architecture Map
- src/data/         : constants.h, assets_dims.h (auto), tuning.h, tables_data.h, items_data.h, boss_data.h
- src/core/         : rng.h, tween.h, event_bus.h, config_io.*, light_show.h, pinball_world.*, boss_system.*, game_state.*, save_system.*
- src/platform_3ds/ : gfx_engine.*, pixel_font.*, ui_kit.*, vfx_engine.*, sfx_engine.*, game_renderer.*, deck_ui.*, dev_menu.*
- tools/            : palette.py, build_assets.py, art_bosses_cards.py, art_ui_icons.py, art_extras.py, font_gen.py

## Exact Next Slice
- Slice 2.3 (Antigravity Orchestrator): 6-layer GameRenderer (end-pivoted flippers, follow-cam, trails, wireframes) + Live DevMenu.
