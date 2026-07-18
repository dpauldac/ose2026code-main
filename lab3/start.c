#include "riscv.h"
#include "types.h"
#include "user.h"

typedef char uint8_t;

__attribute__((aligned(16))) char stack0[4096];
void ex(void);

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
  w_pmpaddr0(0x80000000ULL >> 2);
  w_pmpaddr1(0x80010000ULL >> 2);
  w_pmpaddr2(0x80020000ULL >> 2);
  w_pmpcfg0(0xf | 0xF | 0xf);
  // set M Exception Program Counter to main, for mret, requires gcc
  // -mcmodel=medany
  w_mepc((uint64)main);
  // switch to user mode (configured in mstatus) and jump to address in mepc CSR
  // -> main().
  asm volatile("mret");
}
