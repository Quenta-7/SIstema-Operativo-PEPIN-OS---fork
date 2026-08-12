; sched.asm - Rutina de conmutación de procesos a bajo nivel (Ensamblador)
; Capítulo XIV - Pepin OS

global do_switch

do_switch:
	; 1. Recuperar la dirección del puntero del proceso actual (*current) que se pasó en la pila
	mov esi, [esp]
	pop eax			; Saca del stack la dirección de *current

	; 2. Preparar (empujar a la pila) los registros almacenados en el PCB para su restauración posterior
	push dword [esi+4]	; eax
	push dword [esi+8]	; ecx
	push dword [esi+12]	; edx
	push dword [esi+16]	; ebx
	push dword [esi+24]	; ebp
	push dword [esi+28]	; esi
	push dword [esi+32]	; edi
	push dword [esi+48]	; ds
	push dword [esi+50]	; es
	push dword [esi+52]	; fs
	push dword [esi+54]	; gs

	; 3. Enviar EOI (End of Interrupt) al PIC maestro para permitir que sigan entrando interrupciones de reloj
	mov al, 0x20
	out 0x20, al

	; 4. Cargar el Directorio de Páginas (CR3) de la nueva tarea seleccionada
	mov eax, [esi+56]	; Registros regs.cr3 está en el desplazamiento +56 bytes en el PCB
	mov cr3, eax

	; 5. Restaurar todos los registros de propósito general y selectores de segmento de usuario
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

	; 6. Ejecutar iret para saltar a modo de usuario (Ring 3) usando los valores SS, ESP, EFLAGS, CS y EIP empujados
	iret
