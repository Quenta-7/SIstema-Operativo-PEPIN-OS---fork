OBJ=libc.a
CC=gcc -m32 -fno-pie -ffreestanding -fno-stack-protector -Wall -fno-builtin

all: $(OBJ) 

libc.a: libc.o syscalls.o malloc.o
	ar rcs $@ $^

%.o: %.c 
	$(CC) -c $< -o $@

clean:
	rm -f $(OBJ) *.o *.a
