# Control Panel, the desk accessory (docs/analysis/control-panel-design-2026-12-22.md).
#
#   make [newtos]                -> CPANEL.NAC for NewTOS (newtos-cc, gemlib)
#   make card DEST=/Volumes/X/   -> copy CPANEL.NAC there (C:\ACC or C:\)
#   make clean

PROG   = CPANEL
KIND   = nac
SRCS   = core/panel.c core/draw.c core/model.c core/text.c \
         pages/pg_system.c pages/pg_cpu.c pages/pg_display.c \
         pages/pg_memory.c pages/pg_sdcard.c pages/pg_input.c \
         platform/std_info.c platform/newtos/plat_newtos.c \
         platform/newtos/startfile.c platform/newtos/configtxt.c
LIBS   =
CFLAGS = -Os -Wall -Wextra

NEWTOS_SDK ?= ..

# First in the file, so it is what a plain `make` builds.
.PHONY: newtos
newtos: all

include $(NEWTOS_SDK)/mk/newtos.mk
