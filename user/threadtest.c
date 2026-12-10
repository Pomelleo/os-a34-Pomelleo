// threadtest: try out the user-level thread library.

#include "kernel/types.h"
#include "user/user.h"
#include "user/uthread.h"

int bad = 0;

void
expect(int ok, char *msg)
{
  printf("%s: %s\n", ok ? "pass" : "FAIL", msg);
  if (!ok)
    bad++;
}

// order in which threads ran, written as digits
char order[64];
int n = 0;

void
record(void *arg)
{
  int times = (int)(uint64)arg;
  for (int i = 0; i < times; i++) {
    order[n++] = '0' + thread_self();
    thread_yield();
  }
}

void
nothing(void *arg)
{
}

struct mutex lock;
int counter = 0;

void
add(void *arg)
{
  for (int i = 0; i < 100; i++) {
    mutex_lock(&lock);
    int x = counter;
    thread_yield(); // others get a turn while we hold the lock
    counter = x + 1;
    mutex_unlock(&lock);
  }
}

int
main(void)
{
  thread_init();
  expect(thread_self() == 0, "main is thread 0");

  // round robin in id order
  int a = thread_create(record, (void *)3);
  int b = thread_create(record, (void *)3);
  expect(a == 1 && b == 2, "ids start at 1");
  expect(n == 0, "new threads wait for a yield");
  expect(thread_join(a) == 0 && thread_join(b) == 0, "join works");
  order[n] = 0;
  printf("order: %s\n", order);
  expect(strcmp(order, "121212") == 0, "threads take turns");

  // join errors
  expect(thread_join(0) == -1, "can't join yourself");
  expect(thread_join(5) == -1, "can't join a thread that doesn't exist");
  expect(thread_join(42) == -1, "can't join a bad id");

  // only 8 threads at a time
  int ids[7];
  for (int i = 0; i < 7; i++)
    ids[i] = thread_create(nothing, 0);
  expect(ids[6] == 7, "7 extra threads fit");
  expect(thread_create(nothing, 0) == -1, "the 9th thread is refused");
  for (int i = 0; i < 7; i++)
    thread_join(ids[i]);
  expect(thread_create(nothing, 0) == 1, "slots get reused after join");
  thread_join(1);

  // mutex keeps the counter right
  int t[3];
  for (int i = 0; i < 3; i++)
    t[i] = thread_create(add, 0);
  for (int i = 0; i < 3; i++)
    thread_join(t[i]);
  expect(counter == 300, "mutex protects the counter");

  if (bad) {
    printf("threadtest: %d failed\n", bad);
    exit(1);
  }
  printf("threadtest: all passed\n");
  exit(0);
}
