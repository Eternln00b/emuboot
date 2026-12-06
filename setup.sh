#!/bin/bash
#
# setup.sh - builds emuBoot, the OS selector (Circle, Raspberry Pi 1, 2 and 3, 32-bit)
#
# Run it at the root of the repository, after a clone (steps already done
# are detected and skipped, so it can safely be run again).
#
#   ./setup.sh                 asks for the action and the Pi model
#   ./setup.sh -m 3            Pi 3: build
#   ./setup.sh -m 1 -c         Pi 1: clean
#   ./setup.sh -a -d           all models: clean everything
#   ./setup.sh -m 2 -o MyOS    Pi 2: build, SD card ready in MyOS/
#
# Options (the model is asked for if missing):
#   -m, --model N     model: 1 (Pi 1, Zero, Zero W), 2 (Pi 2),
#                     3 (Pi 3, 3+, Zero 2 W), all (cleaning only)
#   -a, --all         all models (= -m all)
#   -b, --build       build (default action with options)
#   -c, --clean       removes the objects and the kernel
#   -d, --distclean   --clean + the built copy of Circle
#   -o, --output NAME folder ready to copy to the SD card (default: emuBoot,
#                     in the repository; an absolute path is also accepted)
#   -h, --help        this help
#
# Requirements: arm-none-eabi-gcc (32-bit ARM toolchain), make, git.
# Pi boot files (bootcode.bin, start.elf, fixup.dat): put them in boot/,
# from the raspberrypi/firmware repository.

set -e
export BUILD_AREA=$(dirname "$(readlink -f "$0")")

# one model at a time, like the systems:
#   1 -> kernel.img     (Pi 1, Zero, Zero W)
#   2 -> kernel7.img    (Pi 2)
#   3 -> kernel8-32.img (Pi 3, 3+, Zero 2 W)
# Each model has its own copy of Circle in build/piN/ (about 20 MB).
models=(1 2 3)

# output folder: boot/ + the selector + sdcard/ (root of the SD card)
OUTPUT_DEFAULT="emuBoot"

# asks for a value ($1 = question, $2 = default), result in $answer
ask() {

	answer=""

	if [[ -t 0 ]] ; then

		read -rp "$1 [$2] : " answer

	fi

	answer=${answer:-$2}

}

# --- action and model: options, or else questions -----------------------------

RASPPI=""
ACTION=""
OUTPUT=""
OPTIONS=$#

usage() {

	sed -n '/^# Run it/,/^# Requirements/p' "$0" | sed '$d; s/^# \{0,1\}//'

}

while [[ $# -gt 0 ]]
do

	case "$1" in

		-m|--model)

			if [[ $# -lt 2 ]] ; then

				echo "Error: $1 expects a model (1, 2, 3 or all)"
				exit 1

			fi

			RASPPI="$2"
			shift
			;;

		--model=*) RASPPI="${1#*=}" ;;

		-o|--output)

			if [[ $# -lt 2 || -z $2 ]] ; then

				echo "Error: $1 expects a folder name"
				exit 1

			fi

			OUTPUT="$2"
			shift
			;;

		--output=*) OUTPUT="${1#*=}" ;;
		-a|--all) RASPPI="all" ;;
		-b|--build) ACTION="build" ;;
		-c|--clean) ACTION="clean" ;;
		-d|--distclean) ACTION="distclean" ;;
		-h|--help) usage ; exit 0 ;;
		*) echo "Error: unknown option \"$1\" (see ./setup.sh --help)" ; exit 1 ;;

	esac

	shift

done

# without any option: ask for the action; with options: build
if [[ $OPTIONS -eq 0 ]] ; then

	echo "Action:"
	echo "  1) Build"
	echo "  2) Clean: objects and kernel"
	echo "  3) Clean everything: also the built copy of Circle"
	echo "  q) Quit"
	ask "Choice" 1

	case "$answer" in

		1) ACTION="build" ;;
		2) ACTION="clean" ;;
		3) ACTION="distclean" ;;
		q|Q) exit 0 ;;
		*) echo "Error: unknown choice \"$answer\"" ; exit 1 ;;

	esac

fi

ACTION=${ACTION:-build}

if [[ -z $RASPPI ]] ; then

	echo "Raspberry Pi model:"
	echo "  1) Pi 1, Zero, Zero W"
	echo "  2) Pi 2"
	echo "  3) Pi 3, Pi 3+, Zero 2 W"

	if [[ $ACTION != "build" ]] ; then

		echo "  a) All models"

	fi

	ask "Choice" 3
	RASPPI=$answer

	if [[ $RASPPI = "a" || $RASPPI = "A" ]] ; then

		RASPPI="all"

	fi

fi

if [[ $RASPPI = "all" ]] ; then

	if [[ $ACTION = "build" ]] ; then

		echo "Error: builds are done one model at a time (-m 1, 2 or 3)"
		exit 1

	fi

elif [[ ! " ${models[*]} " =~ " $RASPPI " ]] ; then

	echo "Error: unknown model \"$RASPPI\" (possible: ${models[*]} all)"
	exit 1

