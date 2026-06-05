#include <stdio.h>

// 定义相同大小的数组，但给它初始化（即使只初始化前面几个，剩下的编译器通常也会将整个数组塞入 .data 或引发文件变大）
int global_array[1000000] = {1, 2, 3}; 

int main() {
    printf("Hello ARMv8 (DATA)! Array[0] = %d\n", global_array[0]);
    return 0;
}
