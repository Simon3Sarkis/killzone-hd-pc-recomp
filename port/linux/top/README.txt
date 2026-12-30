Killzone HD 1.0.8 - Steam Deck and Linux
========================================

The PlayStation 3 game Killzone HD (2012) as a native Linux program. It is made on your Steam Deck or Linux PC,
once, from your own copy of the game. You need your own copy: no game files are included. No Windows, no Wine or Proton, no
password.

1. Steam Deck: hold the power button, "Switch to Desktop".
2. Put everything into one folder, in any order:
     Needed     this download, unpacked
     Needed     your copy of the game, the European edition (BCES01743): a decrypted .iso, or a folder with PS3_GAME
     Needed     RPCS3 for Linux (.AppImage, from rpcs3.net). It decrypts the game once. This program has no keys
     Needed     the PS3 system software (PS3UPDAT.PUP, from playstation.com), if your RPCS3 does not have it yet
   "Get what is missing" downloads RPCS3 and the system software from their makers. The game never.
3. Double click "Install Killzone HD" (another Linux: right click on "Install Killzone HD.sh",
   Run as a Program).
4. Press INSTALL. About 6 minutes on a Steam Deck. It can be stopped and goes on from there.
5. Play: in Steam under Non-Steam, or in the menu of the desktop.

What it needs
- Linux for 64 bit PCs with glibc 2.38 or newer (SteamOS 3.7, Ubuntu 24.04, Fedora 39, Debian 13 or newer), a processor with
  AVX2 (Intel from 2013, AMD from 2015), 8 GB of memory, a graphics card with Vulkan 1.3. Tried on a Steam Deck only.
- 8 GB of free space for an .iso. If your copy is a folder on the same drive, 4 GB: the files are not copied twice.

Good to know
- The settings are in the game: OPTIONS, PC settings. It begins with 60 pictures a second and vertical sync.
- The game is in the folder KillzoneHD in your home folder; saved games and settings in "player" there.
- A new version: OPTIONS, PC settings, System, "Check for updates". On your yes it is downloaded, checked and installed.
  Saved games and settings stay. By hand it works too: start the setup of the new download.
- Repair: start the setup again and press REPAIR.
- To remove it: delete that folder, the entry in Steam, and .local/share/applications/killzone-hd.desktop.
- The internet: from the second start on the game asks the page of this port on GitHub once at each start whether there is
  a newer version. PC settings, System, "Notify me of updates" turns that off. Everything else only when you press a
  button that says so. Nothing is loaded by itself, and we send nothing about you; like every page that you open, GitHub
  sees your internet address.
- Never pass on the installed folder: it contains the game.
- Upscaling (PC settings, Graphics): FSR 3 is built in. DLSS for GeForce RTX cards is a download from NVIDIA by
  "Upscaling downloads". DLSS has not been tried on a real GeForce card under Linux yet: tell us how it goes.
- "Effects style": muzzle flashes, glow, leaves and reflections as on the PlayStation 2, if you like. Made by MarkPremier.
- Not in this version: FSR 4 and XeSS (their makers have them for Windows only), HDR, taking over the saved games of
  RPCS3 or of the PC version.

Without a window:  setup/setup.sh --install --folder FOLDER [--to FOLDER] [--download]     more: setup/setup.sh --help
The source code lies on the page of this download (GPL 3). Licences: licenses/READ-ME-FIRST.txt.
A fan project: it has nothing to do with Sony, Guerrilla Games or Valve and is not approved by them.
