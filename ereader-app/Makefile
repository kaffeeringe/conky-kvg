# Cross-build of the KVG departures app for PocketBook eReaders (ARM).
#
# Uses the PocketBook SDK's own toolchain (arm-obreey-linux-gnueabi), which
# matches the device firmware's glibc/ABI. Default paths assume the
# blchinezu/pocketbook-sdk clone; override via env if needed.
#
#   make                build kvg-ereader.app
#   make install DEST=/run/media/$USER/Pocket622   copy to mounted reader
#   make clean

PB_SDK  ?= $(HOME)/pocketbook-sdk/SDK_481/arm-obreey-linux-gnueabi/sysroot/usr/local
CROSS_COMPILE ?= $(PB_SDK)/../../../bin/arm-obreey-linux-gnueabi-
CC      := $(CROSS_COMPILE)gcc

CFLAGS  ?= -O2 -Wall -Wextra -I$(PB_SDK)/include -I$(PB_SDK)/include/freetype2 -I$(PB_SDK)/../include -I$(PB_SDK)/../include/freetype2
LDFLAGS ?= -L$(PB_SDK)/lib -Wl,--allow-shlib-undefined
LDLIBS  ?= -linkview $(PB_SDK)/../lib/libfreetype.so $(PB_SDK)/../lib/libz.so -lm

APP := kvg-ereader.app
SRC := src/main.c src/kvg_json.c
HDR := src/kvg_json.h

all: $(APP)

$(APP): $(SRC) $(HDR)
	$(CC) $(CFLAGS) -o $@ $(SRC) $(LDFLAGS) $(LDLIBS)

install: $(APP)
	cp $(APP) "$(DEST)/applications/$(APP)"

clean:
	rm -f $(APP)

.PHONY: all install clean
