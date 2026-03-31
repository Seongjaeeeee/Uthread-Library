#include <stdio.h>
#include "uthread.h"

void *worker(void *arg) {
    (void)arg;
    static int value = 42;
    printf("WORKER\n");
    return &value;
}

int main(void) {
    uthread_t tid;
    void *ret = NULL;

    if (uthread_create(&tid, worker, NULL) != 0) {
        printf("CREATE_FAIL\n");
        return 1;
    }

    if (uthread_join(tid, &ret) != 0) {
        printf("JOIN_FAIL\n");
        return 1;
    }

    printf("JOINED %d\n", *(int *)ret);
    return 0;
}
