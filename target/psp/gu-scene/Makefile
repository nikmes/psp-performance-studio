TARGET = gu-scene
OBJS = main.o

CFLAGS = -O2 -G0 -Wall -Wextra

# DRAWS=0 builds the same scene without draw calls, used to label the draw
# opcode by experiment rather than by guess.
DRAWS ?= 10
CFLAGS += -DDRAWS_PER_ITERATION=$(DRAWS)

# Planted stall: every STALL_EVERY-th iteration sleeps STALL_US before building
# its list. 0 disables it, which is the busy fixture.
STALL_EVERY ?= 0
STALL_US ?= 5000
CFLAGS += -DSTALL_EVERY=$(STALL_EVERY) -DSTALL_US=$(STALL_US)
LIBS = -lpspgu

# Switching INSTRUMENT changes CFLAGS, so run `make clean` between the two
# builds; a stale main.o from the other mode links silently.
INSTRUMENT ?= 0
ifeq ($(INSTRUMENT),1)
  OBJS += instrument.o
  CFLAGS += -DGU_INSTRUMENT=1
  LDFLAGS += -Wl,--wrap=sceGuDrawArray -Wl,--wrap=sceGuDrawArrayN -Wl,--wrap=sceGuTexImage
endif

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
