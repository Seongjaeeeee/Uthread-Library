// uthread.h
#ifndef UTHREAD_H
#define UTHREAD_H

typedef int uthread_t;

int uthread_create(uthread_t *tid, void* (*func)(void *), void *arg);
void uthread_yield(void);
void uthread_exit(void);
int uthread_join(uthread_t tid,void** retVal);

#endif