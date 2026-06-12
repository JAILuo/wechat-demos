#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void win(void) {
    printf("Congratulations! You have successfully exploited the vulnerability.\n");
    system("/bin/sh");
}

void vulnerable_function(char *input) {
    char buffer[64];
    strcpy(buffer, input);
}

int main(void) {
    char input[256];
    printf("Input: ");
    fflush(stdout);
    if (fgets(input, sizeof(input), stdin)) {
        // 去掉末尾的换行符（可选）
        input[strcspn(input, "\n")] = 0;
        vulnerable_function(input);
        printf("Returned safely.\n");
    } else {
        printf("No input.\n");
    }
    return 0;
}
