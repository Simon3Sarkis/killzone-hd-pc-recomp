<div align="center">

<img src="docs/pictures/icon.png" width="96" alt="">

# Killzone HD on PC

**A native Windows, Steam Deck and Linux port of the PlayStation 3 game, made from your own copy.**

[**Download**](../../releases/latest) · [How to install](#install) · [What is in it](#what-is-in-it) · [Steam Deck and Linux](#steam-deck-and-linux) · [Report a problem](#something-is-wrong)

<img src="docs/pictures/hero.jpg" alt="In the mountains, 4K">

</div>

An unofficial port of Killzone HD (2012). The game's program is translated into C++ and compiled on your own PC, once. It is no emulator: what runs is a normal PC program with a Vulkan renderer.

> **You need your own copy of the game,** the European edition BCES01743. There is no program code, no sound and no key of the game here, only the screenshots on this page.

## Pictures

<table>
<tr>
<td width="50%"><img src="docs/pictures/trench.jpg" alt="The first mission"><br><sub>The first mission</sub></td>
<td width="50%"><img src="docs/pictures/plaza.jpg" alt="Under fire in the city"><br><sub>Under fire in the city</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/pictures/swamp.jpg" alt="The swamp"><br><sub>The swamp</sub></td>
<td width="50%"><img src="docs/pictures/river.jpg" alt="At the river"><br><sub>At the river</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/pictures/wasteland.jpg" alt="In the wasteland"><br><sub>In the wasteland</sub></td>
<td width="50%"><img src="docs/pictures/heat.jpg" alt="Luger's heat vision"><br><sub>Luger's heat vision</sub></td>
</tr>
</table>

## What is in it

**The game:** the campaign, Battlefields against bots, two players on one screen, trophies.

| What | In short |
|---|---|
| **Picture** | up to 4K, any frame rate up to 240 or unlocked, 16:9 to 32:9, HDR (Windows), colours |
| **Upscaling** | FSR 3 built in; DLSS as a download from NVIDIA; FSR 4 (Beta) and XeSS the same way (Windows). Internal resolution up to 400% |
| **Field of view** | up to 150%, the weapon has its own if you like |
| **To your taste** | film grain, motion blur and camera sway on or off, size of the HUD and of the crosshair |
| **PlayStation 2 effects** | if you like: muzzle flashes, glow, leaves and reflections as in the original game, by [MarkPremier](https://github.com/MarkPremier) |
| **Controls** | keyboard and mouse, or a controller, with the right signs on the screen; adaptive triggers and haptics of the DualSense (Windows): every shot, hit, explosion and step |
| **Photo mode** | F3: the game stands still, the camera flies anywhere |
| **Saved games** | yours from RPCS3 can come along (Windows) |
| **Updates** | "Check for updates" in the game shows what is new and installs it |

All of it is in the game's own menu, under OPTIONS, PC settings:

<table>
<tr>
<td width="50%"><img src="docs/pictures/settings.jpg" alt="PC settings, Display"><br><sub>PC settings, Display</sub></td>
<td width="50%"><img src="docs/pictures/photo.jpg" alt="Photo mode"><br><sub>Photo mode</sub></td>
</tr>
</table>

**Field of view, 100% and 150%**

<img src="docs/pictures/fov.jpg" alt="The same place with 100% and with 150% field of view">

**21:9**

<img src="docs/pictures/wide.jpg" alt="The same place in 21:9">

## Install

1. Take the newest version from [Releases](../../releases/latest) and unpack it.
2. Put your copy of the game, RPCS3 and the PlayStation 3 system software into the same folder. The setup can fetch the last two from their makers.
3. Start `Killzone HD.exe` and press INSTALL. It takes a few minutes, once.

A guide with pictures lies in the download:

<p align="center"><a href="../../releases/latest"><img src="docs/pictures/guide.png" alt="The first pages of the guide" width="900"></a></p>

**Your PC:** Windows 10 or 11 (64 bit), or Linux with glibc 2.38 or newer (SteamOS 3.7, Ubuntu 24.04, Fedora 39, Debian 13). A processor with AVX2 (Intel from 2013, AMD from 2015), 8 GB of memory, a graphics card with Vulkan 1.3.

## Steam Deck and Linux

There is a native version with a setup of its own, `Killzone-HD-...-Linux-x64.tar.gz` in the [releases](../../releases/latest). No Windows PC and no Proton are needed; the README inside has the steps. On the Steam Deck it ran at 60 FPS at the places we measured. It has FSR 3, and DLSS as a download for GeForce RTX cards. FSR 4, XeSS, HDR and taking over saves from RPCS3 are only in the Windows version.

## Something is wrong?

Windows: in the game OPTIONS, PC settings, System, **Save a report**, or if the game does not start "Killzone HD Configuration", SAVE A REPORT. Linux: the file `log.txt` in the folder `KillzoneHD/player` in your home folder (it can show your user name). [Open an issue](../../issues) with that file, and write what happened, in which mission and place. Never attach anything else out of the folder `recompdata`: it holds parts of the game.

## For the curious

<details>
<summary><b>What lies here</b></summary>

| Folder | What |
|---|---|
| `port` | what this game needs beside the toolkit: its lists, menus, wide pictures, photo mode, clock of the scripts, setup texts, the Linux version |
| `kit` | the toolkit in the state this version was built with: translators for the PS3's two kinds of processor, the console's system calls, the renderer, setup and release tools. It has a [repository of its own](https://github.com/Simon3Sarkis/ps3-porting-playbook) |

</details>

<details>
<summary><b>Building it yourself</b></summary>

Needed: Windows, Visual Studio 2022 Build Tools with Clang, Python 3.12, and the decrypted program of your copy (`port/exe/game/EBOOT.elf` and what `port/game.txt` names; the setup of a release makes these files out of your copy, in `recompdata/exe`). In the folder `port`:

```
bash ../kit/build_tools.sh
python ../kit/tools/translate_game.py
python ../kit/tools/build_game.py
python ../kit/tools/build_spu.py
python ../kit/tools/build_runtime.py
python ../kit/launcher/build.py program config --input-layer
```

`kit/README.md` and `kit/docs/INTERFACE.md` explain the names and files. The folder for Linux is `port/linux`, its setup `kit/linux_setup` (`kit/docs/LINUX_SETUP.md`).

</details>

## Licence

The project's own code: GPL-3.0 (`LICENSE`), with an additional permission for NVIDIA DLSS, Intel XeSS and AMD FSR. Parts of others keep their licences: `NOTICE.md`. The icon was made by FrostWolf ([SteamGridDB](https://www.steamgriddb.com/icon/2744)) and shows artwork of the game, which belongs to Sony Interactive Entertainment, as does the game in the screenshots.

A fan project. It has nothing to do with Sony or Guerrilla Games and is not approved by them. "Killzone" and "PlayStation" are trademarks of Sony Interactive Entertainment.
