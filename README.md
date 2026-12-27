# Killzone HD on PC

An unofficial native PC port of the PlayStation 3 game Killzone HD (2012), for Windows and for Steam Deck and Linux. The game's program is translated into C++ and compiled on your own PC, once, from your own copy. It is no emulator: what runs is a normal PC program with a Vulkan renderer.

**You need your own copy of the game,** the European edition BCES01743. Nothing of the game is here: no program code, no pictures, no sounds, no keys.

## Play it
Take the newest version from [Releases](../../releases). Its README and the guide with pictures say the rest: put everything into one folder, start the setup, press INSTALL. Later versions come through "Check for updates" in the PC settings.

- Windows 10 or 11 (64 bit), or Linux with glibc 2.38 or newer (SteamOS 3.7, Ubuntu 24.04, Fedora 39, Debian 13)
- a processor with AVX2 (Intel from 2013, AMD from 2015), 8 GB of memory, a graphics card with Vulkan 1.3

Tried so far on one PC (Windows 11, GeForce RTX 4090, Ryzen 9 9950X3D) and on a Steam Deck. Not there: play over the internet, the edition for the USA.

## Something is wrong?
Start "Killzone HD Configuration" and press SAVE A REPORT. Open an issue here with that file, and write what happened, in which mission and place. Never attach anything else out of the folder `recompdata`: it holds parts of the game.

## What lies here
| Folder | What |
|---|---|
| `port` | what this game needs beside the toolkit: its lists, menus, wide pictures, photo mode, clock of the scripts, setup texts, the Linux version |
| `kit` | the toolkit in the state this version was built with: translators for the PS3's two kinds of processor, the console's system calls, the renderer, setup and release tools. It has a [repository of its own](https://github.com/Simon3Sarkis/ps3-porting-playbook) |

## Build it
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

## Licence
The project's own code: GPL-3.0 (`LICENSE`), with an additional permission for NVIDIA DLSS, Intel XeSS and AMD FSR. Parts of others keep their licences: `NOTICE.md`. The icon was made by FrostWolf ([SteamGridDB](https://www.steamgriddb.com/icon/2744)) and shows artwork of the game, which belongs to Sony Interactive Entertainment.

A fan project. It has nothing to do with Sony or Guerrilla Games and is not approved by them. "Killzone" and "PlayStation" are trademarks of Sony Interactive Entertainment.
