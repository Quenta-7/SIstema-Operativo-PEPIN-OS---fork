;---------------------------------------------------------
; Sinopsis:	Muestra una cadena de caracteres terminada en 0x0 (ASCIIZ)
; Entrada:	ds:si -> apunta a la cadena a mostrar
;---------------------------------------------------------
afficher:
	push ax
	push bx
.debut:
	lodsb		; Carga el byte apuntado por ds:si en AL e incrementa SI (ds:si -> al)
	cmp al,0	; ¿Es el fin de la cadena (carácter nulo 0)?
	jz .fin     ; Si es cero, terminar
	mov ah,0x0E	; Llamar al servicio 0x0E de la INT 0x10 del BIOS (escribir carácter en modo teletipo)
	mov bx,0x07	; bh -> página 0, bl -> color gris claro sobre fondo negro (atributo)
	int 0x10    ; Interrupción de video del BIOS
        jmp .debut  ; Repetir el bucle para el siguiente carácter

.fin:
	pop bx
	pop ax
	ret
