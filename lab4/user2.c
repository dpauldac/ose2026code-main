#include "user.h"

__attribute__((aligned(16))) char user2stack[4096];
int main2(void) {
  while (1) {
    printastring("Hello from user B\n");
    yield();
  }
  return 0;
}
