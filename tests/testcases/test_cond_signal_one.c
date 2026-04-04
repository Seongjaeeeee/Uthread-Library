#include <stdio.h>
#include "uthread.h"

static uthread_mutex_t mutex;
static uthread_cond_t cond;
static int ready_flag = 0;

static void *waiter(void *arg) {
    (void)arg;

    (void)uthread_mutex_lock(&mutex);
    printf("W:locked\n");

    while (!ready_flag) {
        printf("W:wait\n");
        (void)uthread_cond_wait(&cond, &mutex);
    }

    printf("W:resumed\n");
    (void)uthread_mutex_unlock(&mutex);
    printf("W:done\n");
    return NULL;
}

static void *signaler(void *arg) {
    (void)arg;

    (void)uthread_mutex_lock(&mutex);
    printf("S:locked\n");
    ready_flag = 1;
    printf("S:signal\n");
    (void)uthread_cond_signal(&cond);
    printf("S:unlock\n");
    (void)uthread_mutex_unlock(&mutex);
    return NULL;
}

int main(void) {
    uthread_t w, s;

    (void)uthread_mutex_init(&mutex);
    (void)uthread_cond_init(&cond);

    (void)uthread_create(&w, NULL, waiter, NULL);
    (void)uthread_create(&s, NULL, signaler, NULL);

    (void)uthread_yield();
    (void)uthread_yield();

    return 0;
}
