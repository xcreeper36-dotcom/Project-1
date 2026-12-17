CXX ?= g++
LDLIBS += -lz
CXXFLAGS ?= -std=c++20 -Wall -Wextra -Wpedantic -Werror -O2
SOURCES := $(wildcard src/*.cpp)
HEADERS := $(wildcard src/*.hpp)
.PHONY: all test clean fixtures
all: build/shell fixtures
build/shell: $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@ $(LDLIBS)
build/check: tests/check.cpp tests/TestSupport.hpp scripts/FixtureZip.cpp scripts/FixtureZip.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) tests/check.cpp scripts/FixtureZip.cpp -o $@ $(LDLIBS)
test: all build/check
	./build/check
clean:
	rm -rf build

build/make_fixtures: scripts/make_fixtures.cpp scripts/FixtureZip.cpp scripts/FixtureZip.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) scripts/make_fixtures.cpp scripts/FixtureZip.cpp -o $@ $(LDLIBS)
fixtures: build/make_fixtures
	./build/make_fixtures