fi

# without any option: also ask for the output folder
if [[ -z $OUTPUT && $OPTIONS -eq 0 && $ACTION = "build" ]] ; then

	ask "Folder for the SD card" "$OUTPUT_DEFAULT"
	OUTPUT=$answer

fi

OUTPUT=${OUTPUT:-$OUTPUT_DEFAULT}

# plain name: inside the repository
if [[ $OUTPUT != /* ]] ; then

	OUTPUT="$BUILD_AREA/$OUTPUT"

fi

OUTPUT=$(readlink -m "$OUTPUT")

# never write into the repository itself or into one of its folders
for protected in "" boot build circle sdcard src tools
do

	if [[ $OUTPUT = "$(readlink -m "$BUILD_AREA/$protected")" ]] ; then

		echo "Error: \"$OUTPUT\" is a folder of the repository, choose another name"
		exit 1

	fi

done

# name of the kernel built for a model ($1), result in $KERNEL
kernel_name() {

	case "$1" in

		1) KERNEL="kernel" ;;
		2) KERNEL="kernel7" ;;
		*) KERNEL="kernel8-32" ;;

	esac

}

# --- cleaning ----------------------------------------------------------------

if [[ $ACTION = "clean" || $ACTION = "distclean" ]] ; then

	if [[ $RASPPI = "all" ]] ; then

		clean_models=("${models[@]}")

	else

		clean_models=("$RASPPI")

	fi

	for model in "${clean_models[@]}"
	do

		echo "== Cleaning Pi $model"
		kernel_name "$model"
		rm -rf "$BUILD_AREA/build/pi$model/app"
		rm -f "$OUTPUT/$KERNEL.img"

		if [[ $ACTION = "distclean" ]] ; then

			rm -rf "$BUILD_AREA/build/pi$model"

		fi

	done

	if [[ $ACTION = "distclean" ]] ; then

		rmdir "$BUILD_AREA/build" 2>/dev/null || true

	fi

	echo "Done."
	exit 0

fi

kernel_name "$RASPPI"
circle="$BUILD_AREA/build/pi$RASPPI/circle"
app="$BUILD_AREA/build/pi$RASPPI/app"

cd "$BUILD_AREA"

if ! git rev-parse --is-inside-work-tree >/dev/null 2>&1 ; then

	echo "Error: $BUILD_AREA is not a git repository."
	echo "Get the project with: git clone <repository-url> (not the \"Download ZIP\" button)"
	exit 1

fi

echo "== Circle submodule (without its own submodules: not needed here)"
export GIT_TERMINAL_PROMPT=0
# the repository must know which Circle version to use (submodule link): it
# is lost if the files were uploaded without the .git folder (web interface)
if ! git ls-files -s circle | grep -q '^160000' ; then

	echo "Error: the circle submodule is not registered in this repository."
	echo "To restore it (the Circle version used by emuBoot):"
	echo "  rmdir circle 2>/dev/null"
	echo "  git update-index --add --cacheinfo 160000,7a81e1b480fe7d19fc1fc695b89bff0a0848f44b,circle"
	echo "  git commit -m \"circle submodule\" && git push"
	echo "then run ./setup.sh again."
	exit 1

fi

git submodule update --init circle

# --- Circle, one copy per model -----------------------------------------------

if [[ ! -f $circle/lib/libcircle.a || ! -f $circle/addon/fatfs/libfatfs.a ]] ; then

	echo "== Circle for Pi $RASPPI"
	rm -rf "$circle"
	mkdir -p "$circle"
	git -C circle archive HEAD | tar -x -C "$circle"

	# a single core: required for kernel chaining (EnableChainBoot)
	cat > "$circle/Config.mk" <<CFG
RASPPI = $RASPPI
AARCH = 32
PREFIX = arm-none-eabi-
FLOAT_ABI = hard
CFG

	for dir in lib lib/usb lib/input lib/fs addon/SDCard addon/fatfs
	do

		make -C "$circle/$dir" -j"$(nproc)"

	done

fi

# --- selector -------------------------------------------------------------------

echo "== emuBoot for Pi $RASPPI"
rm -rf "$app"
mkdir -p "$app"
cp "$BUILD_AREA"/src/* "$app"/
make -C "$app" CIRCLEHOME="$circle" -j"$(nproc)"

# --- folder ready to copy to the SD card ------------------------------------------

echo "== SD card: $OUTPUT"
mkdir -p "$OUTPUT"
cp -r "$BUILD_AREA"/boot/. "$OUTPUT"/
cp -r "$BUILD_AREA"/sdcard/. "$OUTPUT"/
cp "$app/$KERNEL.img" "$OUTPUT"/

for fw in bootcode.bin start.elf fixup.dat
do

	if [[ ! -f $OUTPUT/$fw ]] ; then

		echo "Warning: $fw is missing (get it from the boot/ folder of the raspberrypi/firmware repository)"

	fi

done

echo
echo "Done: copy the contents of $OUTPUT to the root of the SD card,"
echo "then each system into its own folder: $OUTPUT/os/<SystemName>/ (see os/README.txt)."
