/* fix.ld - 显式收容 .tdata / .tbss 并放在资源段之前 */
OUTPUT_FORMAT("elf64-littleaarch64")
ENTRY(_start)

SECTIONS
{
	. = 0x40080000;
    .text : {
        *(.text.boot)
        *(.text*)
    }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(.bss*) }

    /* 显式放置 TLS 段，在资源段之前 */
    . = ALIGN(32);
    .tdata : { *(.tdata .tdata.*) }
    .tbss (NOLOAD) : { *(.tbss .tbss.*) }

    /* 资源段仍放在 0x41000000，但 raw binary 最大 LMA 已经是 .tdata 末尾，
       所以地址洞不会被包含 */
    . = 0x41000000;
    .my_resource : { *(.my_resource) }
}
