Killzone HD - PC version 1.0.8
==============================

The PlayStation 3 game Killzone HD (2012) as a PC program. It is made on your PC, once, from your own copy of the game.
You need your own copy: no game files are included.

With pictures, step by step: "Killzone HD - Guide.pdf" beside this file.

What is in it
- The whole campaign, Battlefields against bots, two players on one screen, trophies. Any resolution and picture rate,
  21:9 and 32:9, field of view for the world and for the weapon, HUD and crosshair in any size.
- Film grain, motion blur, camera sway and the shaking of the crosshair can be switched off.
- Your saved game of RPCS3 comes along. That of the American edition should too, but nobody has tried a real one yet.
- Keyboard and mouse, and controllers, with the right signs on the screen. Buttons and keys can be changed, also with the
  controller. "Button layout" is Modern for new players (R2 fires, L2 held zooms)
  or Original. Sprint: hold the button, or one press ("Toggle"). "Zoom sensitivity" is for the mouse while you zoom:
  100% feels the same as without zoom.
- Haptics, for a DualSense on its USB cable and Switch Pro: "Full" makes shots, hits, explosions and steps out of the
  game's own sounds.
- PC settings in the game's own menu, OPTIONS. HDR. Upscaling: FSR 3; DLSS, FSR 4 (Beta) and XeSS as downloads by
  "Upscaling downloads". Internal resolution from 25 to 400%.
- "Effects style": muzzle flashes, glow, leaves and reflections as on the PlayStation 2, if you like. Made by MarkPremier.
- Photo mode: F3 while you play, or pause, PC settings, Photo mode. The pictures lie in your folder Pictures.
- Films: hold CROSS or START for a second to skip one. "Skip intro" (PC settings, System): no logos, straight to the main menu.
- Check for updates, in the game and in the Configuration.
- The game pauses by itself when another window comes to the front (PC settings, System). Surround sound for 5.1 and 7.1.
What is known
- Not there yet: play over the internet, the edition for the USA.
- Steam Deck and Linux have a download of their own. This one is for Windows.
- Tried so far on one PC only: Windows 11, GeForce RTX 4090, Ryzen 9 9950X3D. Radeon, Intel and older PCs are news to us.
- HDR has never been seen on a real HDR display, only measured. Haptics were measured, but nobody has held them in the
  hand yet: tell us how they feel.
- With two players on one screen the picture is made without upscaling.
- No native speaker has read the French, Spanish, German, Italian and Dutch words of the PC settings yet.
- In the first trench barbed wire blocks the way until a comrade opens it, after about a minute and a half. That is the game.
Something is wrong?
- Start "Killzone HD Configuration" and press SAVE A REPORT. It makes one small file in the folder recompdata\reports of
  the game and shows it to you. Names and folders of your PC are taken out, and nothing is sent by itself. It works too
  when the game does not start any more, or when the installation failed: then start the Configuration in the unpacked
  download. Make it soon after the fault: the last starts are in it.
- Send it to the place where you got this download, and write: what happened, in which mission and place, at about what
  time, and what you were doing. A photo or a screenshot helps.
- Never send anything else out of the folder recompdata: it holds parts of the game.

Installing
1. Put everything into one folder, in any order. Folders inside it are fine.
     Needed     this download, unpacked (right click, Extract All)
     Needed     your copy of the game, the European edition (BCES01743): a decrypted .iso, or a folder with PS3_GAME
     Needed     RPCS3, as it is downloaded from rpcs3.net (.7z) or as a folder. It decrypts the game on your PC, once.
                This program has no keys
     Needed     the PS3 system software from playstation.com (PS3UPDAT.PUP), if your RPCS3 does not have it yet.
                Tested with 4.92
   There is no update to bring: this port is made from the game as it is on the disc, version 1.00.
2. Start "Killzone HD.exe". It looks through the folder by itself and shows what it found and what is missing.
   "Get what is missing" downloads RPCS3 and the system software from their makers. Only when you press it. The game is
   never downloaded.
3. Press INSTALL. It takes some minutes, can be stopped, and goes on from there. Then the game starts.

What your PC needs
- Windows 10 or 11 (64 bit), a processor with AVX2 (Intel from 2013, AMD from 2015), 8 GB of memory, a graphics card
  with Vulkan 1.3.
- 7 GB of free space for an .iso; 2 to 3 GB if your copy is a folder, which is then played from where it is: keep it there.

Playing
- Settings: "Killzone HD Configuration" (Start menu, or beside the game), before you start the game. While it runs, nothing
  is saved there. In the game: OPTIONS, PC SETTINGS.
- No picture, or a wrong one, after a change? Close the game, start the Configuration, RESTORE DEFAULTS, SAVE.
- Keys: W A S D walk, the mouse looks, left button fires, F or the middle button second fire, right button zooms, the wheel
  changes the weapon (in a scope it zooms), E or Space action, R reload, G grenade, Q weapon (held: pick one up), Shift sprint, Ctrl or C
  crouch, V heat vision, Tab objectives, Esc pause. All can be changed. Controllers work by themselves; what you used last
  leads, and the game shows its buttons.
- Controllers: held in the hand so far: DualSense. Meant to work, tried with made-up ones only: Xbox 360, One and Series,
  DualShock 3 and 4, Switch Pro, Joy-Cons, 8BitDo, Steam Deck and others that SDL knows. Yours does not work? Tell us
  its name.
- F2 shows the frame rate, Alt+Enter changes between whole screen and window.
- To the desktop: "Exit to desktop" under GAME in the main menu, and in the pause menu.
- The language is chosen in the game: OPTIONS, Language.

Good to know
- A new version: PC settings, System, "Check for updates", or the same button in the Configuration. It shows what is new,
  and on your yes it is downloaded, checked and installed. Saved games and settings stay. By hand it works too: start
  the new download.
- Keep your .iso or your game folder: Repair needs it. Downloads (.7z, PS3UPDAT.PUP) may be deleted. Never delete an RPCS3
  folder that you use: the saved games of all your games are in it.
- Something is damaged? The game says so and offers Repair. The setup again: hold Shift while the game starts.
- To remove it: delete its folder (normally %LOCALAPPDATA%\Programs\Killzone HD) and the shortcuts.
  Your saved games are in recompdata\user there. There are no registry entries.
- Copies of your saved games are in recompdata\user\older saves. To go back: close the game and copy the folders of the
  time you want into recompdata\user.
- Saved games in RPCS3, or in the folder of an earlier version, are offered at the first start; they are copied.
- The internet: from the second start on the game asks the page of this port on GitHub once at each start whether there is
  a newer version. PC settings, System, "Notify me of updates" turns that off. Everything else only when you press a
  button that says so. Nothing is loaded by itself, and we send nothing about you; like every page that you open, GitHub
  sees your internet address.
- A fault? Never pass on anything from the folder recompdata itself: it contains the game.

For those who like the command line
- --prepare --folder "D:\Games\Killzone" does all of it without a window. --game, --decrypt and --system name single
  things, --data the place for what is made, --download is the button "Get what is missing". --repair looks at all files.
  A folder with decrypted files (EBOOT.elf, libsre.prx, flashMP3.pic) can take the place of RPCS3.
- With an empty file portable.txt beside the program it installs right where it is.

The source code lies on the page of this download (GPL 3). Licences: bin\licenses\READ-ME-FIRST.txt.
This is a fan project. It has nothing to do with Sony or Guerrilla Games and is not approved by them. "Killzone" and
"PlayStation" are trademarks of Sony Interactive Entertainment.
