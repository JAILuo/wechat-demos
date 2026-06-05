#include <stdint.h>

// 制造 orphan section 的元凶
__thread int my_tls_var = 0xDEADBEEF;

// 模拟资源段
#define RESOURCE_SIZE (2 * 1024 * 1024)
const uint32_t resource_data[RESOURCE_SIZE / 4] __attribute__((section(".my_resource"))) = {
    [0] = 0xAABBCCDD,
    [1] = 0xEEFF1122,
    [2] = 0x33445566,
    [3] = 0x778899AA,
};

void main_c(void) {
    // 案发现场：我们直接在 GDB 里看这个地址
    volatile uint32_t *magic = (uint32_t *)0x41080000;
    
    // 把值读进寄存器/局部变量，方便 GDB 观察
    volatile uint32_t current_val = *magic;

    // 死循环，让 GDB 有时间介入
    while (1) __asm__ volatile ("wfi");
}

// 使用顶层汇编（Top-level Assembly），彻底避开 C 编译器的函数序言
__asm__ (
    ".section .text.boot\n"
    ".global _start\n"
    "_start:\n"
    "    ldr x0, =0x40800000\n"
    "    mov sp, x0\n"
    "    b main_c\n"
);
