TARGET = memmap
OBJS = main.o

CFLAGS = -O2 -G0 -Wall -Wextra
LIBS = -lpspge

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
