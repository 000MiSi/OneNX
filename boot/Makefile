# SPDX-License-Identifier: GPL-2.0-only
APP_JSON := $(CURDIR)/config.json
include $(DEVKITPRO)/libnx/switch_rules
ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
LD := $(CXX)
LIBS := -lcurl -lz -lmbedtls -lmbedx509 -lmbedcrypto -lnx
LIBPATHS := -L$(PORTLIBS)/lib -L$(LIBNX)/lib
CFLAGS := $(ARCH) -Wall -Os -ffunction-sections -fdata-sections -D__SWITCH__ -DCJSON_NESTING_LIMIT=32 \
 -DAPP_VERSION=\"$(APP_VERSION)\" -I../source -I../lib/libultrahand/common -I$(PORTLIBS)/include -I$(LIBNX)/include
CXXFLAGS := $(CFLAGS) -std=c++23 -fno-exceptions -fno-rtti
LDFLAGS := -specs=$(DEVKITPRO)/libnx/switch.specs $(ARCH) -Wl,--gc-sections
VPATH := ../source:../lib/libultrahand/common
OBJS := $(addprefix build/,start.o alerts.o language.o core.o network.o sd.o cJSON.o)
OFILES := $(OBJS)
.PHONY: all clean
all: build/onenx-boot.nsp
build/onenx-boot.nsp: build/onenx-boot.nso build/onenx-boot.npdm
build/onenx-boot.nso: build/onenx-boot.elf
build/onenx-boot.elf: $(OBJS)
build/onenx-boot.npdm: config.json | build
build:
	@mkdir -p build
build/%.o: %.cpp Makefile ../Makefile | build
	@$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@
build/%.o: %.c Makefile | build
	@$(CC) $(CFLAGS) -MMD -MP -c $< -o $@
clean:
	@rm -rf build exefs onenx-boot.lst
-include $(OBJS:.o=.d)
