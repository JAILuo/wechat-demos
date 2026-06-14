#include "../include/soc_ipc.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    // 模拟底层 DSP 发来了一个恶意的、或者因为 DMA 链表断裂导致地址为 NULL 的 IPC 消息
    ipc_msg_t bad_msg = {
        .msg_id = 0x1002,
        .payload_addr = 0x0000000000000000, // 非法地址！
        .payload_len = 256
    };

    int *test = (int *)malloc(sizeof(int));

    *test = 123;
    printf("*test: %d\n", *test);
    *test = 233;
    printf("*test: %d\n", *test);
    free(test);
    // 模拟中断分发器，直接调用 handler
    handle_ipc_interrupt(&bad_msg);


    return 0;
}
