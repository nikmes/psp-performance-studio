TARGET = bench-oslib
OBJS = main.o

CFLAGS = -O2 -G0 -Wall -Wextra
LIBS = -losl -lpng -lz -lm -lpsphprm -lpspgu -lpspvfpu -lpspaudio -lpsppower

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
