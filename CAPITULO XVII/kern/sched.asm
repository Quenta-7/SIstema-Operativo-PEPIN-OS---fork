; sched.asm - Conmutación de contexto a bajo nivel (Assembly)
; Capítulo XVI - PEPIN OS

global do_switch

do_switch:
	; 1. Recuperar la dirección de la estructura de proceso *current
	; El puntero al proceso destino fue empujado en la pila por switch_to_task
	mov esi, [esp]
	pop eax			; Limpiar la dirección de *current de la pila

	; 2. Preparar los registros en la pila en el orden inverso en que serán restaurados.
	; Se accede a los miembros de la estructura 'regs' del proceso mediante desplazamientos fijos.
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

	; 3. Enviar la señal EOI (End of Interrupt) al controlador de interrupciones (PIC)
	; Esto permite que el temporizador siga lanzando interrupciones tras la conmutación
	mov al, 0x20
	out 0x20, al

	; 4. Cargar el Directorio de Páginas (CR3) propio de la nueva tarea
	; Esto realiza el cambio de espacio de direcciones virtuales al instante.
	mov eax, [esi+56]   ; cr3 (offset 56)
	mov cr3, eax

	; 5. Cargar todos los registros desde la pila que preparamos en el paso 2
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

	; 6. Retornar al proceso usando la instrucción IRET.
	; IRET restaura automáticamente: EIP, CS, EFLAGS (y SS:ESP si vuelve a Ring 3)
	iret

section .note.GNU-stack noalloc noexec nowrite progbits

