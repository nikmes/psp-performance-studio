TARGET = oslib-bench
OBJS = main.o

CFLAGS = -O2 -G0 -Wall -Wextra
LIBS = -losl -lpng -lz -lm -lpsphprm -lpspgu -lpspvfpu -lpspaudio -lpsppower

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0
PSP_EBOOT_TITLE = OSLib bench

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
