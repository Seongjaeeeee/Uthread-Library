#include <stdio.h>
#include "uthread.h"

int main(void) {
    uthread_cond_t cond;

    (void)uthread_cond_init(&cond);
    printf("%d %d\n", uthread_cond_signal(&cond), uthread_cond_broadcast(&cond));
    return 0;
}
