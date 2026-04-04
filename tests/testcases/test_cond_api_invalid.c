#include <stdio.h>
#include "uthread.h"

int main(void) {
    uthread_cond_t cond;
    uthread_mutex_t mutex;

    (void)uthread_mutex_init(&mutex);

    printf("%d %d %d %d %d\n",
           uthread_cond_init(NULL),
           uthread_cond_signal(NULL),
           uthread_cond_broadcast(NULL),
           uthread_cond_wait(NULL, &mutex),
           uthread_cond_wait(&cond, NULL));
    return 0;
}
