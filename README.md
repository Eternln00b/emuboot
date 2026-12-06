<h1 align="center">emuBoot</h1>

<p align="center">
  An OS menu selector interface for the Raspberry Pi.<br>
  Several emulation systems on one SD card: choose one, and it starts.
</p>

---

emuBoot is built on [Circle](https://github.com/rsta2/circle). The Pi boots
into emuBoot, which lists the systems installed on the SD card (Advice OS,
Next SF-Box...) and starts the one you choose, without rebooting the Pi.

It is part of the same family of bare metal projects as **Advice OS** (Sega
8 and 16-bit, the base of these projects) and **Next SF-Box** (Super
Nintendo). Both can be built for emuBoot with their own `setup.sh`.

- Lists the systems found in `/os/` on the SD card, with their details
  (system, emulator, version, build date).
- Always waits for your choice; the last system started is preselected.
- USB gamepads, with remappable buttons: the D-pad always works.
- An *Information* page: Pi model, clocks, temperature, memory, SD card,
  display, firmware.
- Leaves the hardware clean for the system it starts: USB reset, GPU
  untouched, CPU cores 1 to 3 still parked.

## Screenshots

| | |
|---|---|
| ![Operating systems](docs/main.png) | ![Second system](docs/main-2.png) |
| The list of systems | Details of the selected system |
| ![Information](docs/info.png) | ![Button setup](docs/button-setup.png) |
| Information page | Button setup |
| ![Waiting for a button](docs/button-binding.png) | |
| Remapping a button | |

*Screenshots from the PC test bench, which runs the same interface code.*

## Getting and building

```bash
git clone <repository-url> emuboot   # not the "Download ZIP" button: it
cd emuboot                           # doesn't include the Circle submodule
./setup.sh
```

`setup.sh` asks for the action (build, clean) and the Pi model, like the
ones of Advice OS and Next SF-Box; `./setup.sh --help` lists the options. It
fetches the Circle submodule, builds a copy of it for the chosen model
(`build/piN/`), builds the selector and prepares the `emuBoot/` folder to
copy to the root of the SD card.

Requirements: `arm-none-eabi-gcc`, `make`, `git`. The firmware files
(`bootcode.bin`, `start.elf`, `fixup.dat`, from the `boot/` folder of the
[raspberrypi/firmware](https://github.com/raspberrypi/firmware) repository)
go in `boot/`.

## SD card

```
/bootcode.bin, start.elf, fixup.dat   firmware (shared)
/config.txt, cmdline.txt              emuBoot's, shared by all systems
/kernel8-32.img (or kernel7.img...)   emuBoot, for this Pi model
/os/AdviceOS/kernel8-32.img           one folder per system: its kernel,
/os/AdviceOS/os.cfg                     its description (emuboot/os.cfg in its repository)
/os/AdviceOS/frontend/, picodrive/      and its data (theme, settings)
/os/NextSFBox/kernel8-32.img
/os/NextSFBox/os.cfg
/os/NextSFBox/frontend/, config.cfg
/roms/megadrive/, /roms/snes/...      games, shared by all systems
/emuboot/config.cfg                   buttons, last system started (created automatically)
```

The easiest way: build each system with its own `setup.sh`, choosing "with
other systems" (or `./setup.sh -m 3 -e`). It produces a folder that holds
exactly what it adds to the card (`os/<OS>/` with its kernel and data,
`roms/`); copy it to the root of the card, on top of emuBoot.

Each system's kernel has the usual name for the model: `kernel.img` (Pi 1,
Zero), `kernel7.img` (Pi 2), `kernel8-32.img` (Pi 3, 3+, Zero 2 W; failing
that, a `kernel7.img` works there too). `os.cfg` is optional (without it,
the folder name is used as the name):

```
name=Next SF-Box
system=Super Nintendo
emulator=Snes9x 1.63
version=1.0
build=2026-12-01
kernel=kernel8-32.img        (optional: another kernel name)
```

`config.txt` is read only once, by the firmware, before emuBoot: its
settings (`gpu_mem`, HDMI...) must suit every system. Don't copy the
systems' own `config.txt`.

## Using it

| Button | System list | Information | Button setup |
|---|---|---|---|
| Up / Down | Choose | | Choose a row |
| A (or Start, or Right) | Start the system / open | Back | |
| B (or Left) | | Back | Left: back |
| X | Information page | Back | |
| Any button | | | Change the row's button |

The list holds the systems, then *Information* (Pi model, clocks,
temperature, memory, SD card, display, firmware) and *Button setup*. The
selector always waits for your choice (no automatic start); the system
started last time is preselected. A system's *Restart* entry restarts the
Pi, so it brings you back to emuBoot.

**Button setup**: the D-pad always works, whatever the gamepad. The A
(boot), B (back) and X (information) buttons are set the same way as in
Next SF-Box: choose the row, press any button, then the one you want (after
5 s without a press, nothing changes). *Default layout* restores the
original layout. Saved in `/emuboot/config.cfg`.

## How it works

- **A single core.** Circle's kernel chaining (`EnableChainBoot`) only works
  from a program that uses a single core. Cores 1 to 3 therefore stay
  parked, as after a normal boot, and the system that starts wakes them up
  itself (sound, box art...).
- **Software rendering.** emuBoot draws into a 640x360 picture, scaled up
  (x3 at 1080p, x2 at 720p) into a simple framebuffer requested from the GPU
  through the mailbox. It doesn't open the accelerated link with the GPU
  (VCHIQ: EGL, OpenGL, Dispmanx): that link only opens cleanly once per
  boot, so it stays free for the system that starts.
- **Before the jump**, emuBoot stops USB, hands the framebuffer back and
  unmounts the SD card; Circle then copies the system's kernel to `0x8000`
  and starts it.

## Limits

- Pi 1, 2, 3 and Zero in 32-bit only (like the systems).
- Each system keeps its data in its own folder under `/os` (Advice OS and
  Next SF-Box do so when built for emuBoot, `setup.sh -e`): two systems
  sharing the same folder would get in each other's way.

## Sources

```
src/kernel.cpp    boot, kernel loading, chaining
src/ui.cpp        screens: list, Information, Button setup
src/gfx.cpp       640x360 software drawing, scaled up to the screen
src/pad.cpp       USB gamepads, remappable buttons
src/oslist.cpp    systems in /os (os.cfg)
src/sysinfo.cpp   Information page (GPU mailbox)
src/config.cpp    /emuboot/config.cfg
src/font8.h       8x8 font (tools/make_font.py)
docs/             images for this README
```

## Licences

- emuBoot: GPL v3 (like Circle, which it links with).
- [Circle](https://github.com/rsta2/circle) (R. Stange): GPL v3.
- FatFs (ChaN), included in Circle: FatFs BSD-style licence.
- Press Start 2P font (CodeMan38): SIL Open Font License,
  `tools/font-OFL.txt`; rendered as 8x8 in `src/font8.h` by
  `tools/make_font.py`.
