# CS F214 - Assignment 1, Part A
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -DBUILD_FLAGS='"$(CXXFLAGS)"'

SRC := $(wildcard src/*.cpp)
HDR := $(wildcard src/*.hpp)
OBJ := $(SRC:src/%.cpp=build/%.o)
BIN := logic_tool

BENCH_FILES := $(sort $(wildcard data/*.cnf))

ifeq ($(OS),Windows_NT)
    MKDIR_BUILD = if not exist build mkdir build
    RM_CLEAN    = if exist build rmdir /s /q build & if exist $(BIN).exe del /f /q $(BIN).exe & if exist $(BIN) del /f /q $(BIN)
    RUN_PREFIX  =
else
    MKDIR_BUILD = mkdir -p build
    RM_CLEAN    = rm -rf build $(BIN) $(BIN).exe
    RUN_PREFIX  = ./
endif

.PHONY: all run test bench docs clean
all: $(BIN)

$(BIN): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

build/%.o: src/%.cpp $(HDR) | build
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

build:
	$(MKDIR_BUILD)

run: $(BIN)
	$(RUN_PREFIX)$(BIN) -f "(~(p * q) > (r + ~p))"
	$(RUN_PREFIX)$(BIN) -c data/tiny.cnf --shape chain

test: $(BIN)
	$(RUN_PREFIX)$(BIN) --selftest

bench: $(BIN)
	$(RUN_PREFIX)$(BIN) --bench $(BENCH_FILES) --out docs/assets/results_data.js

docs:
	doxygen Doxyfile

clean:
	$(RM_CLEAN)
