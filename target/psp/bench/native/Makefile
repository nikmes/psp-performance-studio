TARGET = bench-native
OBJS = main.o scenes.o
VPATH = ..

OPT ?= O2
# DRAWS is B10's triangle count; 200 is the deliberate regression used to prove
# the baseline rule fails when the work doubles.
DRAWS ?= 100
CFLAGS = -$(OPT) -G0 -Wall -Wextra -DBENCH_DRAWS=$(DRAWS)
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
