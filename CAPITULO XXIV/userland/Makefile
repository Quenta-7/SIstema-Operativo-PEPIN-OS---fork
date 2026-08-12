OBJ=shell cat
CC=gcc -m32 -fno-pie -ffreestanding -fno-stack-protector -Wall -fno-builtin

all: $(OBJ) 

shell: shell.o libc/libc.a 
	ld -m elf_i386 -T user.lds --entry=main -o $@ $^

cat: cat.o libc/libc.a
	ld -m elf_i386 -T user.lds --entry=main -o $@ $^

libc/libc.a: 
	make -C libc

%.o: %.c 
	$(CC) -c $< -o $@

clean:
	rm -f $(OBJ) *.o *.a
	make -C libc clean
