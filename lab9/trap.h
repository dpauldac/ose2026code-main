#ifndef TRAP_H
#define TRAP_H
#include "types.h"

typedef struct {
  uint64 ra;
  uint64 sp;
  uint64 gp;
  uint64 tp;
  uint64 t0;
  uint64 t1;
  uint64 t2;
  uint64 s0;
  uint64 s1;
  uint64 a0;
  uint64 a1;
  uint64 a2;
  uint64 a3;
  uint64 a4;
  uint64 a5;
  uint64 a6;
  uint64 a7;
  uint64 s2;
  uint64 s3;
  uint64 s4;
  uint64 s5;
  uint64 s6;
  uint64 s7;
  uint64 s8;
  uint64 s9;
  uint64 s10;
  uint64 s11;
  uint64 t3;
  uint64 t4;
  uint64 t5;
  uint64 t6;

} registers;

typedef enum { NONE, READY, RUNNING, BLOCKED, SLEEPING } procstate_t;
uint64 kernel_trap(registers *regs);

typedef struct Process {
  int id;
  uint64 sp;
  uint64 *stack;
  uint64 pc;
  uint64 physbase;
  uint64 pagetablebase;
  procstate_t state;
} Process;
void uart_init(void);
uint64 cpuid();
#endif
