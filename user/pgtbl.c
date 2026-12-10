// pgtbl: print this program's page table using vmprint().

#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  vmprint();
  exit(0);
}
