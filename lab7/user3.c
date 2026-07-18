

#include "user.h"

__attribute__((aligned(16))) char userstack[4096];

int main(void) {
  int counter = 0;
  while (1) {
    char c = getachar();
    putachar(c & 0x20);
  }

  return 0;
}
