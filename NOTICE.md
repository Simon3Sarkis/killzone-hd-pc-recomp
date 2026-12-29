# Parts of other projects

The project's own code is under the GPL-3.0 (`LICENSE`), with an additional permission for use with NVIDIA DLSS, Intel XeSS and AMD FSR (`LICENSE-ADDITIONAL-PERMISSION.txt`). These parts come from others and keep their licences:

| Part | Where | Licence and its text |
|---|---|---|
| rexglue SDK (setup window, pause menu, overlay; changed), with portions of the Xenia project | `kit/launcher/shared`, `kit/launcher/src/launcher_dialog.*`, `kit/launcher/tests/pause` | BSD 3-Clause, `kit/launcher/shared/LICENSE` |
| Dear ImGui | `kit/launcher/third_party/imgui` | MIT, `kit/launcher/third_party/imgui/LICENSE.txt` |
| SDL 3 (headers and a built library) and SDL_GameControllerDB | `kit/launcher/third_party/sdl3` | zlib, `kit/launcher/third_party/sdl3/LICENSE.txt`, `kit/launcher/packaging/licenses` |
| minimp3 | `kit/third_party/minimp3` | CC0 1.0, `kit/third_party/minimp3/LICENSE.txt` |
| Vulkan headers | `kit/third_party/vulkan`, `kit/third_party/vk_video` | Apache 2.0 or MIT, in the heads of the files |
| Signal Narrow (font, made from Inter) | `port/launcher/look/title.ttf` | SIL Open Font License 1.1, `port/launcher/look/title_licence.txt` |
| AMD FSR 3 | `kit/third_party/fsr3` | MIT, `kit/launcher/packaging/licenses/AMD-FSR3.txt` |
| The icon | `port/launcher/icon` | by FrostWolf, SteamGridDB; the artwork belongs to Sony Interactive Entertainment. Not under the GPL |
| Anton (font) | `kit/launcher/fonts` | SIL Open Font License 1.1, `kit/launcher/fonts/Anton-OFL.txt` |
| Inter (font) | `kit/launcher/shared/ui/fonts_inter.cpp` | SIL Open Font License 1.1, in the head of the file |
| Table of SPU opcodes for a test, from the Linux kernel (`arch/powerpc/xmon/spu-insns.h`, Copyright 2006 Free Software Foundation) | `kit/tests/spu/opcodes.py` | GPL-2.0-or-later |
| PlayStation 2 effects | `port/src/ps2_style.*`, `port/src/ps2_files.cpp` and what belongs to them | GPL-3.0 as the project, by MarkPremier |

`port/launcher/packaging/LICENCES.txt` lists what a built package would contain in addition (LLVM, Python, shaderc).
On Linux the films are decoded by the system's FFmpeg (LGPL), loaded at run time. The Linux download brings a small one of its own for systems that have none with H.264, with its sources and licence (`port/linux/top/licenses/READ-ME-FIRST.txt`).
