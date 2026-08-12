; ==============================================================================
; Sistema Operativo Pepin - Capítulo XIX
; Archivo: kern/sched.asm
; Descripción: Función en ensamblador do_switch() encargada de efectuar la
;              conmutación física de contexto entre procesos.
;              Carga los registros guardados en el PCB (*current), actualiza el
;              directorio de páginas (CR3) y ejecuta iret.
; ==============================================================================

global do_switch

; ------------------------------------------------------------------------------
; Rutina do_switch: Efectúa la conmutación al nuevo proceso apuntado por 'current'.
; ------------------------------------------------------------------------------
do_switch:
	; Recupera la dirección de *current empilada en la pila del kernel
	mov esi, [esp]
	pop eax			; Desempila la dirección de @current

	; Preparar los registros del nuevo proceso empilándolos temporalmente
	push dword [esi+4]	; Guardar EAX
	push dword [esi+8]	; Guardar ECX
	push dword [esi+12]	; Guardar EDX
	push dword [esi+16]	; Guardar EBX
	push dword [esi+24]	; Guardar EBP
	push dword [esi+28]	; Guardar ESI
	push dword [esi+32]	; Guardar EDI
	push dword [esi+48]	; Guardar DS
	push dword [esi+50]	; Guardar ES
	push dword [esi+52]	; Guardar FS
	push dword [esi+54]	; Guardar GS

	; Enviar orden EOI (End Of Interrupt) al controlador PIC
	mov al, 0x20
	out 0x20, al

	; Cargar el directorio de páginas del nuevo proceso en CR3
	mov eax, [esi+56]
	mov cr3, eax

	; Cargar los registros en el nuevo contexto del procesador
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

	; Conmutar ejecución al proceso mediante iret
	iret
