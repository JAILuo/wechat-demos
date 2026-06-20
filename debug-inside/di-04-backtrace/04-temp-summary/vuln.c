#include <stdio.h>

void fake_lib_crash() {
    printf("[+] 进入底层库，即将发生寄存器损坏...\n");
    
    // 模拟一个极其隐蔽的野指针漏洞或上下文损坏。
    // 我们直接用内联汇编破坏当前的 Frame Pointer (x29) 和 Link Register (x30)。
    // 注意：这不会破坏栈上的"内存"，它只是破坏了当前的"寻址路标"。
    __asm__ volatile (
        "mov x29, #0xdead0000\n"  // 破坏栈帧指针 FP，让 GDB 迷路
        "mov x30, #0xbeef0000\n"  // 破坏返回地址 LR
        "ret\n"                   // 强制跳转到 0xbeef0000 触发段错误
    );
}

void do_work() {
    printf("[+] do_work 执行中...\n");
    fake_lib_crash();
}

void handle_request() {
    printf("[+] handle_request 执行中...\n");
    do_work();
}

int main() {
    printf("=== AArch64 真实栈损坏恢复实验 ===\n");
    handle_request();
    return 0;
}
