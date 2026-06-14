// src/main.c
#include <stdio.h>
#include "../include/soc_ipc.h"

extern void audio_dsp_process_features(void);

int main() {
    printf("[System] Booting SoC Subsystems...\n");
    
    // 初始化系统
    ipc_driver_init();

    // 触发业务逻辑
    printf("[System] Dispatching Audio tasks...\n");
    audio_dsp_process_features();

    printf("[System] Shutdown gracefully.\n");
    return 0;
}
