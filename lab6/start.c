#include "kernel.h"
#include "riscv.h"
#include "trap.h"
#include "types.h"

#define NPROC 3

#define PGSHIFT 12
#define PERMSHIFT 10
#define PERM_V 0
#define PERM_X 3
#define PERM_W 2
#define PERM_R 1
#define PERM_U 4
typedef char uint8_t;

extern Process process[NPROC];
extern uint64 current_pid;

__attribute__((aligned(16))) char stack0[4096];
__attribute__((aligned(16))) char kernel1stack[4096];
__attribute__((aligned(16))) char kernel2stack[4096];

__attribute__((aligned(4096))) uint64 pt[NPROC][512 * 3];

#define SATP_SV39 (8L << 60)
#define MAKE_SATP(pagetable) (SATP_SV39 | (((uint64)pagetable) >> 12))

uint64 init_pt(int proc) {
  for (int i = 0; i < 512; i++) {
    if (i == 0) {
      pt[proc][i] = ((uint64)&pt[proc][512]) >> PGSHIFT << PERMSHIFT;
      pt[proc][i] |= (1 << PERM_V);
    } else {
      pt[proc][i] = 0;
    }
  }

  for (int i = 512; i < 1024; i++) {
    if (i == 512) {
      pt[proc][i] =
          (0x80000000ULL + (proc + 1) * 0x200000ULL) >> PGSHIFT << PERMSHIFT;
      pt[proc][i] |=
          0x7f; // (1 << PERM_V) | (1 << PERM_R) | (1 << PERM_W) | (1 << PERM_X)
                // | (1<<PERM_U) | (1 <<PERM_A) | (1<<PERM_D);
    } else {
      pt[proc][i] = 0;
    }
  }
  return (uint64)&pt[proc][0];
}

void ex(void);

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

void start(void) {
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
  // configure Physical Memory Protection to give user mode access to all of
  // physical memory.

  for (int i = 0; i < NPROC; i++) {
    process[i].pc = 0;
    process[i].sp = 0x1ffff8 - 256;
    process[i].physbase = 0x80200000ULL + 0x200000 * i;
    process[i].pagetablebase = init_pt(i);
    process[i].state = NONE;
  }

  w_satp(MAKE_SATP((uint64)&pt[0][0]));
  asm volatile("sfence.vma zero, zero");

  w_pmpaddr0(0x3fffffffffffffULL);
  w_pmpcfg0(0xf);

  // set M Exception Program Counter to main, for mret, requires gcc
  // -mcmodel=medany
  w_mepc((uint64)0);

  current_pid = 0;
  process[0].state = RUNNING;
  process[1].state = READY;
  process[2].state = READY;

  w_mscratch(process[0].physbase);
  timerinit();

  asm volatile("mret");
}
