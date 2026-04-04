#include <stdio.h>
#include <stdint.h>
#include "uthread.h"

static void *worker(void *arg) {
    (void)arg;
    printf("WORKER\n");
    return (void *)(uintptr_t)42;
}

int main(void) {
    uthread_t tid;
    void *ret = NULL;
    int join_ret;

    (void)uthread_create(&tid, NULL, worker, NULL);
    join_ret = uthread_join(tid, &ret);

    printf("JOIN ret=%d value=%lu\n", join_ret, (unsigned long)(uintptr_t)ret);
    return 0;
}
