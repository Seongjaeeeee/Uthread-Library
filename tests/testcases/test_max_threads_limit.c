#include <stdio.h>
#include "uthread.h"

static void *worker(void *arg) {
    (void)arg;
    return NULL;
}

int main(void) {
    uthread_t tid;
    int ok = 0;
    int extra;
    int i;

    for (i = 0; i < 99; i++) {
        if (uthread_create(&tid, NULL, worker, NULL) == 0) {
            ok++;
        }
    }

    extra = uthread_create(&tid, NULL, worker, NULL);
    printf("ok=%d extra=%d\n", ok, extra);
    return 0;
}
