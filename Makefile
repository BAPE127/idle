# Eternal Dominion build. Native:  make        Cross (aarch64 / PortMaster):  make arm64
CXX      ?= g++
BUILD    ?= build
CXXFLAGS ?= -std=c++17 -O2 -g0 -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation -Wno-implicit-fallthrough
SDLCFG   ?= sdl2-config
CORE_SRC  = $(wildcard src/core/*.cpp) $(wildcard src/data/*.cpp) $(wildcard src/game/*.cpp)
UI_SRC    = $(wildcard src/ui/*.cpp) src/main.cpp
INC       = -Isrc -Ithird_party $(shell $(SDLCFG) --cflags)
LIBS      = $(shell $(SDLCFG) --libs) -lm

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
test: $(BUILD)/selftest
	$(BUILD)/selftest data
clean:
	rm -rf build build-arm64
.PHONY: all test clean
