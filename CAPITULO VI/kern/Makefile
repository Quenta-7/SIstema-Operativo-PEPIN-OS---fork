OBJ=kernel
CC=gcc -m32 -fno-pie -ffreestanding -Wall

all: $(OBJ)

kernel: kernel.o screen.o lib.o gdt.o
	ld -m elf_i386 --oformat binary -Ttext 1000 $^ -o $@

%.o: %.c
	$(CC) -c $< -o $@

clean:
	rm -f $(OBJ) *.o