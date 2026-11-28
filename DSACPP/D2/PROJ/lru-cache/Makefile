CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic

SRC := $(wildcard *.cpp)
HDR := $(wildcard *.h)

lru: $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) $(SRC) -o lru

run: lru
	./lru

clean:
	rm -f lru lru.exe

.PHONY: run clean
