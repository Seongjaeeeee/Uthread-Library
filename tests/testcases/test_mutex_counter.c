#include <stdio.h>
#include "uthread.h"

static uthread_mutex_t mutex;
static int counter = 0;

static void *worker1(void *arg) {
    (void)arg;

    (void)uthread_mutex_lock(&mutex);
    counter++;
    printf("T1: counter=%d\n", counter);
    (void)uthread_mutex_unlock(&mutex);

    (void)uthread_yield();

    (void)uthread_mutex_lock(&mutex);
    counter++;
    printf("T1: counter=%d\n", counter);
    (void)uthread_mutex_unlock(&mutex);

    return NULL;
}

static void *worker2(void *arg) {
    (void)arg;

    (void)uthread_mutex_lock(&mutex);
    counter++;
    printf("T2: counter=%d\n", counter);
    (void)uthread_mutex_unlock(&mutex);

    (void)uthread_yield();

    (void)uthread_mutex_lock(&mutex);
    counter++;
    printf("T2: counter=%d\n", counter);
    (void)uthread_mutex_unlock(&mutex);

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
    printf("MAIN: final=%d\n", counter);

    return 0;
}
