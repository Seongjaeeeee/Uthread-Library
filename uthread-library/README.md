# UThread Library
A cooperative user-level thread library implemented in C using `ucontext`.

## Overview
This project implements a minimal user-level threading runtime on top of a single process.  
Each user thread has its own:
- thread control block (TCB)
- stack
- saved execution context

The library supports:
- thread creation
- cooperative yielding
- thread exit
- thread join

Scheduling is currently **cooperative round-robin**.

## Features

### Implemented
- `uthread_create()`
- `uthread_yield()`
- `uthread_exit()`
- `uthread_join()`
- per-thread stack allocation
- TCB-based thread management
- ready queue using linked list
- lazy initialization of main thread
- thread return value delivery via `join`
- joined thread cleanup in `uthread_join()`

### Not implemented yet
- mutex / lock
- condition variable
- preemptive scheduling
- priority scheduling / MLFQ
- deadlock detection
- multi-join support

## Design

### Thread model
This library provides **user-level threads**, not kernel threads.
The OS sees only one process execution flow, while the library manages multiple logical threads in user space using `ucontext`.

### Thread Control Block (TCB)

Each thread is represented by a `thread_t` structure containing:

- thread id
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
The scheduler is cooperative and round-robin.

- runnable threads are stored in a ready queue
- `uthread_yield()` places the current thread back into the ready queue
- the next runnable thread is dequeued and resumed


## File structure

- `uthread.c` : core thread library implementation
- `uthread.h` : public API
- `tests/` : test programs
- `run_tests.sh` : automated test runner

## Current limitations
- scheduling is cooperative only
- one joiner per thread
- if no runnable thread exists, the runtime exits the process
- no synchronization primitives yet
- no protection against race-like issues under future preemptive extension

## Future work
- mutex
- condition variable
- producer-consumer example
- more edge-case handling
- timer-based preemptive scheduling
- signal-safe scheduler protection
- advanced policies such as MLFQ
