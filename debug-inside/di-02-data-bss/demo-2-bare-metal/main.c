/* main.c */
int uninit_array[10000] = {1, 2, 3, 4};

int main() {
    // 此时 uninit_array 已经被前面的 boot.S 填充为 0 了
    uninit_array[0] = 42; 
    return 0;
}
