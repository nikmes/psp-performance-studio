# Local copy of raylib-psp's 3D showcase for profiling.
# REGRESS_WRAPS=0 (default) builds the natural path; the stock sample's
# double/malloc wraps are omitted so the profile measures real code.

TARGET = raylib-3d
OBJS = main.o regress_stub.o psp_counters.o

RAYLIB ?= /home/psp/raylib-psp
CFLAGS = -Wall -O2 -DPLATFORM_PSP -DGRAPHICS_API_OPENGL_11 -DPSP_BATCH=1 \
         -DSHOWCASE_FRAMES=600 -DSHOWCASE_VSYNC=1 -DWRAP_COUNTERS \
         -I$(RAYLIB)/src -I$(RAYLIB)/src/platforms -I.
LIBS = -lraylib -lpng -lz -lglut -lGLU -lGL -lpspgu -lpspvfpu \
       -lpspaudio -lpthread -latomic

LDFLAGS += -Wl,--wrap=glBegin -Wl,--wrap=glEnd \
           -Wl,--wrap=glVertex2f -Wl,--wrap=glVertex2i \
           -Wl,--wrap=glBindTexture \
           -Wl,--wrap=glDrawArrays -Wl,--wrap=glDrawElements \
           -Wl,--wrap=eglSwapBuffers

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
