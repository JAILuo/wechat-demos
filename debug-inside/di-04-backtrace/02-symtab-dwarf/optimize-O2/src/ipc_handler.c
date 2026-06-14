#include "../include/soc_ipc.h"
#include <stdio.h>

// 【注意】使用 inline，且在 -O2 下它必然被内联展开
static inline __attribute__((always_inline)) void process_audio_features(uint64_t buf_addr, uint32_t len) {
    uint8_t *buf = (uint8_t *)buf_addr;
    
    // 制造一个容易被优化掉的局部变量
    uint32_t checksum = 0;
    
    for (uint32_t i = 0; i < len; i++) {
        checksum += i; // 这里的 i 和 checksum 极大概率只会活在寄存器里
    }

    // 【Bug】强行写入数据。如果 buf_addr 是非法的，这里直接触发 SIGSEGV
    buf[0] = (uint8_t)checksum; 
}

void handle_ipc_interrupt(ipc_msg_t *msg) {
    // 提取局部变量，观察 -O2 下它们是否还能在栈上找到
    uint32_t current_id = msg->msg_id;
    uint64_t current_addr = msg->payload_addr;

    if (current_id == 0x1002) { // 假设 0x1002 是音频特征处理请求
        process_audio_features(current_addr, msg->payload_len);
    }
}
