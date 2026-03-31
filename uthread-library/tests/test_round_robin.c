#include <stdio.h>
#include "uthread.h"

void *worker1(void *arg) {
    (void)arg;
    printf("A1\n");
    uthread_yield();
    printf("B1\n");
    return NULL;
}

void *worker2(void *arg) {
    (void)arg;
    printf("A2\n");
    uthread_yield();
    printf("B2\n");
    return NULL;
}

int main(void) {
    uthread_t t1, t2;
    if (uthread_create(&t1, worker1, NULL) != 0) return 1;
    if (uthread_create(&t2, worker2, NULL) != 0) return 1;

    printf("M0\n");
    uthread_yield();
    printf("M1\n");
    uthread_yield();
    printf("M2\n");
    return 0;
}
