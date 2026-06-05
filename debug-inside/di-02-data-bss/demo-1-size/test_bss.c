#include <stdio.h>

// 定义一个包含 100 万个整数的未初始化数组 (约 4MB 大小)
int global_array[1000000]; 

int main() {
    // 打印其中一个值，证明程序能跑。未初始化默认应为 0
    printf("Hello ARMv8 (BSS)! Array[0] = %d\n", global_array[0]);
    return 0;
}
