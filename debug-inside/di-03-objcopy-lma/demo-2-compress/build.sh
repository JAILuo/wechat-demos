#!/bin/bash
set -e

echo ">>> 1. 编译 Stage 2 (业务代码) ..."
aarch64-linux-gnu-gcc -c -g -nostdlib -mcpu=cortex-a57 stage2.c -o stage2.o
aarch64-linux-gnu-ld -T stage2.ld stage2.o -o stage2.elf

echo ">>> 2. 抽离 Resource 给 QEMU 用，并生成带有幽灵空洞的 Bin ..."
aarch64-linux-gnu-objcopy -O binary --only-section=.my_resource stage2.elf resource.bin
aarch64-linux-gnu-objcopy -O binary --remove-section=.my_resource stage2.elf stage2.bin

ls -lh stage2.bin # 你会在这里看到一个 8MB+ 的巨型文件！

echo ">>> 3. 压缩 Stage 2 (模拟 LZ4 极限压缩 0x00) ..."
python3 compress.py stage2.bin stage2_compressed.bin
ls -lh stage2_compressed.bin # 奇迹出现：8MB 变成了几百个字节！

echo ">>> 4. 编译 Stage 1 (Bootloader，内嵌压缩包) ..."
aarch64-linux-gnu-gcc -c -g -nostdlib -mcpu=cortex-a57 boot.S -o boot.o
aarch64-linux-gnu-gcc -c -g -nostdlib -mcpu=cortex-a57 bootloader.c -o bootloader.o
aarch64-linux-gnu-ld -T boot.ld boot.o bootloader.o -o bootloader.elf

echo ">>> 构建完成！准备启动 QEMU..."
