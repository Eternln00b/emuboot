#
# Makefile - sélecteur d'OS (Circle seul, un cœur)
#
# CIRCLEHOME : copie de Circle compilée pour le modèle (setup.sh)
#

CIRCLEHOME ?= ../circle

OBJS	= main.o kernel.o gfx.o pad.o oslist.o config.o sysinfo.o ui.o

LIBS	= $(CIRCLEHOME)/addon/fatfs/libfatfs.a \
	  $(CIRCLEHOME)/addon/SDCard/libsdcard.a \
	  $(CIRCLEHOME)/lib/usb/libusb.a \
	  $(CIRCLEHOME)/lib/input/libinput.a \
	  $(CIRCLEHOME)/lib/fs/libfs.a \
	  $(CIRCLEHOME)/lib/libcircle.a


include $(CIRCLEHOME)/Rules.mk

-include $(DEPS)
