#!/bin/bash

# 1. 定义编译器路径 (根据你的环境设定)
CC_NEW="aarch64-linux-gnu-gcc"
CC_OLD="$HOME/toolchain/gcc-linaro-7.3.1-2018.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-gcc"

# 2. 定义源文件和禁用优化的参数
SRC="test_zero.c"
FLAG_DUMB="-fno-zero-initialized-in-bss"

# 如果没有源文件，直接退出
if [ ! -f "$SRC" ]; then
    echo "错误：找不到源文件 $SRC"
    exit 1
fi

echo "=================================================="
echo " 开始编译 4 组测试文件..."
echo "=================================================="

# 清理旧文件
rm -f *.elf

# 场景 1 & 2：使用新的默认编译器 (默认 vs 禁用优化)
$CC_NEW $SRC -o new_smart.elf
$CC_NEW $FLAG_DUMB $SRC -o new_dumb.elf

# 场景 3 & 4：使用旧的 Linaro 编译器 (默认 vs 禁用优化)
$CC_OLD $SRC -o old_smart.elf
$CC_OLD $FLAG_DUMB $SRC -o old_dumb.elf

echo "编译完成！生成文件如下："
ls -1 *.elf
echo ""

echo "=================================================="
echo " 1. 固件物理大小对比 (ls -lh)"
echo "    -> 观察哪个文件被实打实地塞入了 4MB 数据"
echo "=================================================="
ls -lh *.elf
echo ""

echo "=================================================="
echo " 2. RAM 内存分配对比 (size)"
echo "    -> 观察 4MB (约 4000000) 落在 data 还是 bss"
echo "=================================================="
aarch64-linux-gnu-size *.elf
echo ""

echo "=================================================="
echo " 3. 符号表归属深度分析 (nm)"
echo "    -> 观察 zero_array 前面的字母是 'B'(BSS) 还是 'D'(Data)"
echo "=================================================="
for elf in new_smart.elf new_dumb.elf old_smart.elf old_dumb.elf; do
    echo ">>> 解析文件: $elf <<<"
    # 只抓取 BSS 标记和我们的测试数组
    aarch64-linux-gnu-nm $elf | grep -E "bss|zero_array"
    echo "--------------------------------------------------"
done

echo "对比测试结束！"
