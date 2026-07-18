#include "trap.h"
#include "kernel.h"
#include "riscv.h"
#include "types.h"
#include "user.h"

#define MAXPROCS 3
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
  uint8 MCR; // R/W = moudem control register (offset 4)
  uint8 LSR; // R   = line status register (offset 5)
};

Process process[MAXPROCS];
uint64 ticks = 0;
uint64 current_pid;

volatile struct uart *uart0 = (volatile struct uart *)0x10000000;

#define SATP_SV39 (8L << 60)
#define MAKE_SATP(pagetable) (SATP_SV39 | (((uint64)pagetable) >> 12))

void putch(char c) {
  while ((uart0->LSR & (1 << 5)) == 0)
    ; // polling!
  uart0->THR = c;
}

static int counter = 0;

void printstring(char *s) {
  while (*s) {
    putch(*s);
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

uint64 virt2phys(uint64 addr) { return process[current_pid].physbase + addr; }

uint64 phys2virt(uint64 addr) { return addr - process[current_pid].physbase; }

// regs starts from kernel stack
uint64 kernel_trap(registers *regs) {
  uint64 nr = regs->a7;
  uint64 param = regs->a0;
  uint64 retval = 0;
  uint64 mcause = r_mcause();
  uint64 pc = r_mepc();

  if ((mcause & (1ULL << 63)) != 0) {
    if ((mcause & ~(1ULL << 63)) == 7) {
      int interval = 20000;

      *(uint64 *)CLINT_MTIMECMP(0) = *(uint64 *)CLINT_MTIME + interval;

      ticks++;
      if ((ticks % 10) == 0) {
        printstring("Switch to new process\n");

        process[current_pid].state = READY;

        while (1) {
          current_pid = (current_pid + 1) % MAXPROCS;
          if (process[current_pid].state == READY) {
            process[current_pid].state = RUNNING;
            break;
          }
        }
        w_mscratch(process[current_pid].physbase);

        pc = process[current_pid].pc;

        // set new process to RUNNING
        process[current_pid].state = RUNNING;
      }
    }
  } else {

    switch (nr) {
    case PRINTASTRING:
      printstring((char *)virt2phys(param));
      break;
    case PUTACHAR:
      putch((char)param);
      break;
    case GETACHAR:
      retval = (uint64)getchar();
      regs->a0 = retval;
      break;
      // case YIELD:
      //   counter++;
      //   active_process = counter % 2 ? &process1 : &process2;
      //   asm volatile("csrw mscratch, %0" : : "r"(active_process->sp));
      //   w_mepc(active_process->pc);
      //   return active_process->sp;
      //   break;

    default:
      printstring("*** INVALID SYSCALL NUMBER!!! ***\n");
      break;
    }

    w_mepc(pc + 4);
  }

  w_satp(MAKE_SATP(process[current_pid].pagetablebase));
  asm volatile("sfence.vma zero, zero");

  w_mscratch(process[current_pid].physbase);

  return (uint64)regs;
}
