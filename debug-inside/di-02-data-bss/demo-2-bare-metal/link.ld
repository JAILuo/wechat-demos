/* link.ld */
ENTRY(_start)

SECTIONS {
    /* 假设我们的 RAM 从地址 0x40000000 开始 */
    . = 0x40000000;

    .text : { *(.text) }   /* 代码段 */
    .data : { *(.data) }   /* 已初始化数据段 */

    /* BSS 段处理 */
    .bss : {
        . = ALIGN(8);      /* ARMv8 要求 8 字节对齐 */
        __bss_start = .;   /* 记录此时的当前地址，作为起始地址 */
        
        /* 存放所有的 bss 数据, COMMON 块 */
        *(.bss)
        *(.bss.*)
        *(COMMON)
        
        . = ALIGN(8);
        __bss_end = .;     /* 记录存放完之后的地址，作为结束地址 */
    }
}
