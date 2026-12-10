// vmtest: try out vmstat() and vmprint().

#include "kernel/types.h"
#include "kernel/riscv.h"
#include "kernel/vmstat.h"
#include "user/user.h"

int bad = 0;

void
expect(int ok, char *msg)
{
  printf("%s: %s\n", ok ? "pass" : "FAIL", msg);
  if (!ok)
    bad++;
}

int
adds_up(struct vmstat *s)
{
  return s->resident + s->lazy == (s->sz + PGSIZE - 1) / PGSIZE;
}

void
print_stats(char *when, struct vmstat *s)
{
  printf("%s: sz=%lu resident=%lu lazy=%lu ptpages=%lu freepages=%lu\n",
         when, s->sz, s->resident, s->lazy, s->ptpages, s->freepages);
}

int
main(void)
{
  struct vmstat before, after;

  expect(vmstat(&before) == 0, "vmstat works");
  print_stats("start", &before);
  expect(adds_up(&before), "resident + lazy matches sz");
  expect(before.ptpages >= 3, "at least 3 page-table pages");
  expect(before.freepages > 0, "there are free pages");

  // lazy memory: sz goes up but nothing gets mapped yet
  char *mem = sbrklazy(10 * PGSIZE);
  vmstat(&after);
  print_stats("sbrklazy 10 pages", &after);
  expect(after.lazy == before.lazy + 10, "10 more lazy pages");
  expect(after.resident == before.resident, "no new resident pages");

  // touching 3 of them makes the kernel map them
  mem[0] = 1;
  mem[4 * PGSIZE] = 1;
  mem[9 * PGSIZE] = 1;
  vmstat(&before);
  print_stats("touched 3", &before);
  expect(before.resident == after.resident + 3, "3 pages became resident");
  expect(before.freepages < after.freepages, "free pages went down");
  expect(adds_up(&before), "still adds up");

  sbrk(-10 * PGSIZE);

  // odd size, not a multiple of PGSIZE
  sbrklazy(123);
  vmstat(&after);
  expect(adds_up(&after), "adds up with an odd sz");
  sbrk(-123);

  // pointers we can't write to
  expect(vmstat(0) == -1, "null pointer fails");
  expect(vmstat((struct vmstat *)(MAXVA + 4096)) == -1, "huge pointer fails");

  printf("\nvmprint output:\n");
  expect(vmprint() == 0, "vmprint returns 0");

  if (bad) {
    printf("vmtest: %d failed\n", bad);
    exit(1);
  }
  printf("vmtest: all passed\n");
  exit(0);
}
