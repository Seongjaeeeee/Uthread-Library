#include <stdio.h>
#include "uthread.h"

static void *worker(void *arg) {
    (void)arg;
    printf("WORKER\n");
    return NULL;
}

int main(void) {
    uthread_t tid;
    (void)uthread_create(&tid, NULL, worker, NULL);
    printf("MAIN_ONLY\n");
    return 0;
}
