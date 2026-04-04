#include <stdio.h>
#include "uthread.h"

static void *worker(void *arg) {
    (void)arg;
    printf("W\n");
    return NULL;
}

int main(void) {
    uthread_t tid;
    int join_ret;

    (void)uthread_create(&tid, NULL, worker, NULL);
    join_ret = uthread_join(tid, NULL);

    printf("JOIN ret=%d\n", join_ret);
    return 0;
}
