OBJ=task1 task2
CC=gcc -m32 -fno-pie -ffreestanding -fno-stack-protector -Wall -fno-builtin

all: $(OBJ) 

task1: task1.o libc.a
	ld -N -m elf_i386 -Ttext=40000000 --entry=main -o $@ $^

task2: task2.o libc.a
	ld -N -m elf_i386 -Ttext=40000000 --entry=main -o $@ $^

libc.a: libc.o syscalls.o
	ar rcs $@ $^

%.o: %.c 
	$(CC) -c $< -o $@

clean:
	rm -f $(OBJ) *.o *.a
