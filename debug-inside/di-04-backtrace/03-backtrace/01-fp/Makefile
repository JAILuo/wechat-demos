
all: build

build:
	aarch64-linux-gnu-gcc -g -rdynamic -fomit-frame-pointer main.c -o aarch64 -ldl
	#qemu-aarch64 -L /usr/aarch64-linux-gnu/ ./aarch64
	gcc -g -rdynamic -fomit-frame-pointer main.c -o x86 -ldl


clean:
	rm aarch64 x86

