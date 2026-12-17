CC = cc
CFLAGS = -std=c17 -O2 -Wall -Wextra
SRC = src/main.c src/sim.c src/policies.c src/eval.c src/sha256.c

all: build/ava

build/ava: $(SRC) src/ava.h src/ava_adapter.h src/sha256.h
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ $(SRC) -lm

test: build/ava
	./build/ava test

evidence: build/ava
	./build/ava evidence results/ava1

clean:
	rm -rf build

.PHONY: all test evidence clean
