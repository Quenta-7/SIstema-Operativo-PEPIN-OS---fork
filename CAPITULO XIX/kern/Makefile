# ==============================================================================
# Sistema Operativo Pepin - Capítulo XIX
# Archivo: kern/Makefile
# Descripción: Makefile para la compilación del kernel del Capítulo XIX.
#              Genera los objetos C y Ensamblador (x86 32 bits) y enlaza
#              el ejecutable del kernel en la dirección física 0x100000.
# ==============================================================================

# Nombre del binario ejecutable del kernel
OBJ=kernel

# Opciones del compilador GCC: 32 bits, sin PIE, freestanding (sin biblioteca estándar), sin protector de pila
CC=gcc -m32 -fno-pie -ffreestanding -fno-stack-protector -Wall

# Regla principal por defecto: construir el binario del kernel
all: $(OBJ) 

# Enlazado final de todos los objetos en el binario ejecutable del kernel
kernel: boot.o kernel.o screen.o lib.o gdt.o idt.o interrupt.o int.o pic.o syscalls.o mm.o process.o printk.o schedule.o sched.o kmalloc.o disk.o ext2.o
	ld -m elf_i386 -Ttext=100000 --entry=_start $^ -o $@

# Regla de ensamblado del código de inicio/arranque del kernel (NASM ELF 32 bits)
boot.o: boot.asm
	nasm -f elf -o $@ $^

# Regla de ensamblado para el cambio de contexto del planificador
sched.o: sched.asm
	nasm -f elf -o $@ $^

# Regla de ensamblado para los manejadores de interrupciones de bajo nivel
int.o: int.asm
	nasm -f elf -o $@ $^

# Regla genérica para compilar archivos fuente C a código objeto .o
%.o: %.c 
	$(CC) -c $< -o $@

# Limpieza de archivos objeto y del binario ejecutable
clean:
	rm -f $(OBJ) *.o

# Regla para formatear automáticamente los archivos de código C/H según estilo Kernighan & Ritchie
indent: 
	indent -kr -i8 -ts8 *.c *.h
