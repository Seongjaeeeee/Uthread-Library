#include <stdio.h>
#include "uthread.h"

static uthread_mutex_t mutex;

static void *worker1(void *arg) {
    int r;
    (void)arg;
    r = uthread_mutex_lock(&mutex);
    printf("T1: lock ret=%d\n", r);
    (void)uthread_yield();
    r = uthread_mutex_unlock(&mutex);
    printf("T1: unlock ret=%d\n", r);
    return NULL;
}

static void *worker2(void *arg) {
    int r;
    (void)arg;
    r = uthread_mutex_unlock(&mutex);
    printf("T2: unlock ret=%d\n", r);
    return NULL;
}

int main(void) {
    uthread_t t1, t2;

    (void)uthread_mutex_init(&mutex);
    (void)uthread_create(&t1, NULL, worker1, NULL);
    (void)uthread_create(&t2, NULL, worker2, NULL);

    printf("MAIN: start\n");
    (void)uthread_yield();
    printf("MAIN: after yield\n");
    (void)uthread_yield();
    printf("MAIN: done\n");
    return 0;
}
