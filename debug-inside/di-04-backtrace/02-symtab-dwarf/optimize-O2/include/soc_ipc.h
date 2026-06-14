#ifndef SOC_IPC_H
#define SOC_IPC_H
#include <stdint.h>

// 模拟 IPC 消息结构体
typedef struct {
    uint32_t msg_id;
    uint64_t payload_addr; // 音频缓冲区的物理/虚拟地址
    uint32_t payload_len;
} ipc_msg_t;

void handle_ipc_interrupt(ipc_msg_t *msg);

#endif
