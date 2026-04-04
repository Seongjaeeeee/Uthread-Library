#include <stdio.h>
#include "uthread.h"

static uthread_mutex_t mutex;

static void *worker1(void *arg) {
    (void)arg;
    printf("T1: before lock\n");
    (void)uthread_mutex_lock(&mutex);
    printf("T1: acquired\n");
    (void)uthread_yield();
    printf("T1: still holding\n");
    (void)uthread_mutex_unlock(&mutex);
    printf("T1: unlocked\n");
    return NULL;
}

static void *worker2(void *arg) {
    (void)arg;
    printf("T2: before lock\n");
    (void)uthread_mutex_lock(&mutex);
    printf("T2: acquired\n");
    (void)uthread_mutex_unlock(&mutex);
    printf("T2: unlocked\n");
    return NULL;
}

int main(void) {
    uthread_t t1, t2;

    (void)uthread_mutex_init(&mutex);
    (void)uthread_create(&t1, NULL, worker1, NULL);
    (void)uthread_create(&t2, NULL, worker2, NULL);

    printf("MAIN: start\n");
    (void)uthread_yield();
    printf("MAIN: after first yield\n");
    (void)uthread_yield();

    (void)uthread_join(t1, NULL);
    (void)uthread_join(t2, NULL);
    printf("MAIN: done\n"); 

    return 0;
}
