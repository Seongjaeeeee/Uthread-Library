#include <stdio.h>
#include "uthread.h"

int main(void) {
    int r;
    printf("Y0\n");
    r = uthread_yield();
    printf("Y1 ret=%d\n", r);
    return 0;
}
