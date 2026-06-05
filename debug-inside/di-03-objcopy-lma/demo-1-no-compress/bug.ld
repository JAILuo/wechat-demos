/* bug.ld - 不处理 .tdata，使其成为孤儿段 */
OUTPUT_FORMAT("elf64-littleaarch64")
ENTRY(_start)

SECTIONS
{
    /* 代码段放在 0x40800000 */
	. = 0x40080000;
    .text : {
        *(.text.boot)
        *(.text*)
    }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(.bss*) }

    /* 资源段放在 0x41080000，地址洞 */
    . = 0x41080000;
    .my_resource : { *(.my_resource) }

    /* 注意：这里故意不写 .tdata / .tbss，它们会成为孤儿段，
       被 ld 自动放到所有已知段之后（即 .my_resource 之后） */
}
