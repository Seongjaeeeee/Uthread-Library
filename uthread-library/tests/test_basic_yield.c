#include <stdio.h>
#include "uthread.h"

void *worker(void *arg) {
    int n = *(int *)arg;
    printf("W%d\n", n);
    return NULL;
}

int main(void) {
    uthread_t tid;
    int x = 1;
    if (uthread_create(&tid, worker, &x) != 0) {
        printf("CREATE_FAIL\n");
        return 1;
    }
    printf("M0\n");
    uthread_yield();
    printf("M1\n");
    return 0;
}
