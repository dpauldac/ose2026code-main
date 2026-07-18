
#include "user.h"

__attribute__((aligned(16))) char userstack[4096];

int main(void) {
  while (1) {
    printastring("Hello from user A\n");
  }
  return 0;
}
