# MiniCPU-8
#
#   make            build ./minicpu
#   make run        run all three programs (full trace)
#   make test       build and run the automated tests
#   make traces     save the traces to output/
#   make check-c    build add.c and factorial.c with the normal compiler to compare
#   make zip        create the submission zip
#   make clean      remove build files

CC     ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -O2

SRC  = src/isa.c src/machine.c src/programs.c src/display.c src/main.c
LIB  = src/isa.c src/machine.c src/programs.c
HDR  = src/isa.h src/machine.h src/programs.h src/display.h

.PHONY: all run test traces check-c zip clean

all: minicpu

minicpu: $(SRC) $(HDR)
	$(CC) $(CFLAGS) $(SRC) -o minicpu

run: minicpu
	./minicpu

build/test_cpu: tests/test_cpu.c $(LIB) $(HDR)
	@mkdir -p build
	$(CC) $(CFLAGS) tests/test_cpu.c $(LIB) -o build/test_cpu

test: build/test_cpu
	./build/test_cpu

traces: minicpu
	@mkdir -p output
	./minicpu add > output/add_trace.txt
	./minicpu mul > output/multiply_trace.txt
	./minicpu fact > output/factorial_trace.txt
	./minicpu layout > output/factorial_layout.txt
	./minicpu     > output/full_run.txt
	@echo "traces written to output/"

check-c:
	@mkdir -p build
	$(CC) $(CFLAGS) programs/add.c -o build/add && ./build/add
	$(CC) $(CFLAGS) programs/factorial.c -o build/factorial && ./build/factorial

# everything goes inside a MiniCPU-8/ folder in the zip
zip: traces
	rm -rf build/MiniCPU-8 MiniCPU-8.zip
	mkdir -p build/MiniCPU-8/docs
	cp -R README.md Makefile src tests programs output build/MiniCPU-8/
	cp docs/*.pdf build/MiniCPU-8/docs/
	cd build && zip -qr ../MiniCPU-8.zip MiniCPU-8
	@echo "created MiniCPU-8.zip"

clean:
	rm -rf build minicpu MiniCPU-8.zip
