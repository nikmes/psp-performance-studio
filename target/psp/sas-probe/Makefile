TARGET = sas-probe
OBJS = main.o

CFLAGS = -O2 -G0 -Wall -Wextra
LIBS = -lpspsascore -lpsputility -lpspaudio -lm

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
