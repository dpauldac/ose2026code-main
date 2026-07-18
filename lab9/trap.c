#include "trap.h"
#include "kernel.h"
#include "plic.h"
#include "riscv.h"
#include "types.h"
#include "user.h"

typedef struct {
  uint locked;
} spinlock;

spinlock rb_lock = {0};

void intr_off() { w_mstatus(r_mstatus() & ~MSTATUS_MIE); };

void intr_on() { w_mstatus(r_mstatus() | MSTATUS_MIE); };

void lock(spinlock *lk) {
  // Taken from xv6
  // On RISC-V, __atomic_exchange_n turns into an atomic swap:
  //   a5 = 1
  //   s1 = &lk->locked
  //   amoswap.w.aq a5, a5, (s1)
  //
  // Passing __ATOMIC_ACQUIRE to __atomic_exchange_n tells
  // the C compiler and the processor to not move loads or stores
  // past this point, to ensure that the critical section's memory
  // references happen strictly after the lock is acquired.

  intr_off();
  while (__atomic_exchange_n(&lk->locked, 1, __ATOMIC_ACQUIRE) != 0)
    ;
}

void unlock(spinlock *lk) {
  // Release the lock, equivalent to lk->locked = 0.
  //
  // This code doesn't use a C assignment, since the C standard
  // implies that an assignment might be implemented with
  // multiple store instructions.
  //
  // On RISC-V, __atomic_store_n turns into a single atomic store:
  //   s1 = &lk->locked
  //   sw zero,0(s1)
  //
  // The __ATOMIC_RELEASE argument to __atomic_store_n tells the
  // the C compiler and the CPU to not move loads or stores past
  // this point, to ensure that all the stores in the critical
  // section are visible to other CPUs before the lock is released,
  // and that loads in the critical section occur strictly before
  // the lock is released.
  //
  // On RISC-V, this generates a fence instruction before the store:
  //   fence rw,w

  __atomic_store_n(&lk->locked, 0, __ATOMIC_RELEASE);

  if ((r_mstatus() & MSTATUS_MPIE)) {
    intr_on();
  }
}

uint64 cpuid() {
  uint64 id = r_tp();
  return id;
}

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
#define BUFFER_SIZE 6
char ringbuffer[BUFFER_SIZE];
int head, tail, full_flag, nelem;

void putch(char c) {

  while ((uart0->LSR & (1 << 5)) == 0)
    ; // polling!
  uart0->THR = c;
}

static int counter = 0;

void printstring(char *s) {

  lock(&rb_lock);
  while (*s) {
    putch(*s);
    s++;
  }
  unlock(&rb_lock);
}

char getchar(void) {
  char c;
  while ((uart0->LSR & (1 << 0)) == 0)
    ; // polling!
  c = uart0->RBR;
  return c;
}

void printhex(uint64 x) {
  int i;
  char s;

  printstring("0x");
  for (i = 60; i >= 0; i -= 4) {
    int d = ((x >> i) & 0x0f);
    if (d < 10)
      s = d + '0';
    else
      s = d - 10 + 'a';
    putch(s);
  }
}

void uart_init(void) { uart0->IER = 0x1; }

uint64 virt2phys(uint64 addr) { return process[current_pid].physbase + addr; }

uint64 phys2virt(uint64 addr) { return addr - process[current_pid].physbase; }

int buffer_is_full() { return full_flag; }

int buffer_is_empty() { return nelem == 0; }

int rb_write(char c) {

  lock(&rb_lock);
  if (buffer_is_full()) {
    unlock(&rb_lock);
    return -1;
  } else {
    ringbuffer[head] = c;
    head = (head + 1) % BUFFER_SIZE;
    nelem++;
    if (head == tail)
      full_flag = 1;
  }
  unlock(&rb_lock);
  return 0;
}

int rb_read(char *c) {
  lock(&rb_lock);
  if (buffer_is_empty()) {
    unlock(&rb_lock);
    return -1;
  } else {
    *c = ringbuffer[tail];
    tail = (tail + 1) % BUFFER_SIZE;
    nelem--;
    full_flag = 0;
  }
  unlock(&rb_lock);
  return 0;
}

unsigned char readachar(void) {
  char c;
  int retval;

  retval = rb_read(&c);

  if (retval == 0) {
    return c;
  } else {
    return 0;
  }
}

// regs starts from kernel stack
uint64 kernel_trap(registers *regs) {

  int hart = cpuid();
  uint64 nr = regs->a7;
  uint64 param = regs->a0;
  uint64 retval = 0;
  uint64 mcause = r_mcause();
  uint64 pc = r_mepc();
  uint64 is_syscall = 1;
  process[current_pid].pc = pc;

  process[current_pid].sp = phys2virt((uint64)regs);
  process[current_pid].state = READY;

  if ((mcause & (1ULL << 63)) != 0) {
    is_syscall = 0;
    if ((mcause & ~(1ULL << 63)) == 7) {
      int interval = 1000000;

      *(uint64 *)CLINT_MTIMECMP(hart) = *(uint64 *)CLINT_MTIME + interval;

      ticks++;
      if ((ticks % 10) == 0) {
        if (hart == 0) {
          printstring("Switch to new process\n");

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
    } else if ((mcause & ~(1ull << 63)) == MEI) { // external interrupt / PLIC }
      int irq = plic_claim();
      if (irq == UART0_IRQ) {
        char c = uart0->RBR;
        rb_write(c);
        if (full_flag)
          putch('*');
      }
      plic_complete(irq);
    }
  } else if ((mcause & ~(1ULL << 63)) == 8) {
    switch (nr) {
    case PRINTASTRING:
      printstring((char *)virt2phys(param));
      break;
    case PUTACHAR:
      putch((char)param);
      break;
    case GETACHAR:
      retval = readachar();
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
  } else {
    uint64 pc = r_mepc();
    uint64 mcause = r_mcause();
    uint64 mtval = r_mtval();

    printstring("EXC pid = ");
    printhex(current_pid);
    printstring(", mcause = ");
    printhex(mcause);
    printstring(", mepc = ");
    printhex(pc);
    printstring(", mtval = ");
    printhex(mtval);
    printstring("\n");
  }
  if (is_syscall) {
    w_mepc(process[current_pid].pc + 4);
  } else {
    w_mepc(process[current_pid].pc);
  }
  w_satp(MAKE_SATP(process[current_pid].pagetablebase));
  asm volatile("sfence.vma zero, zero");

  w_mscratch(process[current_pid].physbase);

  regs = (registers *)virt2phys(process[current_pid].sp);

  regs->a0 = retval;
  regs->sp = (uint64)regs;

  return (uint64)regs;
}
