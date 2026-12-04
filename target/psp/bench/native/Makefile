TARGET = bench-native
OBJS = main.o scenes.o
VPATH = ..

CFLAGS = -O2 -G0 -Wall -Wextra
LIBS = -lpspgu

# INSTRUMENT=1 adds per-frame GU counters; timing runs use INSTRUMENT=0 so the
# measurement is not paying for the instrument it is validating.
INSTRUMENT ?= 0
ifeq ($(INSTRUMENT),1)
  OBJS += instrument.o
  CFLAGS += -DBENCH_INSTRUMENT=1
  LDFLAGS += -Wl,--wrap=sceGuDrawArray -Wl,--wrap=sceGuTexImage
endif

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
