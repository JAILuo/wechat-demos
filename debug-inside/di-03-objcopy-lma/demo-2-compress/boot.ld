OUTPUT_FORMAT("elf64-littleaarch64")
ENTRY(_start)
SECTIONS
{
    /* QEMU 启动 Bootloader 的地址 */
    . = 0x40080000;
    .text : {
        *(.text.boot)
        *(.text*)
    }
    .rodata : {
        *(.rodata*)
        *(.rodata.payload) /* 内嵌的压缩包在这里 */
    }
    .data : { *(.data*) }
    .bss : { *(.bss*) }
}
