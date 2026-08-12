[BITS 16]
[ORG 0x0]

jmp start

%include "UTIL.INC"

start:
; inicialización de los segmentos en 0x100
    mov ax, 0x100
    mov ds, ax
    mov es, ax

; inicialización del segmento de pila
    mov ax, 0x8000
    mov ss, ax
    mov sp, 0xf000

; muestra un mensaje
    mov si, msg00
    call afficher

end:
    jmp end


msg00: db '¡El Kernel está hablando!', 10, 0

