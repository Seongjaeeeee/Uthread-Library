#include <stdio.h>
#include "uthread.h"

static uthread_mutex_t mutex;
static uthread_cond_t cond;
static int ready_flag = 0;

static void *waiter1(void *arg) {
    (void)arg;
    (void)uthread_mutex_lock(&mutex);
    while (!ready_flag) {
        printf("W1:wait\n");
        (void)uthread_cond_wait(&cond, &mutex);
    }
    printf("W1:go\n");
    (void)uthread_mutex_unlock(&mutex);
    return NULL;
}

static void *waiter2(void *arg) {
    (void)arg;
    (void)uthread_mutex_lock(&mutex);
    while (!ready_flag) {
        printf("W2:wait\n");
        (void)uthread_cond_wait(&cond, &mutex);
    }
    printf("W2:go\n");
    (void)uthread_mutex_unlock(&mutex);
    return NULL;
}

static void *broadcaster(void *arg) {
    (void)arg;
    (void)uthread_mutex_lock(&mutex);
    ready_flag = 1;
    printf("B:broadcast\n");
    (void)uthread_cond_broadcast(&cond);
    (void)uthread_mutex_unlock(&mutex);
    return NULL;
}

int main(void) {
    uthread_t t1, t2, tb;

    (void)uthread_mutex_init(&mutex);
    (void)uthread_cond_init(&cond);

    (void)uthread_create(&t1, NULL, waiter1, NULL);
    (void)uthread_create(&t2, NULL, waiter2, NULL);
    (void)uthread_create(&tb, NULL, broadcaster, NULL);

    (void)uthread_yield();
    (void)uthread_yield();
    (void)uthread_yield();

    return 0;
}
