# Build the Studio instrumentation addendum for the active PSP toolchain.
#
#   PSPDEV=/home/psp/pspdev PATH=/home/psp/pspdev/bin:$PATH make -C target/psp/sdk
#   PSPDEV=/home/psp/toolchains/pspdev-street \
#       PATH=/home/psp/toolchains/pspdev-street/bin:$PATH make -C target/psp/sdk
#
# PSPDEV must be set explicitly: the shell may inherit the main toolchain and
# psp-config would then resolve the wrong SDK.

PSPSDK ?= $(shell psp-config --pspsdk-path)
# Make defines CC=cc by default, so ?= would not pick the cross compiler.
CC := psp-gcc
AR := psp-ar

CFLAGS ?= -O2 -G0 -Wall -Wextra
CFLAGS += -I$(PSPSDK)/include -Iinclude

LIB = libpspstudio_instr.a
OBJS = instrument.o

all: $(LIB)

$(LIB): $(OBJS)
	$(AR) rcs $@ $^

instrument.o: instrument.c include/pspstudio/instr.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(LIB)

.PHONY: all clean
