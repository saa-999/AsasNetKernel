# Convenience targets — delegates to CMake
.PHONY: all build debug clean test

all: build

build:
	cmake -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build

debug:
	cmake -B build -DCMAKE_BUILD_TYPE=Debug
	cmake --build build

test:
	$(MAKE) -C tests test

clean:
	rm -rf build/
