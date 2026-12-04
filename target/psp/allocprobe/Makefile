TARGET = allocprobe
OBJS = main.o

CFLAGS = -O2 -G0 -Wall -Wextra
LIBS =

# ALLOC_INSTRUMENT=0 builds the same pattern with no wrappers and writes no
# allocations file, which is the control arm for the wrapper's cost.
ALLOC_INSTRUMENT ?= 1
ifeq ($(ALLOC_INSTRUMENT),1)
  OBJS += allocwrap.o
  CFLAGS += -DALLOC_INSTRUMENT=1
  LDFLAGS += -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc -Wl,--wrap=free
endif

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
