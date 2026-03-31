#include <stdio.h>
#include "uthread.h"

void *worker(void *arg) {
    (void)arg;
    return NULL;
}

int main(void) {
    uthread_t tid;
    int rc1 = uthread_join(-1, NULL);
    int rc2 = uthread_create(&tid, worker, NULL);
    int rc3 = uthread_join(0, NULL);
    printf("%d %d %d\n", rc1, rc2, rc3);
    return 0;
}
