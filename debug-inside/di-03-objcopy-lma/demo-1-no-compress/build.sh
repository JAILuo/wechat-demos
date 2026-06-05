#!/bin/bash
set -e

# 编译目标文件（使用 -ffunction-sections 便于观察，非必须）
aarch64-linux-gnu-gcc -c -g -nostdlib -mcpu=cortex-a57 \
    -ffunction-sections -fdata-sections -fno-common main.c -o main.o

# 使用 bug 链接脚本
# aarch64-linux-gnu-ld -T bug.ld --no-gc-sections --orphan-handling=error main.o -o firmware_bug.elf
aarch64-linux-gnu-ld -T bug.ld --no-gc-sections main.o -o firmware_bug.elf
# 使用 fix 链接脚本
# aarch64-linux-gnu-ld -T fix.ld --no-gc-sections --orphan-handling=error main.o -o firmware_fix.elf
aarch64-linux-gnu-ld -T fix.ld --no-gc-sections main.o -o firmware_fix.elf

# 转换成 raw binary，并移除资源段（模拟 --remove-section）
aarch64-linux-gnu-objcopy -O binary --remove-section=.my_resource firmware_bug.elf payload_bug.bin
aarch64-linux-gnu-objcopy -O binary --only-section=.my_resource firmware_fix.elf resoure.bin
aarch64-linux-gnu-objcopy -O binary --remove-section=.my_resource firmware_fix.elf payload_fix.bin

# 显示大小
echo "=== Raw binary sizes ==="
ls -lhu payload_*.bin

# 可选：打印 ELF 的 section 布局，确认孤儿段位置
echo -e "\n=== Bug ELF section headers (sorted by LMA) ==="
aarch64-linux-gnu-objdump -h firmware_bug.elf | grep -E '^[ ]*[0-9]+'

echo -e "\n=== Fix ELF section headers ==="
aarch64-linux-gnu-objdump -h firmware_fix.elf | grep -E '^[ ]*[0-9]+'
