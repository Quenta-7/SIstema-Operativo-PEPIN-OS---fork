; sched.asm - Conmutación de contexto a bajo nivel (Assembly)
; Capítulo XV - PEPIN OS

global do_switch

do_switch:
	; 1. Recuperar la dirección de la estructura de proceso *current
	mov esi, [esp]
	pop eax			; Limpiar la dirección de *current de la pila

	; 2. Preparar los registros en la pila en el orden inverso en que serán restaurados.
	push dword [esi+4]	; eax (offset 4)
	push dword [esi+8]	; ecx (offset 8)
	push dword [esi+12]	; edx (offset 12)
	push dword [esi+16]	; ebx (offset 16)
	push dword [esi+24]	; ebp (offset 24)
	push dword [esi+28]	; esi (offset 28)
	push dword [esi+32]	; edi (offset 32)
	push dword [esi+48]	; ds (offset 48)
	push dword [esi+50]	; es (offset 50)
	push dword [esi+52]	; fs (offset 52)
	push dword [esi+54]	; gs (offset 54)

	; 3. Enviar la señal EOI al PIC para reactivar las interrupciones de reloj
	mov al, 0x20
	out 0x20, al

	; 4. Cargar el Directorio de Páginas (CR3) propio de la nueva tarea
	mov eax, [esi+56]   ; cr3 (offset 56)
	mov cr3, eax

	; 5. Cargar todos los registros desde la pila
	pop gs
	pop fs
	pop es
	pop ds
	pop edi
	pop esi
	pop ebp
	pop ebx
	pop edx
	pop ecx
	pop eax

	; 6. Retornar al proceso usando la instrucción IRET
	iret
