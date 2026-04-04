#include <stdio.h>
#include "uthread.h"

static uthread_mutex_t mutex;

static void *worker(void *arg) {
    int r1, r2, r3;
    (void)arg;

    r1 = uthread_mutex_lock(&mutex);
    r2 = uthread_mutex_lock(&mutex);
    r3 = uthread_mutex_unlock(&mutex);

    printf("T1: first lock ret=%d\n", r1);
    printf("T1: second lock ret=%d\n", r2);
    printf("T1: unlock ret=%d\n", r3);
    return NULL;
}

int main(void) {
    uthread_t tid;

    (void)uthread_mutex_init(&mutex);
    (void)uthread_create(&tid, NULL, worker, NULL);

    printf("MAIN: start\n");
    (void)uthread_yield();
    printf("MAIN: after yield\n");
    printf("MAIN: done\n");
    return 0;
}
