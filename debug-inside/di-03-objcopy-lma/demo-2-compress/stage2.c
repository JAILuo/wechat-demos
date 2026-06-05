#include <stdint.h>

// 万恶之源：孤儿段
__thread int my_tls_var = 0xDEADBEEF;

// 模拟资源段（编译后会被 objcopy 抽离，由 QEMU 单独加载）
const uint32_t resource_data[4] __attribute__((section(".my_resource"))) = {
    0xAABBCCDD, 0xEEFF1122, 0x33445566, 0x778899AA
};

void stage2_main(void) {
    // 案发现场：资源段被映射在这个地址
    volatile uint32_t *magic = (uint32_t *)0x41000000;
    
    volatile uint32_t current_val = *magic;
    
    while (1) __asm__ volatile ("wfi");
}
