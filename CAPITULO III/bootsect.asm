%define BASE   0x100  
%define KSIZE  1  ; número de sectores de 512 bytes a cargar

[BITS 16]
[ORG 0x0]

jmp start
%include "UTIL.INC"
start:

; inicialización de los segmentos en 0x07C0
    mov ax, 0x07C0
    mov ds, ax
    mov es, ax
    mov ax, 0x8000  ; pila en 0x8000:0xF000
    mov ss, ax
    mov sp, 0xf000

; recuperación de la unidad de arranque
    mov [bootdrv], dl  

; muestra un mensaje
    mov si, msgDebut
    call afficher

; cargar el núcleo (kernel)
    xor ax, ax
    int 0x13

    push es
    mov ax, BASE
    mov es, ax
    mov bx, 0

    mov ah, 2
    mov al, KSIZE
    mov ch, 0
    mov cl, 2
    mov dh, 0
    mov dl, [bootdrv]
    int 0x13
    pop es

; salto hacia el kernel
    jmp dword BASE:0


msgDebut: db "Cargando el kernel", 13, 10, 0

bootdrv: db 0

;; Rellenar con NOP hasta el byte 510
times 510-($-$$) db 144
dw 0xAA55
