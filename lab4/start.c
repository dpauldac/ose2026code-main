#include "riscv.h"
#include "trap.h"
#include "types.h"
typedef char uint8_t;

extern struct CPU cpu1, cpu2;
extern struct CPU *active_cpu;
__attribute__((aligned(16))) char stack0[4096];

__attribute__((aligned(16))) char kernel1stack[4096];
__attribute__((aligned(16))) char kernel2stack[4096];
void ex(void);
void _entry_user_1(void);
void _entry_user_2(void);

int start(void) {
  // set M Previous Privilege mode to User so mret returns to user mode.
  unsigned long x = r_mstatus();
  x &= ~MSTATUS_MPP_MASK;
  x |= MSTATUS_MPP_U;
  w_mstatus(x);
  // enable machine-mode interrupts.
  w_mstatus(r_mstatus() | MSTATUS_MIE);
  // enable software interrupts (ecall) in M mode.
  w_mie(r_mie() | MIE_MSIE);
  // set the machine-mode trap handler to jump to function "ex" when a trap
  // occurs.
  w_mtvec((uint64)ex);
  // disable paging for now.
  w_satp(0);
  // configure Physical Memory Protection to give user mode access to all of
  // physical memory.
  //
  w_pmpaddr0(0x3fffffffffffffULL);
  w_pmpcfg0(0xf);

  cpu1.sp = (uint64)&kernel1stack + 4096;
  cpu1.pc = (uint64)_entry_user_1;

  cpu2.sp = (uint64)&kernel2stack + 4096;
  cpu2.pc = (uint64)_entry_user_2;

  asm volatile("csrw mscratch, %0" ::"r"(cpu1.sp));
  w_mepc(cpu1.pc);
  asm volatile("mret");
  return 0;
}
