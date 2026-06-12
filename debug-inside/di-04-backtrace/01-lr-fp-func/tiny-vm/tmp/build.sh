#!/bin/bash
echo "编译 ARM64 栈帧演示程序..."

# 编译汇编和 C 文件，链接成可执行文件
aarch64-linux-gnu-gcc -O0 -g -fno-omit-frame-pointer \
    -o stack_demo stack_demo.c depth_functions.s stack_walker.c

echo "编译完成！"
echo "如需在 x86 机器上使用 QEMU 运行："
echo "  qemu-aarch64-static ./stack_demo"
echo "如需使用 GDB 调试："
echo "  gdb-multiarch ./stack_demo"
