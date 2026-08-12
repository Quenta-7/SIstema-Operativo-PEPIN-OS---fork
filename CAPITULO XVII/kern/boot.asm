; boot.asm - Punto de entrada inicial del kernel multiboot (compatible con GRUB/QEMU)
; Capítulo XVI - PEPIN OS

global _start, start
extern kmain   ; Declaración de la función principal en C (kernel.c)
    
; Definición de las constantes del estándar Multiboot
%define MULTIBOOT_HEADER_MAGIC  0x1BADB002 ; Número mágico requerido por la especificación Multiboot
%define MULTIBOOT_HEADER_FLAGS	0x00000003 ; Banderas (alinear módulos a 4KB, proporcionar información de memoria)
%define CHECKSUM -(MULTIBOOT_HEADER_MAGIC + MULTIBOOT_HEADER_FLAGS) ; Checksum requerido para validar la cabecera

; Punto de entrada principal para el enlazador (Linker)
_start:
	jmp start

; Cabecera Multiboot alineada a 4 bytes (debe estar en los primeros 8KB del binario)
align 4

multiboot_header:
dd MULTIBOOT_HEADER_MAGIC
dd MULTIBOOT_HEADER_FLAGS
dd CHECKSUM     

start:
	push ebx    ; Pasa el puntero a la estructura Multiboot info (pasado por GRUB en EBX) como argumento a kmain
	call kmain  ; Llamar a la función kmain en kernel.c

	cli         ; Si kmain retorna, deshabilitar interrupciones
	hlt         ; Detener la CPU de forma segura

section .note.GNU-stack noalloc noexec nowrite progbits

