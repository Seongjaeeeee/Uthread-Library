#include <stdio.h>
#include "uthread.h"

static void *worker(void *arg) {
    (void)arg;
    return NULL;
}

int main(void) {
    uthread_t tid;
    int r1 = uthread_create(NULL, NULL, worker, NULL);
    int r2 = uthread_create(&tid, NULL, NULL, NULL);
    printf("%d %d\n", r1, r2);
    return 0;
}
