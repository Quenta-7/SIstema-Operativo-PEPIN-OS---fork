OBJ=kernel 

all: $(OBJ) 

kernel: 
	make -C kern
	make -C userland

run: kernel
	qemu-system-i386 -display curses -kernel kern/kernel -drive format=raw,file=disk.img,if=ide

clean:
	rm -f $(OBJ) *.o bochs.log
	make -C kern clean
	make -C userland clean
