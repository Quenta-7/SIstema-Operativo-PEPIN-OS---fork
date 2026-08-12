[BITS 16]  ; Indica a Nasm que trabajamos en 16 bits
[ORG 0x0]

; Inicialización de los segmentos en 0x07C00
    mov ax, 0x07C0
    mov ds, ax
    mov es, ax
    mov ax, 0x8000
    mov ss, ax
    mov sp, 0xf000    ; Pila de 0x8F000 -> 0x80000

; Muestra un mensaje
    mov si, msgDebut
    call afficher


end:
    jmp end


;--- Variables ---
    msgDebut db "Hello World !", 13, 10, 0
;-----------------

;---------------------------------------------------------
; Sinopsis: Muestra una cadena de caracteres terminada en 0x0
; Entrada:  DS:SI -> apunta a la cadena a mostrar
;---------------------------------------------------------
afficher:
    push ax
    push bx
.debut:
    lodsb         ; ds:si -> al
    cmp al, 0     ; ¿fin de cadena?
    jz .fin
    mov ah, 0x0E  ; Llamada al servicio 0x0e, int 0x10 del BIOS (Teletype)
    mov bx, 0x07  ; CAMBIO DE COLOR: bx -> atributo (0x07 es gris sobre negro), al -> carácter ASCII
    int 0x10
    jmp .debut

.fin:
    pop bx
    pop ax
    ret

;--- Rellenar con NOP hasta el byte 510 ---
    times 510-($-$$) db 144
    dw 0xAA55