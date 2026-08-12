OBJ=kernel
CC=gcc -m32 -fno-pie -ffreestanding -fno-stack-protector -Wall

all: $(OBJ) 

kernel: boot.o kernel.o screen.o lib.o gdt.o idt.o interrupt.o int.o pic.o syscalls.o mm.o printk.o process.o schedule.o sched.o 
	ld -m elf_i386 -Ttext=100000 --entry=_start $^ -o $@

int.o: int.asm 
	nasm -f elf -o $@ $^ 

sched.o: sched.asm
	nasm -f elf -o $@ $^ 

boot.o: boot.asm
	nasm -f elf -o $@ $^

%.o: %.c
	$(CC) -c $< -o $@

clean:
	rm -f $(OBJ) *.o
