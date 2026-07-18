#include "trap.h"
#include "riscv.h"
#include "types.h"
#include "user.h"
struct uart {
  union {
    uint8 THR; // W = transmit hold register (offset 0)
    uint8 RBR; // R = receive buffer register (also offset 0)
    uint8 DLL; // R/W = divisor latch low (offset 0 when DLAB=1)
  };
  union {
    uint8 IER; // R/W = interrupt enable register (offset 1)
    uint8 DLH; // R/W = divisor latch high (offset 1 when DLAB=1)
  };
  union {
    uint8 IIR; // R = interrupt identif. reg. (offset 2)
    uint8 FCR; // W = FIFO control reg. (also offset 2)
  };
  uint8 LCR; // R/W = line control register (offset 3)
  uint8 MCR; // R/W = modem control register (offset 4)
  uint8 LSR; // R   = line status register (offset 5)
};

volatile struct uart *uart0 = (volatile struct uart *)0x10000000;
void putchar(char c) {
  while ((uart0->LSR & (1 << 5)) == 0)
    ; // polling!
  uart0->THR = c;
}

void printstring(char *s) {
  while (*s) {
    putchar(*s);
    s++;
  }
}

char getchar(void) {
  char c;
  while ((uart0->LSR & (1 << 0)) == 0)
    ; // polling!
  c = uart0->RBR;
  return c;
}
void kernel_trap(void) {

  uint64 nr;
  uint64 param;
  uint64 retval = 0;

  asm volatile("mv %0, a7" : "=r"(nr) : :);
  asm volatile("mv %0, a0" : "=r"(param) : :);

  switch (nr) {
  case PRINTASTRING:
    printstring((char *)param);
    break;
  case PUTACHAR:
    putchar((char)param);
    break;
  case GETACHAR:
    retval = (uint64)getchar();
    break;
  default:
    printstring("*** INVALID SYSCALL NUMBER!!! ***\n");
    break;
  }

  uint64 pc = r_mepc();
  w_mepc(pc + 4);

  asm volatile("mv a0, %0" : : "r"(retval) :);
}
