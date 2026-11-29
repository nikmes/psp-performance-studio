TARGET = kernelprobe
OBJS = main.o

CFLAGS = -O2 -G0 -Wall -Wextra
USE_KERNEL_LIBS = 1

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
