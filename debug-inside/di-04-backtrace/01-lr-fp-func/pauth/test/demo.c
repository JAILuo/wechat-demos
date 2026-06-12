#include <stdio.h>

void __attribute__((noinline)) target_func() {
    printf("Inside target function. Let's check the stack!\n");
}

int main() {
    target_func();
    return 0;
}
