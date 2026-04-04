#include <stdio.h>
#include "uthread.h"

int main(void) {
    uthread_cond_t cond;
    uthread_mutex_t mutex;

    (void)uthread_cond_init(&cond);
    (void)uthread_mutex_init(&mutex);

    printf("%d\n", uthread_cond_wait(&cond, &mutex));
    return 0;
}
