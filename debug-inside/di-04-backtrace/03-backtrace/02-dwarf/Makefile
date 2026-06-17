all: run

build:
	aarch64-linux-gnu-gcc -fomit-frame-pointer main.c -o main

run: build
	qemu-aarch64 -L /usr/aarch64-linux-gnu/ ./main


clean:
	rm main

