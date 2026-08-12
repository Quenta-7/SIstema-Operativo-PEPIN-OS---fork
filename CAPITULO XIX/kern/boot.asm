; ==============================================================================
; Sistema Operativo Pepin - Capítulo XIX
; Archivo: kern/boot.asm
; Descripción: Punto de entrada del kernel de 32 bits compatible con Multiboot.
;              Define la cabecera Multiboot para que GRUB pueda reconocer y
;              cargar el sistema, e invoca a kmain().
; ==============================================================================

global _start, start
extern kmain
    
; Constantes de la especificación Multiboot 1
%define MULTIBOOT_HEADER_MAGIC  0x1BADB002     ; Número mágico de Multiboot
%define MULTIBOOT_HEADER_FLAGS	0x00000003     ; Banderas: alineación de módulos + info de memoria
%define CHECKSUM -(MULTIBOOT_HEADER_MAGIC + MULTIBOOT_HEADER_FLAGS) ; Checksum sumatorio = 0

; ------------------------------------------------------------------------------
; Punto de entrada del kernel
; ------------------------------------------------------------------------------
_start:
	jmp start


; ------------------------------------------------------------------------------
; Cabecera Multiboot alineada a 4 bytes requerida por GRUB
; ------------------------------------------------------------------------------
align 4

multiboot_header:
	dd MULTIBOOT_HEADER_MAGIC
	dd MULTIBOOT_HEADER_FLAGS
	dd CHECKSUM     

; ------------------------------------------------------------------------------
; Código de inicio: recibe el puntero a la estructura Multiboot desde EBX
; ------------------------------------------------------------------------------
start:
	push ebx        ; Empilar la dirección de la estructura multiboot_info (pasada en EBX por GRUB)
	call kmain      ; Llamada a la función principal C del kernel

	cli             ; Deshabilitar las interrupciones en caso de retornar de kmain
	hlt             ; Detener la CPU hasta un reinicio físico
