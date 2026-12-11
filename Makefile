# Eternal Dominion build. Native:  make        Cross (aarch64 / PortMaster):  make arm64
CXX      ?= g++
BUILD    ?= build
CXXFLAGS ?= -std=c++17 -O2 -g0 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation -Wno-implicit-fallthrough
SDLCFG   ?= sdl2-config
CORE_SRC  = $(wildcard src/core/*.cpp) $(wildcard src/data/*.cpp) $(wildcard src/game/*.cpp)
UI_SRC    = $(wildcard src/ui/*.cpp) src/main.cpp
INC       = -Isrc -Ithird_party $(shell $(SDLCFG) --cflags)
LIBS      = $(shell $(SDLCFG) --libs) -lm
# Cross build for aarch64 handhelds (PortMaster). SYSROOT must hold an old-glibc arm64 userland with libsdl2-dev
# (see docs/BUILDING.md; tools/mk_sysroot.sh builds one from Debian bullseye, glibc 2.31).
SYSROOT  ?= $(CURDIR)/sysroot-arm64
ifdef ARM64
CXX      = aarch64-linux-gnu-g++
CXXFLAGS = -std=c++17 -O2 -g0 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation -Wno-implicit-fallthrough --sysroot=$(SYSROOT) -mcpu=cortex-a53 -fsigned-char -DED_GLIBC_COMPAT
INC      = -Isrc -Ithird_party -I$(SYSROOT)/usr/include/SDL2 -I$(SYSROOT)/usr/include/aarch64-linux-gnu/SDL2 -D_REENTRANT
LIBS     = -L$(SYSROOT)/usr/lib/aarch64-linux-gnu -lSDL2 -lm -lpthread
LDFLAGS  = --sysroot=$(SYSROOT) -B$(SYSROOT)/usr/lib/aarch64-linux-gnu/ -static-libstdc++ -static-libgcc -Wl,--allow-shlib-undefined -Wl,--as-needed -Wl,-rpath-link,$(SYSROOT)/lib/aarch64-linux-gnu
endif

all: $(BUILD)/eternaldominion $(BUILD)/selftest
$(BUILD)/%.o: %.cpp $(wildcard src/*/*.h)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INC) -c $< -o $@
CORE_OBJ = $(CORE_SRC:%.cpp=$(BUILD)/%.o)
UI_OBJ   = $(UI_SRC:%.cpp=$(BUILD)/%.o)
$(BUILD)/eternaldominion: $(CORE_OBJ) $(UI_OBJ)
	$(CXX) $^ -o $@ $(LDFLAGS) $(LIBS)
$(BUILD)/selftest: $(CORE_OBJ) $(BUILD)/tests/selftest.o
	$(CXX) $^ -o $@ $(LDFLAGS) $(LIBS)
$(BUILD)/balance: $(CORE_OBJ) $(BUILD)/tests/balance.o
	$(CXX) $^ -o $@ $(LDFLAGS) $(LIBS)
arm64:
	$(MAKE) ARM64=1 BUILD=build-arm64 build-arm64/eternaldominion build-arm64/selftest
test: $(BUILD)/selftest
	$(BUILD)/selftest data
clean:
	rm -rf build build-arm64
.PHONY: all test clean arm64
