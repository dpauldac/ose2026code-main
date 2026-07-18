# Lab 1

Setup qemu and the riscv-toolchain
Inspect elf file
Write boot up code
Print hello world

Task: Try to get user input for uart. You need to use the RBR register and the LSR register

How to close 
Press 
Ctrl + A ->  X

Connect to gdb
Add -s -S flag to the qemu command in run.sh 

*-gdb/(gdb-multiarch) /path/to/your/elf/file

Connect the debugger to qemu
target remote :1234

gdb cheat sheet
https://github.com/reveng007/GDB-Cheat-Sheet
 
