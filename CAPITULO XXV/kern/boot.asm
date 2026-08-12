; boot.asm — punto de entrada del núcleo según el estándar MULTIBOOT.
; Cuando GRUB carga el núcleo, pasa el control a la etiqueta _start dejando
; en ebx el puntero a la estructura multiboot_info (parámetros de memoria...). */

; "global" exporta estas etiquetas para el enlazador; "extern" importa la
; función C kmain() (que vive en kernel.c).
global _start, start
extern kmain

; --- Cabecera MULTIBOOT: debe estar en los primeros 8 Kb del archivo y
; alineada a 4 bytes. Con estos 3 campos GRUB la reconocer como "kernel".
%define MULTIBOOT_HEADER_MAGIC  0x1BADB002	; "magia" que GRUB comprueba.
%define MULTIBOOT_HEADER_FLAGS	0x00000003	; alineación a MB y tabla de memoria.
%define CHECKSUM -(MULTIBOOT_HEADER_MAGIC + MULTIBOOT_HEADER_FLAGS)	; la suma mágica+flags+checksum debe dar 0.

;-- Entry point
_start:
	jmp start		; saltamos directamente al código real (la cabecera está después).

;-- Multiboot header --
align 4			; la cabecera debe estar alineada 4 bytes.

multiboot_header:
dd MULTIBOOT_HEADER_MAGIC	; campo 1: el número mágico de MULTIBOOT.
dd MULTIBOOT_HEADER_FLAGS	; campo 2: los flags.
dd CHECKSUM			; campo 3: la comprobación de suma.
;--/Multiboot header --

start:
	push ebx			; pasamos a kmain el puntero multiboot_info (RAM, etc.)...
	call kmain			; ...y llamamos a la función principal del núcleo en C.

	cli				; si kmain regresa: desactiva las interrupciones...
	hlt				; ...y detén el procesador (no debe volver).