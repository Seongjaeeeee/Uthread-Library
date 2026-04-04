#include <stdio.h>
#include "uthread.h"

static void *worker(void *arg) {
    (void)arg;
    return NULL;
}

int main(void) {
    uthread_t first_tid;
    uthread_t second_tid;
    uthread_attr_t attr;

    (void)uthread_attr_init(&attr);
    (void)uthread_attr_setdetachstate(&attr, 1);

    (void)uthread_create(&first_tid, &attr, worker, NULL);
    (void)uthread_yield();

    /* This extra API call triggers initialize_main() -> reap_if_needed(). */
    (void)uthread_yield();

    (void)uthread_create(&second_tid, NULL, worker, NULL);

    printf("first=%lu second=%lu\n",
           (unsigned long)first_tid,
           (unsigned long)second_tid);
    return 0;
}
