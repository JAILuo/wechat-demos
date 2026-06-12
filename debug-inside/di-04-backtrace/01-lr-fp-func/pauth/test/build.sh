#!/bin/bash

# 使用交叉编译并强制开启 PAC 保护
aarch64-linux-gnu-gcc -g -O0 -mbranch-protection=pac-ret demo.c -o demo

# 查看传汇编代码，
# 你会发现传统的函数调用 Prologue（开头）和 Epilogue（结尾）发生了质变：
# 00000000004005b4 <target_func>:
#   4005b4: d503233f  paciasp            // 【核心！】在执行任何操作前，立刻用 SP 给 LR(x30) 签名！
#   4005b8: a9bf7bfd  stp  x29, x30, [sp, #-16]! // 此时压入栈中的 x30，已经是带签名的版本了
#   4005bc: 910003fd  mov  x29, sp
#   ... (中间是函数逻辑) ...
#   4005d0: a8c17bfd  ldp  x29, x30, [sp], #16   // 弹出带签名的 x30
#   4005d4: d65f0bff  retaa              // 【核心！】验证签名并返回。如果签名不对，当场触发异常！
aarch64-linux-gnu-objdump -d demo

# qemu-test
# qemu-aarch64 -L /usr/aarch64-linux-gnu -cpu max -g 1234 ./demo


# remote gdb
# gdb-multiarch ./demo
# (gdb) target remote :1234
# (gdb) b target_func
# (gdb) c
#
# (gdb) # 打印当前的 FP 寄存器指向的地址
# (gdb) p/x $x29
# $1 = 0x40007ffc60
# 
# (gdb) # 根据 AAPCS，[FP + 8] 存放的是上一层的返回地址 LR。我们用 x/xg 看一下里面的值：
# (gdb) x/xg $x29 + 8
# 0x40007ffc68:   0x002e0000004005fc  <-- 注意高位的 002e！这就是签名！
# 
# (gdb) # 我们再来看看编译器眼里的真实返回地址应该是多少：
# (gdb) info symbol 0x00000000004005fc
# main + 28 in section .text


