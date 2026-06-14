// src/ipc_driver.c
#include <stdio.h>
#include <stddef.h>
#include "../include/soc_ipc.h"

static int is_initialized = 0;

void ipc_driver_init(void) {
    printf("[IPC Driver] Initializing inter-processor communication subsystem...\n");
    is_initialized = 1;
}

// 模拟底层的 DMA 描述符解析逻辑
static void process_dma_sg_list(dma_desc_t *head, uint32_t expected_total_len) {
    dma_desc_t *current = head;
    uint32_t processed_bytes = 0;

    printf("[IPC Driver] Starting DMA transfer, expecting %u bytes.\n", expected_total_len);

    // 【致命弱点】: 典型的驱动层信任危机。
    // 驱动假设所有的描述符 length 累加一定能达到 expected_total_len。
    // 如果链表中间断开 (next == NULL)，这里的 current 就会变成 NULL，随后触发 SIGSEGV。
    while (processed_bytes < expected_total_len) {
        printf("[IPC Driver]   -> Mapping DMA chunk: addr=0x%08X, len=%u\n", 
               current->buffer_addr, current->length);
               
        processed_bytes += current->length;
        current = current->next; // 如果上层漏掉了链接下一个节点，下一步循环就会崩溃
    }
    
    printf("[IPC Driver] DMA processing complete. Total bytes: %u\n", processed_bytes);
}

int ipc_send_message(ipc_msg_t *msg) {
    if (!is_initialized || !msg) {
        printf("[IPC Driver] Error: Driver not initialized or msg is null.\n");
        return -1;
    }
    
    printf("[IPC Driver] Received Message ID: 0x%04X\n", msg->msg_id);

    // 模拟将描述符下发给硬件/DMA控制器处理
    process_dma_sg_list(msg->sg_list, msg->total_payload_len);

    // 模拟硬件中断触发的回调
    if (msg->callback) {
        msg->callback(0);
    }
    return 0;
}
