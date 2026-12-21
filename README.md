<p align="center">
  <img src="docs/logo_banner.png" alt="PINROGUE" />
</p>

<p align="center">
  <strong>A native C++17 roguelite pinball game for the Nintendo 3DS family</strong><br/>
  Old 3DS &bull; New 3DS &bull; 2DS &bull; New 2DS XL
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Platform-Nintendo%203DS%20%2F%202DS-00c2ff?style=flat-square" alt="Platform" />
  <img src="https://img.shields.io/badge/Release-v2.0-f0b429?style=flat-square" alt="Release v2.0" />
  <img src="https://img.shields.io/badge/Engine-C%2B%2B17%20%2B%20Box2D%20%2B%20Citro2D-1f2937?style=flat-square" alt="Engine" />
  <img src="https://img.shields.io/badge/License-All%20Rights%20Reserved-b91c1c?style=flat-square" alt="License" />
</p>

<p align="center">
  <img src="docs/showcase_strip.png" alt="PINROGUE Sprites - Starter Balls, Cards, Table Pieces, and Bosses" />
</p>

---

## Download & Install

Scan with **FBI** (**Remote Install -> Scan QR Code**) on your 3DS / 2DS, or grab the files directly from the [Releases](https://github.com/JTrenholm/pinrogue/releases/latest) page.

| HOME Menu App (`.cia` - Recommended) | Homebrew Launcher (`.3dsx`) |
| :---: | :---: |
| <img src="docs/qr_cia.png" width="180" alt="FBI QR Code for pinrogue.cia" /> | <img src="docs/qr_3dsx.png" width="180" alt="FBI QR Code for pinrogue.3dsx" /> |
| **[Download `pinrogue.cia`](https://github.com/JTrenholm/pinrogue/releases/latest/download/pinrogue.cia)** | **[Download `pinrogue.3dsx`](https://github.com/JTrenholm/pinrogue/releases/latest/download/pinrogue.3dsx)** |

### Option 1: HOME Menu App (`.cia`)
1. Open **FBI** on your 3DS / 2DS, select **Remote Install -> Scan QR Code**, and scan the `.cia` QR code above (or copy `pinrogue.cia` to your SD card and install it with FBI).
2. Unwrap the gift on your **HOME Menu** and launch PINROGUE directly.
3. Supports outer-camera QR scanning out of the box without needing a Homebrew Launcher donor title.

### Option 2: Homebrew Launcher (`.3dsx`)
1. Copy `pinrogue.3dsx` to `sdmc:/3ds/pinrogue/pinrogue.3dsx` (or scan the `.3dsx` QR code in FBI).
2. Launch via the **Homebrew Launcher**.
   - *Note for QR scanning:* Launch through the standalone Homebrew Launcher `.cia` (or a camera-enabled donor title) so the system grants `cam:u` outer-camera access.

Save files, custom `.pntbl` tables, and exported `.bmp` QR cards are created automatically under `sdmc:/3ds/pinrogue/`.

---

## Features

- **Roguelite Pinball Loop:** Play across 10 biomes, draft from 185 cards, relics, and socketable table pieces, upgrade gear to MK II in the Board Forge, and battle floor bosses when Dread hits 100%.
- **Dual-Screen Arcade Cabinet:** Top screen runs the 60 FPS Box2D playfield, DMD cockpit, and dynamic camera; bottom screen drives the touch Command Deck, drafting, and loadout menus.
- **Stylus Table Builder & QR Sharing:** Design custom 380px, 412px, or 444px boards with live ball-clearance pinch warnings, test-play instantly with `START`, export compact `.pntbl` / `.bmp` QR codes, and scan boards or run seeds with the outer 3DS camera.
- **Offline Replayability:** Built-in Free Play tables, Daily runs, deterministic `PNRG-XXXX-XXXX` seed runs, and 3 save slots.

---

## Controls

| Input | Action |
| :--- | :--- |
| `L` / `R` *(or `D-Pad Left` / `A` alt map)* | Left / Right Flippers |
| Hold `A` or `D-Pad Down` | Pull and Release Plunger |
| `D-Pad` *(or `Circle Pad` alt map)* | Nudge Table |
| `Circle Pad` / Touch | Scroll Command Deck |
| `X` / `Y` or Touch | Cast Focused Card |
| `SELECT` | Toggle Camera Mode (Follow / Full) |
| `START` | Pause / Toggle Builder Test Play |

---

## Building from Source

Requires [devkitPro](https://devkitpro.org/) (`devkitARM`, `libctru`, `citro2d`, `citro3d`, `tex3ds`) and Python 3 with Pillow for atlas generation.

~~~powershell
.\build.ps1
~~~

---

## Third-Party Libraries

- [Box2D](https://box2d.org/) (MIT)
- [Project Nayuki QR Code Generator](https://www.nayuki.io/page/qr-code-generator-library) (MIT)
- [quirc](https://github.com/dlbeer/quirc) (ISC)

---

## License

Copyright (c) 2026 Jaimason C. Trenholm. **All Rights Reserved.** See [LICENSE](LICENSE) for full terms.
