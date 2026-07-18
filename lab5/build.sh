
#!/bin/bash
riscv64-unknown-elf-gcc -g -mcmodel=medany -mno-relax -c boot.S
riscv64-unknown-elf-gcc -g -mcmodel=medany -mno-relax -c userentry1.S
riscv64-unknown-elf-gcc -g -mcmodel=medany -mno-relax -c userentry2.S
riscv64-unknown-elf-gcc -g -mcmodel=medany -mno-relax -c start.c
riscv64-unknown-elf-gcc -g -mcmodel=medany -mno-relax -c ex.S
riscv64-unknown-elf-gcc -g -mcmodel=medany -mno-relax -c trap.c
riscv64-unknown-elf-gcc -g -mcmodel=medany -mno-relax -c user.c
riscv64-unknown-elf-gcc -g -mcmodel=medany -mno-relax -c user1.c
riscv64-unknown-elf-gcc -g -mcmodel=medany -mno-relax -c user2.c


riscv64-unknown-elf-gcc -g -ffreestanding -fno-common -nostdlib -mno-relax -mcmodel=medany   -Wl,-T kernel.ld *.o -o hello
riscv64-unknown-elf-objcopy -O binary hello hello.bin
