#include <stdint.h>

extern uint8_t payload_comp_start[];
extern uint8_t payload_comp_end[];

void boot_main(void) {
    uint8_t *src = payload_comp_start;
    // Stage 2 约定的运行基址
    uint8_t *dst = (uint8_t *)0x40800000; 

    // 微型解压引擎 (等效模拟 LZ4)
    while (src < payload_comp_end) {
        uint8_t ctrl = *src++;
        if (ctrl == 0x00) {
            // 收到指令：填零。这正是覆盖内存的“推土机”！
            uint8_t count = *src++;
            for (int i = 0; i < count; i++) {
                *dst++ = 0x00;
            }
        } else {
            // 收到指令：拷贝有效数据
            for (int i = 0; i < ctrl; i++) {
                *dst++ = *src++;
            }
        }
    }

    // 解压完成，跳转到 Stage 2 执行！
    void (*jump_to_stage2)(void) = (void *)0x40800000;
    jump_to_stage2();
}
