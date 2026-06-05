/* boot.S */
.global _start
.section .text

_start:
    /* 1. 加载链接脚本中定义的元数据（起止地址）到寄存器 */
    ldr x0, =__bss_start  /* x0 = BSS 起始地址 */
    ldr x1, =__bss_end    /* x1 = BSS 结束地址 */
    mov x2, #0            /* x2 = 准备写入的 0 值 */

    /* 2. 核心逻辑：循环清零 RAM */
clear_bss:
    cmp x0, x1            /* 检查：当前地址 >= 结束地址了吗？ */
    b.ge run_main         /* 如果是，说明清完了，跳出循环 */
    
    str x2, [x0], #8      /* 不是，则将 x2(0) 存入 x0 指向的内存，然后 x0 往后移 8 字节 */
    b clear_bss           /* 跳转回去继续循环 */

run_main:
    /* （实际这里还需要设置栈指针 SP，为了演示简洁省去） */
    bl main               /* 跳转到 C 语言的 main 函数 */

hang:
    b hang                /* 兜底：如果 main 函数返回了，就在这里死循环 */
