#include <stdio.h>
#include "uthread.h"

static uthread_mutex_t mutex;
static uthread_cond_t cond;

static void *worker_a(void *arg) {
    (void)arg;

    (void)uthread_mutex_lock(&mutex);
    printf("A:locked\n");
    (void)uthread_yield();
    printf("A:waiting\n");
    (void)uthread_cond_wait(&cond, &mutex);
    printf("A:resumed\n");
    (void)uthread_mutex_unlock(&mutex);
    return NULL;
}

static void *worker_b(void *arg) {
    (void)arg;

    printf("B:before\n");
    (void)uthread_mutex_lock(&mutex);
    printf("B:acquired\n");
    (void)uthread_cond_signal(&cond);
    (void)uthread_mutex_unlock(&mutex);
    return NULL;
}

int main(void) {
    uthread_t a, b;

    (void)uthread_mutex_init(&mutex);
    (void)uthread_cond_init(&cond);

    (void)uthread_create(&a, NULL, worker_a, NULL);
    (void)uthread_create(&b, NULL, worker_b, NULL);

    (void)uthread_yield();
    (void)uthread_join(a, NULL);
    (void)uthread_join(b, NULL);
    return 0;
}
