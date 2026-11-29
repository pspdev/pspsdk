TARGET = custom_startup
OBJS = main.o
BUILD_PRX = 1

CFLAGS = -O2 -Wall -Werror
# Supply our own module_start instead of using the SDK's crt0.
LDFLAGS = -nostdlib
# Only pull in the native APIs and the string routines used by pspdebug.
LIBS = -lpspdebug -lpspdisplay -lpspge -lpspctrl -lpspmodinfo -lpspuser -lc

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Custom startup

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

all: check

.PHONY: check
check: $(TARGET).elf
	PSPSDK="$(PSPSDK)" sh check.sh $(TARGET).elf
