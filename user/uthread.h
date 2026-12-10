// Simple cooperative threads that run inside one xv6 process.
// The code is in user/uthread.c and user/uthread_switch.S.

#ifndef UTHREAD_H
#define UTHREAD_H

struct mutex {
  int locked; // 0 = free, 1 = taken
};

void thread_init(void);
int thread_create(void (*fn)(void *), void *arg);
void thread_yield(void);
void thread_exit(void) __attribute__((noreturn));
int thread_join(int tid);
int thread_self(void);

void mutex_lock(struct mutex *m);
void mutex_unlock(struct mutex *m);

// Written in assembly. Saves ra, sp, s0-s11 into old and loads them
// from new. struct context itself is defined in uthread.c.
struct context;
void thread_switch(struct context *old, struct context *new);

#endif
