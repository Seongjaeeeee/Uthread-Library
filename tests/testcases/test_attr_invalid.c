#include <stdio.h>
#include "uthread.h"

int main(void) {
    uthread_attr_t attr;
    int r1 = uthread_attr_init(NULL);
    int r2 = uthread_attr_setdetachstate(NULL, 0);
    int r3 = uthread_attr_setdetachstate(&attr, 2);
    int r4 = uthread_attr_setstacksize(NULL, 65536);
    int r5 = uthread_attr_setstacksize(&attr, 1024);
    printf("%d %d %d %d %d\n", r1, r2, r3, r4, r5);
    return 0;
}
