# UThread Library

A cooperative user-level thread library implemented in C using `ucontext`.

## Overview

This project implements a minimal user-level threading runtime inside a single process.
Each user thread has its own:

- thread control block (TCB)
- stack
- saved execution context

The runtime manages thread creation, scheduling, blocking, synchronization, and cleanup entirely in user space.

Scheduling is currently **cooperative round-robin**:
a running thread keeps the CPU until it explicitly yields, blocks, or exits.

---

## Implemented Features

### Thread management
- `uthread_attr_init()`
- `uthread_attr_setdetachstate()`
- `uthread_attr_setstacksize()`
- `uthread_create()`
- `uthread_yield()`
- `uthread_exit()`
- `uthread_join()`

### Synchronization
- `uthread_mutex_init()`
- `uthread_mutex_lock()`
- `uthread_mutex_unlock()`
- `uthread_cond_init()`
- `uthread_cond_wait()`
- `uthread_cond_signal()`
- `uthread_cond_broadcast()`

### Internal runtime behavior
- per-thread stack allocation
- TCB-based thread management
- linked-list ready queue
- linked-list wait queues for mutexes and condition variables
- lazy initialization of the main thread
- detached thread support
- delayed cleanup (`reap`) for detached threads
- return value delivery through `uthread_join()`

---

## Design

### Thread model
This library provides **user-level threads**, not kernel threads.

The operating system sees only one process execution flow.
Multiple logical threads are managed in user space using `ucontext`.

### Thread Control Block (TCB)

Each thread is represented by a `thread_t` structure containing:

- thread id
- thread attributes
- thread state
- execution context (`ucontext_t`)
- stack pointer
- start routine
- argument
- return value
- join waiter
- queue link

### Thread states

The runtime uses the following states:

- `READY`
- `RUNNING`
- `BLOCKED`
- `TERMINATED`

### Scheduling

The scheduler is **cooperative** and **round-robin**.

- runnable threads are stored in a ready queue
- `uthread_yield()` places the current thread back into the ready queue
- the next runnable thread is dequeued and resumed
- blocking operations such as `join`, `mutex_lock`, and `cond_wait` switch to another runnable thread

### Join semantics

- a joinable thread may have only **one joiner**
- `uthread_join()` blocks the caller until the target thread terminates
- when a terminated joinable thread is joined, its return value is delivered and its resources are cleaned up
- detached threads cannot be joined

### Mutex semantics

- mutexes are non-recursive
- a thread that already owns a mutex cannot lock it again
- only the owner may unlock a mutex
- when unlocking a contended mutex, ownership is handed off to a waiting thread

### Condition variable semantics

- `uthread_cond_wait()` requires the caller to hold the mutex
- waiting releases the mutex, blocks the caller, and later reacquires the mutex before returning
- `uthread_cond_signal()` wakes one waiter
- `uthread_cond_broadcast()` wakes all waiters

---

## Error Handling Policy

This project uses the following policy:

- **invalid arguments / invalid API usage / legal runtime failure in the current state**  
  → return `-1`

- **internal runtime failure or broken invariant**  
  → `exit(1)` or `abort()`

- **normal termination when no runnable thread remains**  
  → `exit(0)`

---

## File Structure
.
├── .gitignore
├── README.md    
├── src/  
    ├── Makefile
    ├── uthread.c
    ├── uthread.h
└── tests/
    ├── test.sh
    ├── .build/
    └── testcases/