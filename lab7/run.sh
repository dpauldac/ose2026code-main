./build.sh
qemu-system-riscv64 -machine virt -bios none -cpu rv64,h=true -smp 1 -m 1024M -nographic -d cpu_reset,unimp,guest_errors,int -D qemu.log  --no-reboot -kernel hello -s -S
