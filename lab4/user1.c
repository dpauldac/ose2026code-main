
#include "user.h"

__attribute__((aligned(16))) char user1stack[4096];

int main1(void) {
  while (1) {
    printastring("Hello from user A\n");
    yield();
  }
  return 0;
}
