TARGET = raylib-smoke
OBJS = main.o

CFLAGS = -Wall -O2 -DPLATFORM_PSP -DGRAPHICS_API_OPENGL_11 -DPSP_BATCH=1

LIBS = -lraylib -lpng -lz -lglut -lGLU -lGL -lpspgu -lpspvfpu

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
