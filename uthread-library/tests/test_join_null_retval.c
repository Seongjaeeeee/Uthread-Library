#include <stdio.h>
#include "uthread.h"

void *worker(void *arg) {
    (void)arg;
    printf("W\n");
    return NULL;
}

int main(void) {
    uthread_t tid;
    if (uthread_create(&tid, worker, NULL) != 0) {
        printf("CREATE_FAIL\n");
        return 1;
    }
    if (uthread_join(tid, NULL) != 0) {
        printf("JOIN_FAIL\n");
        return 1;
    }
    printf("DONE\n");
    return 0;
}
