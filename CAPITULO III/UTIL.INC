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
