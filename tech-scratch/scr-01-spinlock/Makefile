# Usage:
# make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-

# 内核源码目录: TODO 自己的内核源码目录
KERNEL_DIR ?= ~/

# 模块目标
obj-m += crash_test.o

# 可选：增加编译警告
ccflags-y := -Wall -Werror

all:
	$(MAKE) -C $(KERNEL_DIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KERNEL_DIR) M=$(PWD) clean
