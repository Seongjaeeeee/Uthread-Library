// uthread.h
#ifndef UTHREAD_H
#define UTHREAD_H
#include<stddef.h>
typedef struct thread thread_t;
typedef unsigned uthread_t;
typedef struct thread_queue{
    thread_t* head;
    thread_t* tail;
}thread_queue_t;
typedef struct attr{
    int detachable;
    size_t stack_size;
}uthread_attr_t; 
typedef struct mutex{
    int lock;
    thread_t *owner;
    thread_queue_t wait_queue;
} uthread_mutex_t; 
typedef struct cond {
    thread_queue_t wait_queue;
} uthread_cond_t;

int uthread_create(uthread_t *tid, uthread_attr_t *attr,void* (*func)(void *), void *arg);
int uthread_yield(void);
int uthread_exit(void);
int uthread_join(uthread_t tid,void** retVal);

int uthread_mutex_init(uthread_mutex_t* mutex);
int uthread_mutex_lock(uthread_mutex_t* mutex);
int uthread_mutex_unlock(uthread_mutex_t* mutex);

int uthread_cond_init(uthread_cond_t *cond);
int uthread_cond_wait(uthread_cond_t *cond, uthread_mutex_t *mutex);
int uthread_cond_signal(uthread_cond_t *cond);
int uthread_cond_broadcast(uthread_cond_t *cond);
#endif