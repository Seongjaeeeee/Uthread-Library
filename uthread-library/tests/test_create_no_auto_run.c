#include <stdio.h>
#include "uthread.h"

void *worker(void *arg) {
    (void)arg;
    printf("WORKER_SHOULD_NOT_RUN\n");
    return NULL;
}

int main(void) {
    uthread_t tid;
    int rc = uthread_create(&tid, worker, NULL);
    if (rc != 0) {
        printf("CREATE_FAIL\n");
        return 1;
    }
    printf("MAIN_ONLY\n");
    return 0;
}
