// include/soc_ipc.h
#ifndef SOC_IPC_H
#define SOC_IPC_H

#include <stdint.h>

// 模拟硬件 DMA Scatter-Gather 描述符
typedef struct dma_desc {
    uint32_t buffer_addr;       // 物理地址
    uint32_t length;            // 传输长度
    struct dma_desc *next;      // 指向下一个描述符的指针
} dma_desc_t;

// 模拟跨核 IPC 消息结构体
typedef struct {
    uint32_t msg_id;            // 消息 ID
    uint32_t total_payload_len; // 期望传输的总长度
    dma_desc_t *sg_list;        // SG 链表头指针
    void (*callback)(int status); // 传输完成后的中断回调
} ipc_msg_t;

// 驱动接口暴露
void ipc_driver_init(void);
int ipc_send_message(ipc_msg_t *msg);

#endif // SOC_IPC_H
