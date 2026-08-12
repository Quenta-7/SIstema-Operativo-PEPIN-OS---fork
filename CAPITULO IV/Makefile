OBJ=floppyA

all: $(OBJ) 

# Genera la imagen del disquete concatenando bootsect, kernel y ceros
floppyA: bootsect kernel
	cat bootsect kernel /dev/zero | dd of=floppyA bs=512 count=2880

# Compila el sector de arranque
bootsect: bootsect.asm
	nasm -f bin -o $@ $^

# Compila el núcleo (ahora en 32 bits)
kernel: kernel.asm
	nasm -f bin -o $@ $^ 

# Limpia los archivos generados
clean:
	rm -f $(OBJ) bootsect kernel
