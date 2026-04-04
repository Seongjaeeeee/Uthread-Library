#include <stdio.h>
#include <stdint.h>
#include "uthread.h"

static uthread_t target_tid;

static void *target_worker(void *arg) {
    (void)arg;
    printf("T1\n");
    (void)uthread_yield();
    printf("T2\n");
    return (void *)(uintptr_t)7;
}

static void *joiner_worker(void *arg) {
    (void)arg;
    void *ret = NULL;
    int r = uthread_join(target_tid, &ret);
    printf("J1 ret=%d val=%lu\n", r, (unsigned long)(uintptr_t)ret);
    return NULL;
}

int main(void) {
    uthread_t joiner_tid;

    (void)uthread_create(&target_tid, NULL, target_worker, NULL);
    (void)uthread_create(&joiner_tid, NULL, joiner_worker, NULL);

    (void)uthread_yield();
    printf("MAIN join=%d\n", uthread_join(target_tid, NULL));
    (void)uthread_yield();
    (void)uthread_yield();

    return 0;
}
