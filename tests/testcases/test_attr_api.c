#include <stdio.h>
#include "uthread.h"

int main(void) {
    uthread_attr_t attr;
    int r1 = uthread_attr_init(&attr);
    int r2 = uthread_attr_setdetachstate(&attr, 1);
    int r3 = uthread_attr_setdetachstate(&attr, 0);
    int r4 = uthread_attr_setstacksize(&attr, 65536);
    printf("%d %d %d %d\n", r1, r2, r3, r4);
    return 0;
}
