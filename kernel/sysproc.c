#include "types.h"
#include "riscv.h"
#include "param.h"
#include "defs.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  exit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return fork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return wait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int n;

  argint(0, &n);
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;


  argint(0, &n);
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}


#ifdef LAB_PGTBL
uint64
sys_pgaccess(void)
{
  uint64 base;    // địa chỉ ảo của trang đầu tiên
  int npages;     // số trang cần kiểm tra
  uint64 ubuf;    // địa chỉ buffer user nhận bitmask

  argaddr(0, &base);
  argint(1, &npages);
  argaddr(2, &ubuf);

  // giới hạn số trang quét (mask 64 bit)
  if(npages < 0 || npages > 64)
    return -1;

  struct proc *p = myproc();
  uint64 mask = 0;

  for(int i = 0; i < npages; i++){
    uint64 va = base + (uint64)i * PGSIZE;
    if(va >= MAXVA)
      return -1;

    pte_t *pte = walk(p->pagetable, va, 0);

    if(pte == 0 || 
      (*pte & PTE_V) == 0 ||
      (*pte & PTE_U) == 0)
      continue;

    if(*pte & PTE_A){
      mask |= (1ULL << i);   // bật bit thứ i trong mask
      *pte &= ~PTE_A;      // xóa A để lần sau đo lại
    }
  }

  // chỉ chép đúng số byte cần thiết: biến abits của test là unsigned int
  // (4 byte), chép 8 byte sẽ ghi đè lên biến lân cận trên stack user.
  if(copyout(p->pagetable, ubuf, (char *)&mask, (npages + 7) / 8) < 0)
    return -1;

  return 0;
}
#endif

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}
