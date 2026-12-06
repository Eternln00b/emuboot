One folder per system, here, in /os:

  /os/NextSFBox/os.cfg           description (optional, see below)
  /os/NextSFBox/kernel8-32.img   the system's kernel for this Pi model:
                                   kernel.img     Pi 1, Zero, Zero W
                                   kernel7.img    Pi 2
                                   kernel8-32.img Pi 3, 3+, Zero 2 W
                                                  (or else kernel7.img)

os.cfg (one value per line, everything is optional; without it, the folder
name is used as the name):

  name=Next SF-Box
  system=Super Nintendo
  emulator=Snes9x 1.63
  version=1.0
  build=2026-12-01
  kernel=kernel8-32.img

The system also keeps its data there (frontend/, settings...).

Don't copy a system's config.txt, cmdline.txt or firmware files: emuBoot's,
at the root of the card, are shared by all systems.
