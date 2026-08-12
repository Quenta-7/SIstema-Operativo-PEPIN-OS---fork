; ============================================================
; int.asm — Stubs de interrupción en ensamblador (Capítulo X)
; Estos stubs salvan el estado completo del CPU antes de llamar
; a los manejadores en C, y lo restauran al retornar.
; ============================================================

; Importa los manejadores C definidos en interrupt.c
extern isr_default_int, isr_GP_exc, isr_clock_int, isr_kbd_int

; Exporta los puntos de entrada para que idt.c pueda registrarlos en la IDT
global _asm_default_int, _asm_exc_GP, _asm_irq_0, _asm_irq_1

; ============================================================
; Macro SAVE_REGS — Salva el estado completo del CPU en la pila
; Se usa al inicio de cada manejador de interrupción.
;
; pushad empuja (en orden): EAX, ECX, EDX, EBX, ESP original, EBP, ESI, EDI
; Los registros de segmento se salvan individualmente.
; Se carga DS=0x10 (segmento de datos del kernel) para que el
; manejador en C pueda acceder a la memoria del kernel correctamente.
; ============================================================
%macro SAVE_REGS 0
    pushad       ; Salva todos los registros de propósito general (8 registros × 4 bytes)
    push ds      ; Salva el registro de segmento de datos
    push es      ; Salva el registro de segmento extra
    push fs      ; Salva el registro de segmento FS
    push gs      ; Salva el registro de segmento GS
    push ebx     ; EBX temporal para cargar DS sin perderlo
    mov bx, 0x10 ; 0x10 = selector del segmento de datos del kernel (entrada 2 × 8 en GDT)
    mov ds, bx   ; Carga el segmento de datos del kernel en DS
    pop ebx      ; Restaura EBX
%endmacro

; ============================================================
; Macro RESTORE_REGS — Restaura el estado del CPU desde la pila
; Se usa al final de cada manejador, antes del IRET.
; El orden es el inverso exacto de SAVE_REGS.
; ============================================================
%macro RESTORE_REGS 0
    pop gs       ; Restaura GS
    pop fs       ; Restaura FS
    pop es       ; Restaura ES
    pop ds       ; Restaura DS (vuelve al segmento del proceso interrumpido)
    popad        ; Restaura todos los registros de propósito general
%endmacro

; ============================================================
; _asm_default_int — Stub para interrupciones no configuradas
; Llama a isr_default_int() en C y envía EOI (End of Interrupt)
; al PIC maestro para permitir futuras interrupciones.
; ============================================================
_asm_default_int:
    SAVE_REGS              ; Salva el estado del CPU
    call isr_default_int   ; Llama al manejador C (imprime "interrupt")
    mov al, 0x20           ; Código de EOI (End of Interrupt) = 0x20
    out 0x20, al           ; Envía EOI al PIC maestro (puerto 0x20)
    RESTORE_REGS           ; Restaura el estado del CPU
    iret                   ; Retorno de interrupción: restaura CS:EIP y EFLAGS

; ============================================================
; _asm_exc_GP — Stub para la excepción #GP (vector 13)
; General Protection Fault: la CPU empuja un código de error en la pila
; antes de transferir el control aquí.
; ============================================================
_asm_exc_GP:
    SAVE_REGS              ; Salva el estado del CPU
    call isr_GP_exc        ; Llama al manejador C (imprime "#GP fault" y cuelga)
    RESTORE_REGS           ; (Nunca se alcanza si isr_GP_exc hace while(1))
    add esp, 4             ; Descarta el código de error que #GP dejó en la pila
    iret                   ; Retorno de interrupción

; ============================================================
; _asm_irq_0 — Stub para IRQ 0 (temporizador del sistema, vector 32)
; El PIC 8253 genera esta interrupción ~100 veces por segundo.
; ============================================================
_asm_irq_0:
    SAVE_REGS              ; Salva el estado del CPU
    call isr_clock_int     ; Llama al manejador C (incrementa ticks, imprime '.')
    mov al, 0x20           ; Código EOI
    out 0x20, al           ; Confirma al PIC maestro que se procesó la interrupción
    RESTORE_REGS           ; Restaura el estado del CPU
    iret                   ; Vuelve al código interrumpido (puede ser ring 3)

; ============================================================
; _asm_irq_1 — Stub para IRQ 1 (teclado PS/2, vector 33)
; El controlador 8042 genera esta interrupción al presionar/soltar una tecla.
; ============================================================
_asm_irq_1:
    SAVE_REGS              ; Salva el estado del CPU
    call isr_kbd_int       ; Llama al manejador C (lee scancode e imprime carácter)
    mov al, 0x20           ; Código EOI
    out 0x20, al           ; Confirma al PIC maestro
    RESTORE_REGS           ; Restaura el estado del CPU
    iret                   ; Vuelve al código interrumpido
