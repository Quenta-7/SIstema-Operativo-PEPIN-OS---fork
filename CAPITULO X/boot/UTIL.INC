;---------------------------------------------------------
; Synopsis:	Muestra una cadena de caracteres terminada en nulo (0x0)
; Entrada:	ds:si -> Puntero a la cadena a mostrar en pantalla
;---------------------------------------------------------
afficher:
	push ax              ; Guarda AX en la pila
	push bx              ; Guarda BX en la pila
.debut:
	lodsb		         ; Carga el byte en [DS:SI] en AL e incrementa SI
	cmp al,0	         ; ¿Es el fin de la cadena (carácter nulo 0)?
	jz .fin              ; Si es 0, salta al final de la rutina
	mov ah,0x0E	         ; Función 0x0E de int 0x10 del BIOS: Escribir carácter en modo teletipo
	mov bx,0x07	         ; BH = 0 (página de video 0), BL = 0x07 (atributo gris/blanco normal)
	int 0x10             ; Llama a la interrupción de video del BIOS
	jmp .debut           ; Bucle para procesar el siguiente carácter

.fin:
	pop bx               ; Restaura BX
	pop ax               ; Restaura AX
	ret                  ; Retorna de la subrutina
