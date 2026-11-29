TARGET = spin
OBJS = main.o

CFLAGS = -O2 -G0 -Wall -Wextra
LIBS =

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

# PLAIN=1 builds the same loop without counters, as the control arm.
PLAIN ?= 0
ifeq ($(PLAIN),1)
CFLAGS += -DSPIN_PLAIN
TARGET := spin-plain
endif

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
