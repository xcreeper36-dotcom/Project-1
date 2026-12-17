CXX ?= g++
CXXFLAGS ?= -std=c++20 -Wall -Wextra -Wpedantic -Werror -O2
SOURCES := $(wildcard src/*.cpp)
HEADERS := $(wildcard src/*.hpp)
.PHONY: all test clean
all: build/shell
build/shell: $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@ $(LDLIBS)
build/check: tests/check.cpp tests/TestSupport.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) tests/check.cpp  -o $@ $(LDLIBS)
test: all build/check
	./build/check
clean:
	rm -rf build
