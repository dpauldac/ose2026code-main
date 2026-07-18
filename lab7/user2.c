#include "user.h"

__attribute__((aligned(16))) char userstack[4096];
int main(void) {

  int counter = 0;
  while (1) {
    counter = counter + 1;
    if (counter % 100000 == 0) {
      // printastring("Hello from user B\n");
    }
  }
  return 0;
}
