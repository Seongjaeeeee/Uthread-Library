#include <stdio.h>
#include "uthread.h"

static void *worker_a(void *arg) {
    (void)arg;
    printf("A1\n");
    (void)uthread_yield();
    printf("A2\n");
    return NULL;
}

static void *worker_b(void *arg) {
    (void)arg;
    printf("B1\n");
    (void)uthread_yield();
    printf("B2\n");
    return NULL;
}

int main(void) {
    uthread_t a, b;
    (void)uthread_create(&a, NULL, worker_a, NULL);
    (void)uthread_create(&b, NULL, worker_b, NULL);
    printf("M0\n");
    (void)uthread_yield();
    printf("M1\n");
    (void)uthread_yield();
    printf("M2\n");
    return 0;
}
