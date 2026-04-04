#include <stdio.h>
#include "uthread.h"

static void *worker(void *arg) {
    (void)arg;
    return NULL;
}

int main(void) {
    uthread_t tid;
    uthread_attr_t attr;

    (void)uthread_attr_init(&attr);
    (void)uthread_attr_setdetachstate(&attr, 1);
    (void)uthread_create(&tid, &attr, worker, NULL);

    printf("%d\n", uthread_join(tid, NULL));
    return 0;
}
