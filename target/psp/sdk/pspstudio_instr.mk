# Include from a probe Makefile after its own CFLAGS/LIBS and before
# $(PSPSDK)/lib/build.mak:
#
#   INSTRUMENT ?= 0
#   include ../sdk/pspstudio_instr.mk
#
# INSTRUMENT=0 links nothing. INSTRUMENT=1 adds the archive, the include path
# and the three wrap flags. Build the archive for the active toolchain first:
#   make -C target/psp/sdk

PSPSTUDIO_SDK := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))

PSPSTUDIO_INSTR_LDFLAGS = -Wl,--wrap=sceGuDrawArray \
                          -Wl,--wrap=sceGuDrawArrayN \
                          -Wl,--wrap=sceGuTexImage

# The frame split is inline; its header is always available.
CFLAGS += -I$(PSPSTUDIO_SDK)/include

ifeq ($(INSTRUMENT),1)
  ifeq ($(wildcard $(PSPSTUDIO_SDK)/libpspstudio_instr.a),)
    $(error run make -C $(PSPSTUDIO_SDK) first)
  endif
  CFLAGS += -DPSPSTUDIO_INSTRUMENT=1
  # The archive references __real_sceGu*; it must appear before -lpspgu so the
  # later library resolves those symbols.
  LIBS := -L$(PSPSTUDIO_SDK) -lpspstudio_instr $(LIBS)
  LDFLAGS += $(PSPSTUDIO_INSTR_LDFLAGS)
endif
