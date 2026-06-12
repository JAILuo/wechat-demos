#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define RESET   "\033[0m"

// 栈帧结构体定义，对应 Frame Record 在内存中的布局
struct stack_frame {
    struct stack_frame *fp;   // 上一个栈帧的 Frame Pointer (X29)
    uint64_t lr;              // 返回地址 (X30)
    // 栈帧中还可以有局部变量等其他内容，但 Frame Record 只保证这两项是连续的
};

__attribute__((noinline)) 
void dump_stack_frame(uint64_t fp_addr, int depth) {
    struct stack_frame *frame = (struct stack_frame *)fp_addr;
    printf(BLUE "[depth%d] Current FP: 0x%016" PRIx64 RESET "\n", depth, fp_addr);
    printf("        → Previous FP: 0x%016" PRIx64 "\n", (uint64_t)frame->fp);
    printf("        → Return Address (LR): 0x%016" PRIx64 "\n", frame->lr);
    
    // 如果上一级 FP 有效，打印调用链关系
    if (frame->fp && (uint64_t)frame->fp > fp_addr) {
        printf("        └─ 调用链中存在上一级帧\n");
    }
    printf("\n");
}

// 手动遍历栈帧链表
void walk_stack_manually(uint64_t start_fp) {
    struct stack_frame *current = (struct stack_frame *)start_fp;
    int frame_count = 0;
    
    printf(YELLOW "\n========== Manual Stack Frame Walk ==========\n" RESET);
    
    while (current && frame_count < 10) {  // 限制最大深度防止无限循环
        printf("[Frame %d] FP: 0x%016" PRIx64 " → Previous FP: 0x%016" PRIx64 
               ", LR: 0x%016" PRIx64 "\n",
               frame_count, (uint64_t)current, (uint64_t)current->fp, current->lr);
        
        // 向前遍历：当前 FP 指向的内存中包含上一个 FP 的地址
        // 这正是链表的 Next 指针
        if ((uint64_t)current->fp <= (uint64_t)current) {
            // 安全检查：FP 应该递减，如果递增或不变说明链条已损坏或到底
            break;
        }
        current = current->fp;
        frame_count++;
    }
    printf("================================================\n\n");
}
