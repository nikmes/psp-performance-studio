TARGET = bench-raylib
OBJS = main.o

CFLAGS = -Wall -O2 -DPLATFORM_PSP -DGRAPHICS_API_OPENGL_11 -DPSP_BATCH=1
LIBS = -lraylib -lpng -lz -lglut -lGLU -lGL -lpspgu -lpspvfpu

GE_CAPTURE ?= 1
ifeq ($(GE_CAPTURE),1)
  OBJS += geCap.o
  CFLAGS += -DGE_CAPTURE=1
  LDFLAGS += -Wl,--wrap=sceGuStart -Wl,--wrap=sceGuFinish
endif

INSTRUMENT ?= 1
include ../../sdk/pspstudio_instr.mk

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
