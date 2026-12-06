# A local copy of raylib-psp's 2D showcase, used for the VFPU-trig A/B.
# The scene is unchanged; USE_VFPU_TRIG=1 routes sinf/cosf through the
# licence-clean rlpsp_math helpers and adds the VFPU thread attribute.

PSP_2D_BATCH ?= 1

TARGET = raylib-2d
OBJS = main.o psp_counters.o

RAYLIB ?= /home/psp/raylib-psp
CFLAGS = -Wall -O2 -DPLATFORM_PSP -DGRAPHICS_API_OPENGL_11 -DPSP_BATCH=1 \
         -DPSP_2D_BATCH=$(PSP_2D_BATCH) -DSHOWCASE_FRAMES=600 -DSHOWCASE_VSYNC=1 \
         -DSPRITES=1300 -DSTARS=250 -DWRAP_COUNTERS \
         -I$(RAYLIB)/src -I$(RAYLIB)/src/platforms -I.
LIBS = -lraylib -lpng -lz -lglut -lGLU -lGL -lpspgu -lpspvfpu \
       -lpspaudio -lpthread -latomic

USE_VFPU_TRIG ?= 0
ifeq ($(USE_VFPU_TRIG),1)
  CFLAGS += -DUSE_VFPU_TRIG=1 -DPSP_VFPU_HELPERS=1 -DPSP_VFPU_SINCOS=1
  LIBS += -lpspmath
endif

LDFLAGS += -Wl,--wrap=glBegin -Wl,--wrap=glEnd \
           -Wl,--wrap=glVertex2f -Wl,--wrap=glVertex2i \
           -Wl,--wrap=glBindTexture \
           -Wl,--wrap=glDrawArrays -Wl,--wrap=glDrawElements \
           -Wl,--wrap=eglSwapBuffers

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
