# PINROGUE

A roguelite pinball game written in C++17 for the Nintendo 3DS family (Old 3DS, New 3DS, 2DS, and New 2DS XL).

## Overview

- **Roguelite Progression:** Play through 10 biomes, build runs from 185 cards, relics, and socketable table pieces, upgrade gear to MK II in the Board Forge, and fight floor bosses once Dread hits 100%.
- **Dual-Screen Layout:** Top screen renders the 60 FPS Box2D table, DMD cockpit, and dynamic camera. Bottom screen handles the touch Command Deck, drafting, and menus.
- **Table Builder & QR Sharing:** Build custom 380px, 412px, or 444px boards with the stylus, check live pinch warnings, test-play directly with START, export .pntbl / .bmp QR codes, and scan boards or run seeds with the outer 3DS camera.
- **Offline Modes:** Includes Free Play tables, Daily runs, PNRG-XXXX-XXXX seeded runs, and 3 save slots.

## Controls

| Input | Action |
| :--- | :--- |
| L / R (or D-Pad Left / A alt map) | Left / Right Flippers |
| Hold A or D-Pad Down | Pull and Release Plunger |
| D-Pad (or Circle Pad alt map) | Nudge Table |
| Circle Pad / Touch | Scroll Command Deck |
| X / Y or Touch | Cast Focused Card |
| SELECT | Toggle Camera Mode (Follow / Full) |
| START | Pause / Toggle Builder Test Play |

## Installation

1. Download pinrogue.3dsx from the **Releases** page.
2. Copy it to sdmc:/3ds/pinrogue/pinrogue.3dsx.
3. Launch it from the **Homebrew Launcher**.
   - For QR camera scanning, run through the standalone Homebrew Launcher .cia (or a camera-enabled donor title) so the system grants cam:u access.

Saves, custom .pntbl tables, and exported .bmp QR images are stored automatically under sdmc:/3ds/pinrogue/.

## Building from Source

Requires [devkitPro](https://devkitpro.org/) (devkitARM, libctru, citro2d, citro3d, tex3ds) and Python 3 with Pillow for atlas generation.

~~~powershell
.\build.ps1
~~~

## Third-Party Libraries

- [Box2D](https://box2d.org/) (MIT)
- [Project Nayuki QR Code Generator](https://www.nayuki.io/page/qr-code-generator-library) (MIT)
- [quirc](https://github.com/dlbeer/quirc) (ISC)

## License

Copyright (c) 2026 Jaimason C. Trenholm. **All Rights Reserved.** See [LICENSE](LICENSE) for full terms.
