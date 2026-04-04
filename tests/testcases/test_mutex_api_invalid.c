#include <stdio.h>
#include "uthread.h"

int main(void) {
    int r1 = uthread_mutex_init(NULL);
    int r2 = uthread_mutex_lock(NULL);
    int r3 = uthread_mutex_unlock(NULL);
    printf("%d %d %d\n", r1, r2, r3);
    return 0;
}
