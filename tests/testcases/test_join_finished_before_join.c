#include <stdio.h>
#include <stdint.h>
#include "uthread.h"

static void *worker(void *arg) {
    (void)arg;
    printf("W\n");
    return (void *)(uintptr_t)9;
}

int main(void) {
    uthread_t tid;
    void *ret = NULL;
    int r;

    (void)uthread_create(&tid, NULL, worker, NULL);
    (void)uthread_yield();
    r = uthread_join(tid, &ret);

    printf("ret=%d val=%lu\n", r, (unsigned long)(uintptr_t)ret);
    return 0;
}
