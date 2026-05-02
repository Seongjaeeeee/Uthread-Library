#include <stdio.h>
#include <unistd.h>
#include "uthread.h"

static uthread_mutex_t m;
static uthread_t t1, t2;

void *worker1(void *arg) {
    (void)arg;

    printf("T1: before lock\n");
    uthread_mutex_lock(&m);
    printf("T1: acquired\n");

    /* lock을 쥔 채로 yield */
    int cnt=0;
    while(1){
         
        cnt++;
        if(cnt==100000000)break;
    }
    printf("T1: still holding\n");
    uthread_mutex_unlock(&m);
    printf("T1: unlocked\n");

    return NULL;
}

void *worker2(void *arg) {
    (void)arg;

    printf("T2: before lock\n");
    uthread_mutex_lock(&m);
    printf("T2: acquired\n");
    uthread_mutex_unlock(&m);
    printf("T2: unlocked\n");

    return NULL;
}

int main(void) {
    
    uthread_mutex_init(&m);

    uthread_create(&t1, NULL,worker1, NULL);
    uthread_create(&t2, NULL,worker2, NULL);

    printf("MAIN: start\n");
    printf("MAIN: after first yield\n");

    uthread_join(t1, NULL);
    uthread_join(t2, NULL);

    printf("MAIN: done\n");
    return 0;
}
