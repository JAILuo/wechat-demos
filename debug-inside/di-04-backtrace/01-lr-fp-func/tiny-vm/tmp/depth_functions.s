    .section .text
    .global depth0
    .global depth1
    .global depth2

    // 用于打印地址和栈帧信息的辅助函数声明
    .extern dump_stack_frame

/**
 * 手动构建标准的 Frame Record 栈帧
 * 每个 depth 函数都遵循 AAPCS64 的 Prologue/Epilogue 规范：
 * 1. 将调用者的 FP(x29) 和 LR(x30) 保存到栈上
 * 2. 更新 FP 指向当前栈帧的基址
 * 3. 分配局部变量空间（如果需要）
 * 4. 函数返回前恢复 FP/LR 并 ret
 */
depth0:
    // Prologue: 标准的 Frame Record 建立
    sub     sp, sp, #32        // 分配 32 字节栈帧
    stp     x29, x30, [sp, #0] // 在栈顶保存调用者的 FP 和 LR
    mov     x29, sp            // 更新 FP 指向当前栈帧基址

    // 打印当前栈帧信息
    mov     x0, x29            // 参数1: 当前 FP
    mov     x1, #0             // 参数2: 层级标识 0
    bl      dump_stack_frame

    // 保存 LR 到栈上更高位置，演示栈帧内可以存储其他数据
    str     x30, [sp, #16]

    // 函数体：什么都不做，只是让栈帧在内存中留下痕迹
    nop

    // Epilogue: 恢复调用者的栈帧
    ldp     x29, x30, [sp, #0] // 恢复调用者的 FP 和 LR
    add     sp, sp, #32        // 回收栈空间
    ret

depth1:
    sub     sp, sp, #32
    stp     x29, x30, [sp, #0]
    mov     x29, sp

    mov     x0, x29
    mov     x1, #1
    bl      dump_stack_frame

    str     x30, [sp, #16]

    nop

    ldp     x29, x30, [sp, #0]
    add     sp, sp, #32
    ret

depth2:
    sub     sp, sp, #32
    stp     x29, x30, [sp, #0]
    mov     x29, sp

    mov     x0, x29
    mov     x1, #2
    bl      dump_stack_frame

    str     x30, [sp, #16]

    nop

    ldp     x29, x30, [sp, #0]
    add     sp, sp, #32
    ret
