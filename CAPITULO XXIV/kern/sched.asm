; sched.asm — conmutación de contexto entre procesos (context switch).
; Implementa do_switch(), que se invoca desde schedule.c para pasarle el
; testigo a la CPU a otra tarea: restaura los registros y el espacio de
; direcciones de una tarea previamente "congelada" y regresa en su punto
; exacto mediante iret.
;
; La estructura de tarea (struct process, en process.h) guarda en sus primeros
; campos el contexto: eip en +0, eax +4, ecx +8, edx +12, ebx +16, ebp +24,
; esi +28, edi +32, y los selectores ds +48, es +50, fs +52, gs +54; y la
; página del directorio (pd / cr3) en +56.

global do_switch

do_switch:
	; recupera el puntero al bloque de contexto de la nueva tarea.
	mov esi, [esp]		; leer la dirección (arg) que quedó en la pila...
	pop eax			; ...y la sacamos a eax: @ de la estructura guardada.

	; preparation de los registros: los "empuja" sobre la pila, desde la
	; estructura guardada (ofset +4...), para luego restaurarlos en orden.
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

	; rearma el PIC (envía EOI) para no dejar la interrupción pendiente.
	mov al, 0x20
	out 0x20, al

	; carga el directorio de páginas (espacio de direcciones) de la tarea.
	mov eax, [esi+56]
	mov cr3, eax

	; ahora recobra los registros de propósito general y de segmento.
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

	; y regresa: iret desapila (eip, cs, eflags, esp, ss) en la "es" de la
	; tarea restaurada, y así el procesador sigue corriendo donde se quedó.
	iret