#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define RESET   "\033[0m"

extern void depth0(void);
extern void depth1(void);
extern void depth2(void);

void level0(void) {
    printf(GREEN "[level0] call depth0()\n" RESET);
    depth0();
    printf(GREEN "[level0] back from depth0()\n" RESET);
}

void level1(void) {
    printf(YELLOW "[level1] call depth1()\n" RESET);
    depth0();
    depth1();
    printf(YELLOW "[level1] back from depth1()\n" RESET);
}

void level2(void) {
    printf(RED "[level2] call depth2()\n" RESET);
    depth2();
    printf(RED "[level2] back from depth2()\n" RESET);
}

int main() {
    printf("========== Stack Frame Walk Demo ==========\n");
    level0();
    level1();
    level2();
    return 0;
}
