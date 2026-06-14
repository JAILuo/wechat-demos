// src/audio_dsp.c
#include <stdio.h>
#include <stdlib.h>
#include "../include/soc_ipc.h"

// 模拟中断回调
static void audio_transfer_done(int status) {
    printf("[Audio DSP] Transfer completed with status: %d\n", status);
}

// 模拟音频特征数据准备与下发
void audio_dsp_process_features(void) {
    printf("[Audio DSP] Preparing audio feature data for DSP...\n");

    // 构造两个 DMA 描述符，准备将两段不连续的内存传给 DSP
    dma_desc_t desc1 = { .buffer_addr = 0x40001000, .length = 2048, .next = NULL };
    dma_desc_t desc2 = { .buffer_addr = 0x40002000, .length = 2048, .next = NULL };

    // 【业务层 Bug】: 本应该将 desc1 的 next 指向 desc2，组成一个完整的链表
    // 但是开发人员忘了写这行代码：
    // desc1.next = &desc2; 

    // 构造 IPC 消息
    ipc_msg_t msg = {
        .msg_id = 0x1001,
        .total_payload_len = 4096, // 期望传输总长 4KB
        .sg_list = &desc1,         // 实际只挂载了 2KB 的描述符
        .callback = audio_transfer_done
    };

    // 发送给底软
    ipc_send_message(&msg);
}
