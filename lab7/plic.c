#include "plic.h"
#include "riscv.h"
#include "types.h"

void plic_init(void) {
  // set desired IRQ priorities non-zero (otherwise disabled).
  *(uint32 *)(PLIC + UART0_IRQ * 4) = 1;

  // set uart's enable bit for this hart's M-mode.
  *(uint32 *)PLIC_MENABLE = (1 << UART0_IRQ);

  // set this hart's M-mode priority threshold to 0.
  *(uint32 *)PLIC_MPRIORITY = 0;

  // enable machine-mode external interrupts.
  w_mie(r_mie() | MIE_MEIE);
}

// ask the PLIC what interrupt we should serve.
int plic_claim(void) {
  int irq = *(uint32 *)PLIC_MCLAIM;
  return irq;
}

// tell the PLIC we've served this IRQ.
void plic_complete(int irq) { *(uint32 *)PLIC_MCLAIM = irq; }
