.PHONY: all clean

all: build/Makefile
	cmake --build build

build/Makefile:
	cmake -S . -B build

clean:
	rm -rf build/*
