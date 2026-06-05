# 默认目标
all: baremetal.elf

# 链接生成 baremetal.elf
#aarch64-linux-gnu-gcc -fno-common -nostdlib -T link.ld boot.S main.c -o baremetal.elf
baremetal.elf:
	aarch64-linux-gnu-gcc -nostdlib -T link.ld -g boot.S main.c -o baremetal.elf

clean:
	rm -f baremetal.elf
