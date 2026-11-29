CC = gcc
STD = -std=c11 -D_DEFAULT_SOURCE
CFLAGS = -pthread
WFLAGS = -Wall -Wextra -Wpedantic -Werror \
	-Wno-missing-field-initializers \
	-Wno-unused-parameter \
	-Wno-unused-function

all: build run

build: src/*.c src/*.h
	$(CC) $(STD) $(CFLAGS) $(WFLAGS) src/*.c -isystem include -o build/mp

run: build
	./build/mp

clean:
	rm -f build/mp

.PHONY: all build run clean
