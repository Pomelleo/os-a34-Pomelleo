// User-level threads.
//
// Every thread lives in the same process and the kernel has no idea
// they exist. A thread keeps running until it gives up the CPU by
// calling thread_yield(), thread_join(), thread_exit() or mutex_lock()
// on a taken lock. Switching between threads is done by
// thread_switch() in uthread_switch.S.

#include "kernel/types.h"
#include "user/user.h"
#include "user/uthread.h"

#define MAXTHREAD 8    // thread 0 (main) plus up to 7 more
#define STACKSIZE 8192 // stack size for each new thread

// what a slot in the table is doing
#define UNUSED 0  // free slot
#define RUNNABLE 1 // running right now or waiting for its turn
#define FINISHED 2 // exited, but nobody has joined it yet

// The registers that thread_switch() saves for a thread that is not
// running. The order has to match the offsets in uthread_switch.S.
struct context {
  uint64 ra;
  uint64 sp;
  uint64 s[12]; // s0 to s11
};

struct thread {
  int state;
  struct context ctx;
  void (*func)(void *); // what the thread should run
  void *arg;
};

static struct thread threads[MAXTHREAD];

// One stack per slot. Slot 0 is main, which already has the normal
// process stack, so stacks[0] is never used. Keeping the stacks in a
// plain array means there is nothing to malloc() or free().
static char stacks[MAXTHREAD][STACKSIZE] __attribute__((aligned(16)));

static int current = 0;  // slot of the thread that is running
static int ready = 0;    // has thread_init() been called?

// Every new thread starts here (thread_create sets ra to point at
// it). Run the thread's function, and exit if it returns.
static void
thread_start(void)
{
  threads[current].func(threads[current].arg);
  thread_exit();
}

// Look for the next RUNNABLE thread after the current one, going up
// through the ids and wrapping back to 0. Returns -1 if there is no
// other thread that can run.
static int
pick_next(void)
{
  int id = current + 1;

  while (1) {
    if (id == MAXTHREAD)
      id = 0;
    if (id == current)
      return -1; // went all the way around
    if (threads[id].state == RUNNABLE)
      return id;
    id++;
  }
}

// Stop running the current thread and start running thread next.
static void
run(int next)
{
  int prev = current;

  current = next;
  thread_switch(&threads[prev].ctx, &threads[next].ctx);
  // we get back here when some other thread switches back to prev
}

// Make main into thread 0. Calling it again from main just clears
// the table and starts over.
void
thread_init(void)
{
  if (ready && current != 0)
    return;

  for (int i = 0; i < MAXTHREAD; i++)
    threads[i].state = UNUSED;
  threads[0].state = RUNNABLE;
  current = 0;
  ready = 1;
}

// Make a new thread that will run fn(arg). It does not start until
// somebody yields to it. Returns the new id, or -1 if all 8 slots are
// taken.
int
thread_create(void (*fn)(void *), void *arg)
{
  if (!ready)
    thread_init();

  for (int id = 1; id < MAXTHREAD; id++) {
    struct thread *t = &threads[id];
    if (t->state != UNUSED)
      continue;

    memset(&t->ctx, 0, sizeof(t->ctx));
    t->func = fn;
    t->arg = arg;

    // When we first switch to this thread, thread_switch() will
    // "return" to thread_start, using the top of the new stack
    // (stacks grow down, toward lower addresses).
    t->ctx.ra = (uint64)thread_start;
    t->ctx.sp = (uint64)(stacks[id] + STACKSIZE);

    t->state = RUNNABLE;
    return id;
  }
  return -1;
}

// Let the next runnable thread have a turn. If nobody else can run,
// just keep going.
void
thread_yield(void)
{
  if (!ready)
    return;

  int next = pick_next();
  if (next != -1)
    run(next);
}

// Finish the current thread. Its slot stays taken until someone calls
// thread_join() on it. If there is no other thread left to run, the
// process exits.
void
thread_exit(void)
{
  if (!ready)
    exit(0);

  threads[current].state = FINISHED;

  int next = pick_next();
  if (next == -1)
    exit(0);
  run(next);

  // a finished thread never gets picked again, so this can't happen
  exit(1);
}

// Wait for thread tid to finish, then free its slot.
// Returns 0, or -1 if tid is not a thread or is the caller itself.
int
thread_join(int tid)
{
  if (!ready || tid < 0 || tid >= MAXTHREAD || tid == current)
    return -1;
  if (threads[tid].state == UNUSED)
    return -1;

  while (threads[tid].state == RUNNABLE)
    thread_yield();

  // another thread might have joined it while we were waiting
  if (threads[tid].state != FINISHED)
    return -1;

  threads[tid].state = UNUSED;
  return 0;
}

// The id of the thread that is running.
int
thread_self(void)
{
  return current;
}

// Grab the lock. While someone else has it, let other threads run
// instead of spinning. __sync_lock_test_and_set() sets locked to 1 and
// hands back the old value in one atomic step, so two threads can never
// both see 0.
void
mutex_lock(struct mutex *m)
{
  while (__sync_lock_test_and_set(&m->locked, 1) == 1)
    thread_yield();
}

// Let go of the lock.
void
mutex_unlock(struct mutex *m)
{
  __sync_lock_release(&m->locked);
}
