#include "kernel.h"
#include "riscv.h"
#include "trap.h"
#include "types.h"

typedef char uint8_t;

extern struct Process process1, process2;
extern struct Process *active_process;

__attribute__((aligned(16))) char stack0[4096];
__attribute__((aligned(16))) char kernel1stack[4096];
__attribute__((aligned(16))) char kernel2stack[4096];

void ex(void);
void _entry_user_1(void);
void _entry_user_2(void);

void timerinit(void) {
  int id = 0;

  // ask the CLINT for a timer interrupt.
  int interval = 20000; // cycles; about 1/10th second in qemu.
  *(uint64 *)CLINT_MTIMECMP(id) = *(uint64 *)CLINT_MTIME + interval;

  // enable machine-mode interrupts.
  w_mstatus(r_mstatus() | MSTATUS_MIE);

  // enable machine-mode timer interrupts.
  w_mie(r_mie() | MIE_MTIE);
}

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
  timerinit();

  process1.sp = (uint64)&kernel1stack + 4096 - 256;
  process1.pc = (uint64)_entry_user_1;

  process2.sp = (uint64)&kernel2stack + 4096 - 256;
  process2.pc = (uint64)_entry_user_2;

  active_process = &process1;
  asm volatile("csrw mscratch, %0" ::"r"(process1.sp));
  w_mepc(process1.pc);

  asm volatile("mret");
  return 0;
}
