<p align="center">
  <img src="docs/logo_banner.png" alt="PINROGUE" />
</p>

<p align="center">
  <strong>Roguelite pinball for the Nintendo 3DS family</strong><br/>
  Works on Old 3DS, New 3DS, 2DS, and New 2DS XL
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Platform-Nintendo%203DS%20%2F%202DS-00c2ff?style=flat-square" alt="Platform" />
  <img src="https://img.shields.io/badge/Version-3.0-f0b429?style=flat-square" alt="Version 3.0" />
  <img src="https://img.shields.io/badge/Written%20in-C%2B%2B17%20%2B%20Box2D-1f2937?style=flat-square" alt="Written in C++17 and Box2D" />
  <img src="https://img.shields.io/badge/License-All%20Rights%20Reserved-b91c1c?style=flat-square" alt="License" />
</p>

<p align="center">
  <img src="docs/showcase_strip.png" alt="PINROGUE Sprites" />
</p>

PINROGUE is a native C++17 roguelite pinball homebrew built with Box2D and Citro2D. Pick a starter ball, survive through 10 different tables, draft cards, relics, and socketable board pieces as you go, upgrade gear at the Board Forge, and fight floor bosses once Dread hits 100%.

---

## Download & Install

Scan either QR code in **FBI** or **3dsDL** (**Remote Install -> Scan QR Code**), or grab the files directly from [Releases](https://github.com/JTrenholm/pinrogue/releases/latest).

| HOME Menu (`.cia` - Recommended) | Homebrew Launcher (`.3dsx`) |
| :---: | :---: |
| <img src="docs/qr_cia.png" width="180" alt="FBI QR Code for pinrogue.cia" /> | <img src="docs/qr_3dsx.png" width="180" alt="FBI QR Code for pinrogue.3dsx" /> |
| **[Download `pinrogue.cia`](https://github.com/JTrenholm/pinrogue/releases/latest/download/pinrogue.cia)** | **[Download `pinrogue.3dsx`](https://github.com/JTrenholm/pinrogue/releases/latest/download/pinrogue.3dsx)** |

### HOME Menu App (`.cia`)
1. Open **FBI**, pick **Remote Install -> Scan QR Code**, and scan the `.cia` QR code above (or copy `pinrogue.cia` to your SD card and install it manually).
2. Unwrap it on your HOME Menu and launch. Outer-camera QR scanning works right out of the box.

### Homebrew Launcher (`.3dsx`)
1. Copy `pinrogue.3dsx` to `sdmc:/3ds/pinrogue/pinrogue.3dsx` (or scan the `.3dsx` QR code in FBI).
2. Launch from the Homebrew Launcher.
   - If you want to scan custom table or seed QR codes from the `.3dsx` build, launch through the standalone Homebrew Launcher `.cia` (or a camera-enabled donor app) so the system allows `cam:u` access.

Saves, custom `.pntbl` boards, and exported `.bmp` QR cards are saved under `sdmc:/3ds/pinrogue/`.

---

## What's New in v3.0

- **Sprite & UI Overhaul:** Full word-wrapped Draft & Shop cards with zero truncation, plain-English HUD labels, and refreshed pixel-art icons
- **193 Items & 26 Starter Balls:** Includes new v3.0 board-altering items (`OVERDRIVE BOARD`, `PLASMA KICKBACK`, `VOLT BUMPERS`, `MIDAS BUMPERS`, `VAMPIRE FLIPPERS`, `IGNITION FLIPPERS`, `RICOCHET RAILS`, `GRAVITY RAILS`) plus **Rainbow** and **Cluster** starter balls
- **Crack the Lock & Dedicated Minigame Boards:** Secret Portals always open **CRACK THE LOCK** (`1 -> 2 -> 3` vault pins); non-boss floor encounters now run on dedicated arenas (**CRACK THE LOCK**, **SWARM GALLERY**, and **DREAD GAUNTLET**)
- **Daily Objectives & Saved QR Gallery:** Daily goal tracking with streak rewards, plus one-tap **SAVED QR** access from the Main Hub and Free Play with labeled QR `.bmp` exports under `sdmc:/3ds/pinrogue/exports/`
- **Item About Pages & Cosmetic Shop:** Press `Y` in the Codex or Meta Shop for lore, exact effects, and synergy hints; unlock and equip themes, flippers, bumpers, and ball trails
- **Hard Mode Variations & Archetype Death VFX:** Escalated Hard Mode boss patterns, multi-stage archetype death bursts, **Beta Stereoscopic 3D Depth** toggle (default `OFF`), and automatic `v2.0 -> v3.0` save migration

## What's Inside

- 10 biomes with distinct layouts, hazards, and floor bosses
- 193 cards, relics, and socketable table pieces, plus MK II upgrades in the Board Forge
- 26 unlockable starter balls including **Rainbow** and **Cluster**
- 60 FPS Box2D physics on the top screen with a touch Command Deck on the bottom screen
- Stylus Table Builder in Free Play (380px, 412px, and 444px boards) with live ball-clearance checks and instant `START` test play
- QR code export and outer-camera QR scanning for sharing custom tables and `PNRG-XXXX-XXXX` run seeds
- Free Play, Daily Objectives, seeded runs, and 3 save slots (all offline, automatic v2.0->v3.0 save migration)

---

## Controls

| Button | Action |
| :--- | :--- |
| `L` / `R` *(or `D-Pad Left` / `A` alt map)* | Left / Right Flippers |
| Hold `A` or `D-Pad Down` | Plunger |
| `D-Pad` *(or `Circle Pad` alt map)* | Nudge |
| `Circle Pad` / Touch | Scroll Command Deck |
| `X` / `Y` or Touch | Cast Card |
| `SELECT` | Toggle Camera (Follow / Full) |
| `START` | Pause / Test Play in Builder |

---

## Building from Source

Requires [devkitPro](https://devkitpro.org/) (`devkitARM`, `libctru`, `citro2d`, `citro3d`, `tex3ds`) and Python 3 with Pillow. Packaging a `.cia` also uses `makerom` and `bannertool`.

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
