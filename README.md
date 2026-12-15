# ThePunisher-MD-X360

*English | [Português](LEIAME.md)*

The Punisher (Capcom, 1994) for the Mega Drive/Genesis running **natively** on a modded Xbox 360: 60 fps, 1280x720, two players, Nick Fury solo, save states and a pause menu.

It isn't an emulator running the game one instruction at a time. I started from [Streets-Of-Rage-Recomp](https://github.com/OriginalSwayze/Streets-Of-Rage-Recomp) by OriginalSwayze, which translates a Mega Drive game's own 68000 code to C, and I ported it to the Xbox 360 for this game. The translation is made on your PC from **your** ROM and compiled into the `.xex`. The sound chips and the video chip are still emulated around it.

> **There is no game in here.** No ROM, no translated code, no prebuilt `.xex`, and no Microsoft SDK. You need your own ROM and the tools below to build it. Please don't ask me for ROMs.

---

## Screenshots (real Xbox 360)

| | |
|---|---|
| ![Title](screenshots/01-title.jpg) | ![Fighter select](screenshots/02-fighter-select.jpg) |
| ![Stage 1, Nick Fury](screenshots/03-bar-fight.jpg) | ![Stage 1, Nick Fury](screenshots/04-bar-fight-blam.jpg) |
| ![Pause menu](screenshots/05-pause-menu.jpg) | ![Save state](screenshots/06-save-state.jpg) |

## What works

- 60 fps, one game frame per TV refresh
- 1280x720, the original 4:3 picture in the middle of the screen
- Two players: the second controller joins with Start (so far tried on the PC build)
- Nick Fury alone on one controller: pick him in the game's own Options ("P1-NICK FURY"). The cartridge forgets it when you turn it off; the port remembers it
- Save states (9 slots) with a picture of the moment, checked when loaded, with a backup of the previous one
- Pause menu: save states, fast-forward, picture and sound options
- Any button anywhere: in Controls, pick the action, press A, then press the button you want for it (any button, trigger or stick click, so arcade sticks work too). Nothing pressed for 5 seconds keeps the old one
- Sound on its own core

I played it on a real console through the first stage and into the second, at 60 fps, with save states.

## What you need

### On the console
- A modded Xbox 360 (RGH/JTAG) with Aurora, FreeStyle Dash or XeXMenu

### On the PC (Windows 10/11)
1. **WSL** with Ubuntu. The Xbox build runs there.
2. **[OXDK](https://github.com/MrMilenko/OXDK)** in WSL, with its LLVM built with the Xenon patches from `OXDK/xbox360/llvm`, plus the one in `port/tools/patches/llvm-lld-thunk-r0.patch`.
3. **Xbox 360 SDK (XDK)** files where OXDK looks for them (`~/xdk360/XDK`).
4. **Visual Studio 2022 Build Tools** with C++ and its clang, for the PC build of the base.
5. **Node.js**, for the base's translator.
6. **Git**.

### The ROM
**The Punisher (USA)**, SHA-1 `4ef2675e728903925a7b865daa75ed66bbe24829`.

The code is translated by address, so another dump or region won't work.

## Building

**1. Download this project and the base**, in a folder without spaces in the path:

```bash
git clone https://github.com/EduDicaseGameplay/ThePunisher-MD-X360.git
cd ThePunisher-MD-X360
git clone --recursive https://github.com/OriginalSwayze/Streets-Of-Rage-Recomp.git referencias/Streets-Of-Rage-Recomp
git -C referencias/Streets-Of-Rage-Recomp checkout 006ff0f
```

I made the port on that commit of the base.

**2. Add your ROM to the base.** Put it in `rom\` and, in `referencias\Streets-Of-Rage-Recomp`:

```
node tools\new-game.mjs "C:\path\to\ThePunisher-MD-X360\rom\your_rom.md" --name punisher
```

**3. Translate the game and build it for PC.** This plays the game without a window to find its code, translates it and checks the result. It takes a while:

```
port\tools\pckit.bat
```

**4. Build the base for PC with the port's runtime** once. The Xbox build uses the config, the tables and the fonts it makes:

```
port\tools\pcbuild.bat
```

**5. Build the `.xex`** in WSL:

```bash
bash port/tools/build.sh
```

`make` doesn't take spaces in paths. If the project is under `C:\Users\...\Desktop\My folder`, make a link first: `ln -s "/mnt/c/.../ThePunisher-MD-X360" ~/punisher` and run `bash ~/punisher/port/tools/build.sh`.

The result is `port/build/xex/default.xex`.

## On the console

Make a folder (for example `Hdd1:\Games\ThePunisher`) with:

```
default.xex
punisher.bin   your ROM (.bin, .md, .gen or .smd), here or in a rom\ folder next to it
```

Controls: D-pad or left stick to move, X attack, A jump, X+A together for the special move, B is the Mega Drive's C, Start pauses the game. **Back** opens the port's menu (LB/RB change tabs). Back + Start held for 3 seconds quits.

If something goes wrong, `punisher_log.txt` next to the `.xex` says where it stopped.

## Credits

- [Streets-Of-Rage-Recomp](https://github.com/OriginalSwayze/Streets-Of-Rage-Recomp) by OriginalSwayze (MIT): the translator and the runtime this port changes
- [OXDK](https://github.com/MrMilenko/OXDK) by MrMilenko (public domain): the toolchain
- Musashi, z80 by superzazu and ymfm by Aaron Giles, through the base

See `THIRD_PARTY.txt` and `LICENSE`. The Punisher and Nick Fury belong to Marvel; the game belongs to Capcom.
