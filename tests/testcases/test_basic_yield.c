#include <stdio.h>
#include "uthread.h"

static void *worker(void *arg) {
    (void)arg;
    printf("W1\n");
    return NULL;
}

int main(void) {
    uthread_t tid;
    (void)uthread_create(&tid, NULL, worker, NULL);
    printf("M0\n");
    (void)uthread_yield();
    printf("M1\n");
    return 0;
}
