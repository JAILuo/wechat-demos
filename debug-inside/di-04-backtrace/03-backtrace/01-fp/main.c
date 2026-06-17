#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <dlfcn.h> // 提供 dladdr 函数进行符号解析

// 严格遵循 AArch64 (AAPCS64) 规范的 Frame Record 结构
// [FP, #0] 是上一层的 FP
// [FP, #8] 是上一层的 LR (返回地址)
struct frame_record {
    struct frame_record *prev_fp;
    void *lr;
};

// 带有层次感和符号解析的 Unwind 引擎
void unwinder() {
    // 获取当前状态机的起点 (FP)
    struct frame_record *fp = (struct frame_record *)__builtin_frame_address(0);
    int depth = 0;
    const int MAX_DEPTH = 15;

    printf("\n[System Exception] Initiating Hierarchical State Machine Unwind...\n");
    printf("==================================================================\n");

    while (fp != NULL && depth < MAX_DEPTH) {
        Dl_info info;
        const char *func_name = "<unknown_symbol>";
        void *offset = 0;

        // 核心：利用底层 API，把内存地址翻译成人类可读的函数名
        if (fp->lr != NULL && dladdr(fp->lr, &info) && info.dli_sname != NULL) {
            func_name = info.dli_sname;
            // 计算指令在函数内部的偏移量 (当前 PC - 函数起始地址)
            offset = (void *)((uintptr_t)fp->lr - (uintptr_t)info.dli_saddr);
        }

        // 渲染树状层次结构
        for (int i = 0; i < depth; i++) printf("  │  ");
        printf("\n");
        for (int i = 0; i < depth; i++) printf("  │  ");
        
        // 打印当前帧信息
        printf("  ├─> [Level %d] %s + %p\n", depth, func_name, offset);
        
        for (int i = 0; i < depth; i++) printf("  │  ");
        printf("  │   (FP: %p | LR: %p)\n", fp, fp->lr);

        // 状态机校验与回退
        struct frame_record *next_fp = fp->prev_fp;
        if (next_fp != NULL && (uintptr_t)next_fp <= (uintptr_t)fp) {
            for (int i = 0; i < depth + 1; i++) printf("  │  ");
            printf("\n");
            for (int i = 0; i < depth + 1; i++) printf("  │  ");
            printf("  [!] Stack Corruption Detected at %p. Halting.\n", fp);
            break;
        }

        // 进入上一层状态机
        fp = next_fp;
        depth++;
    }
    printf("==================================================================\n\n");
}

// 模拟深层嵌套调用链
__attribute__((noinline)) void driver_write_reg() {
    unwinder();
}

__attribute__((noinline)) void ipc_send_message() {
    driver_write_reg();
}

__attribute__((noinline)) void dsp_process_audio() {
    ipc_send_message();
}

int main() {
    dsp_process_audio();
    return 0;
}
