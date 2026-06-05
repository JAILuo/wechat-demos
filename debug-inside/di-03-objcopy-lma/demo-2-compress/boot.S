.section .text.boot
    .global _start
_start:
    // 设置 Bootloader 栈顶在 0x40070000 (安全区)
    ldr x0, =0x40070000
    mov sp, x0
    b boot_main

    // 【核心科技】：像俄罗斯套娃一样把压缩包塞进代码里
    .section .rodata.payload
    .global payload_comp_start
    .global payload_comp_end
payload_comp_start:
    .incbin "stage2_compressed.bin"  // 汇编级内嵌！
payload_comp_end:
