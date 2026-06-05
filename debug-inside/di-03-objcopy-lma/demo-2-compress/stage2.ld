OUTPUT_FORMAT("elf64-littleaarch64")
ENTRY(stage2_main)
SECTIONS
{
    /* Stage 2 解压后的运行地址 */
    . = 0x40800000;
    .text : { *(.text*) }
    .data : { *(.data*) }
    .bss : { *(.bss*) }

    /* 地址空洞跨越到 0x41000000 */
    . = 0x41000000;
    .my_resource : { *(.my_resource) }
    
    /* 故意不写 .tdata，它会成为孤儿段被排在 .my_resource 之后 (大概 0x4100xxxx 的高位) */
}
