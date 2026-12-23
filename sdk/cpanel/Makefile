# Control Panel, the desk accessory (docs/analysis/control-panel-design-2026-12-22.md).
#
#   make [newtos]                -> CPANEL.NAC for NewTOS (newtos-cc, gemlib)
#   make m68k                    -> build/m68k/CPANEL.ACC for an Atari TOS, 68000 and up
#   make m5475                   -> build/m5475/CPANEL.ACC, the same for ColdFire
#   make card DEST=/Volumes/X/   -> copy CPANEL.NAC there (C:\ACC or C:\)
#   make clean
#
# The same core and pages for all of them; only the platform files differ.

COMMON = core/panel.c core/draw.c core/paint.c core/model.c core/text.c \
         pages/pg_system.c pages/pg_cpu.c pages/pg_display.c \
         pages/pg_memory.c pages/pg_sdcard.c pages/pg_input.c \
         platform/std_info.c

PROG   = CPANEL
KIND   = nac
SRCS   = $(COMMON) platform/newtos/plat_newtos.c \
         platform/newtos/startfile.c platform/newtos/configtxt.c
LIBS   =
CFLAGS = -Os -Wall -Wextra

NEWTOS_SDK ?= ..

# First in the file, so it is what a plain `make` builds.
.PHONY: newtos
newtos: all

include $(NEWTOS_SDK)/mk/newtos.mk

# The Atari accessories: the cross compiler of the oracle with its own mintlib
# and gemlib (docs/analysis/ORACLE.md section 1). A NewTOS build needs neither.
-include ../../tools/oracle/oracle.env
CROSS_MINT ?= $(ORACLE_CROSS_MINT)

TOS_SRCS = $(COMMON) platform/tos/plat_tos.c
CPU_m68k  = -m68000
CPU_m5475 = -mcpu=5475

.PHONY: m68k m5475
m68k m5475: %: $(BUILD)/%/CPANEL.ACC

define TOS_TARGET
OBJS_$(1) := $$(addprefix $$(BUILD)/$(1)/,$$(TOS_SRCS:.c=.o))

$$(BUILD)/$(1)/CPANEL.ACC: $$(OBJS_$(1)) Makefile
	$$(CROSS_MINT)gcc $$(CPU_$(1)) -s $$(OBJS_$(1)) -lgem -o $$@

$$(BUILD)/$(1)/%.o: %.c Makefile
	@mkdir -p $$(dir $$@)
	$$(CROSS_MINT)gcc $$(CPU_$(1)) $$(CFLAGS) -MMD -MP -c $$< -o $$@

-include $$(OBJS_$(1):.o=.d)
endef
$(foreach t,m68k m5475,$(eval $(call TOS_TARGET,$(t))))
