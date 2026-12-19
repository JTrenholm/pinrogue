# PINROGUE STATUS (Keep <= 35 lines)

## Verified Working
- Milestone 1 COMPLETE (Slices 1.1-1.6): 142-PNG art/font + icon.png, Box2D, GfxEngine, PixelFont, 9-slice UiKit, VfxEngine, procedural ndsp SfxEngine verified on Azahar.
- Milestone 2 COMPLETE (Slices 2.1-2.4c): 6-layer GameRenderer (end-pivoted flippers, follow-cam, trails, wireframes), Live DevMenu, pop-up center save post, kickback, 2-ball multiball lock, Hold-A Dive, 3D wireform habitrail.
- Milestone 3 Slice 3.1-3.3b COMPLETE: Data catalogs, binary FNV-1a `SaveSystem`, `BossSystem`, `GameState` loop, Attract/Profiles/Hub/BallSelect/MetaShop/Tutorial/Settings/Pause, Balatro carousel, scaled `FULL` cam, launch-point `SAVE & QUIT`, `DECK (X/6)` inspector.
- Milestone 3 Slice 3.4-3.6 COMPLETE: 10 biomes + `biomes2.t3x`, varied holes + seeded per-floor additions (`+GEAR`/`+WARP`/`+BUMPER`/`+VAULT`), 5-Act 20-floor campaign, Normal/Hard/Infinite modes, Hard 3-wave Final Boss, `ChallengeSystem`, Anti-SDTM guard, `DevMenu` F20/H20 triggers.
- Milestone 3 Slice 3.7C COMPLETE: Wired `content.t3x` atlas (99 sprites), 18 bosses (`OrbitSplit` Mirror Twin, `StationaryTurret`, `SiphonDrain`, `MortarBarrage`, `ShieldPlates`), 16 Starter Balls + 10 gimmicks, 30 socket pieces, 185 items + composable `EffectOp`s + strict Hard-only/pool gating + `BiomeMega` unlocks, Option A 2-floor mini-acts + non-boss encounters (`SurvivalGauntlet`/`VaultHeist`/`MinionSiege`), rebalanced economy + 4-slot Shop (escalating reroll, Hull Patch, MK II upgrade), paginated Meta-Shop, Free Play 10-biome arcade high-score mode (`120L`), D-Pad L/R + X card controls (Circle Pad nudge), zero-spill carousel, and 60-trial + 16-ball scrollable Logbook.

## Locked Files (Do Not Modify Unless Assigned)
- build.ps1, run.ps1, Makefile, third_party/box2d/**, AGENTS.md, src/data/constants.h, tools/**, icon.png

## Open Polish Notes
- Ready for Azahar playtest of Slice 3.7C: Option A mini-acts, non-boss encounters, 18 bosses, 185 items, 4-slot shop, Free Play arcade high scores, D-Pad/X card controls, and zero-spill carousel.

## Architecture Map
- src/data/         : constants.h, assets_dims.h (auto), tuning.h, tables_data.h, tables_biomes.cpp, tables_biomes2.cpp, tables_floor_gen.cpp, balls_data.h, items_types.h, items_*.inc, items_data.h, boss_data.h, challenges_data.h
- src/core/         : rng.h, tween.h, event_bus.h, config_io.*, light_show.h, pinball_world*, boss_system*, challenge_system.*, item_effects*, game_state*, save_system.*
- src/platform_3ds/ : gfx_engine.*, pixel_font.*, ui_kit.*, vfx_engine.*, sfx_engine.*, game_renderer*, deck_ui*, dev_menu.*
- tools/            : palette.py, build_assets.py, art_bosses_cards.py, art_ui_icons.py, art_extras.py, font_gen.py

## Exact Next Slice
- Azahar Playtest of Slice 3.7C & Milestone 4 Polish.
