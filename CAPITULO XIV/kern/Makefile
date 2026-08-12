OBJ=kernel
CC=gcc -m32 -fno-pie -ffreestanding -fno-stack-protector -Wall -fno-omit-frame-pointer
LD=ld -m elf_i386

all: $(OBJ) 

kernel: kernel.o screen.o lib.o gdt.o idt.o interrupt.o int.o pic.o syscalls.o mm.o printk.o process.o schedule.o sched.o 
	$(LD) --oformat binary -Ttext 1000 $^ -o $@

int.o: int.asm 
	nasm -f elf -o $@ $^ 

sched.o: sched.asm
	nasm -f elf -o $@ $^ 

%.o: %.c
	$(CC) -c $< -o $@

clean:
	rm -f $(OBJ) *.o
