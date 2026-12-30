# Status

[Back to the README](../README.md)

The campaign, Battlefields against bots and split screen run natively on Windows, Steam Deck and Linux, with a few graphics, zoom and Linux upscaling items open. As of version 1.0.7. The numbers are our own estimates, not measurements: they say how finished a part is, with what is still open.

The overall bar in the README is the weighted mean of the areas (their share stands in the heading), and an area is the weighted mean of its parts: x1 an extra, x2 important, x3 essential.

✅ done · 🔧 in progress · 🗺️ planned

### Core game (45%)

| | Part | Progress | Weight | What it means |
|---|---|---|---|---|
| 🔧 | **Recompiler and runtime** | ![95%](progress/95.svg) | x3 | The PPU and SPU translators and PS3 system calls run Killzone HD natively on PC. Only the European edition (BCES01743) is supported. |
| 🔧 | **Vulkan renderer** | ![95%](progress/95.svg) | x3 | Draws the game up to 4K and 400% internal resolution, and 1.0.7 fixed intermittent black startup windows. Open: a black shape in the top right corner ([#20](https://github.com/Simon3Sarkis/killzone-hd-pc-recomp/issues/20)). |
| ✅ | **Campaign, Battlefields and trophies** | ![100%](progress/100.svg) | x3 | The campaign, Battlefields against bots, two-player split screen and trophies work. |
| ✅ | **Game files setup** | ![100%](progress/100.svg) | x2 | One-folder setup extracts and builds your copy and can fetch RPCS3 and PS3 system software. Version 1.0.7 fixed .iso images with truncated file names. |
| ✅ | **PlayStation 2 effects** | ![100%](progress/100.svg) | x1 | Optional PS2-style muzzle flashes, glow, leaves and reflections by MarkPremier were added in 1.0.7 (off by default). |

### Platforms and input (15%)

| | Part | Progress | Weight | What it means |
|---|---|---|---|---|
| ✅ | **Windows** | ![100%](progress/100.svg) | x3 | Main release for Windows 10 and 11 (64 bit) with AVX2 and Vulkan 1.3, including all upscalers, HDR, DualSense haptics and RPCS3 save import. |
| 🔧 | **Steam Deck and Linux** | ![90%](progress/90.svg) | x3 | Native Linux x64 build (glibc 2.38+) with its own setup, running at 60 FPS at measured Steam Deck places; 1.0.7 added FSR 3 and DLSS awaiting confirmation ([#19](https://github.com/Simon3Sarkis/killzone-hd-pc-recomp/issues/19)). FSR 4, XeSS, HDR, DualSense haptics and RPCS3 saves are Windows only. |
| 🔧 | **Controllers, keyboard and mouse** | ![90%](progress/90.svg) | x2 | Keyboard, mouse and controllers work with matching on-screen prompts. Open: the sniper scope takes many mouse scrolls to zoom in fully ([#21](https://github.com/Simon3Sarkis/killzone-hd-pc-recomp/issues/21)). |
| 🔧 | **DualSense triggers and haptics** | ![90%](progress/90.svg) | x2 | Adaptive triggers and full sound-driven haptics for shots, hits, explosions and steps work on Windows (DualSense on USB and Switch Pro). Not available on Linux. |

### Performance (15%)

| | Part | Progress | Weight | What it means |
|---|---|---|---|---|
| 🔧 | **High frame rates** | ![90%](progress/90.svg) | x3 | Any limit up to 240 FPS, or unlocked. Open: a player reports that Luger's heat vision costs nearly half the frame rate. |
| 🔧 | **Steam Deck performance** | ![95%](progress/95.svg) | x2 | Ran at 60 FPS at the places measured on Steam Deck. |
| ✅ | **Startup and GPU memory** | ![100%](progress/100.svg) | x2 | Version 1.0.7 fixed black startup windows when the performance display was on and added a low-memory warning for 400% internal resolution. |

### Picture (12%)

| | Part | Progress | Weight | What it means |
|---|---|---|---|---|
| ✅ | **Resolution and widescreen** | ![100%](progress/100.svg) | x3 | Runs up to 4K, up to 400% internal resolution, and 16:9 to 32:9 aspect ratios. |
| 🔧 | **Upscaling** | ![90%](progress/90.svg) | x3 | FSR 3 is built in and DLSS is downloadable on Windows and Linux; FSR 4 (Beta) and XeSS are Windows only. Linux upscaling awaits confirmation ([#19](https://github.com/Simon3Sarkis/killzone-hd-pc-recomp/issues/19)). |
| ✅ | **HDR, FOV and HUD** | ![100%](progress/100.svg) | x2 | Field of view up to 150% with separate weapon FOV, colour controls, and toggles for film grain, motion blur, camera sway, HUD size and crosshair size. HDR is Windows only. |

### Player features (13%)

| | Part | Progress | Weight | What it means |
|---|---|---|---|---|
| ✅ | **PC settings menu** | ![100%](progress/100.svg) | x3 | All options live under OPTIONS, PC settings in the game's own menus; 1.0.7 fixed missing German, Italian and Dutch labels. |
| ✅ | **Built-in updates** | ![100%](progress/100.svg) | x2 | Check for updates inside the game shows what is new and installs the update. |
| ✅ | **Photo mode** | ![100%](progress/100.svg) | x2 | F3 pauses the game and lets the camera fly anywhere. |
| 🔧 | **Saved games and reports** | ![95%](progress/95.svg) | x2 | Saves from RPCS3 can come along on Windows, not yet on Linux. Save a report writes one file on Windows; on Linux it is log.txt. |
