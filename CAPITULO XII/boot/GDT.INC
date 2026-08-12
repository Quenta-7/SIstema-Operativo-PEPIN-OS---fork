;--------------------------------------------------------------------
; calcadr
; Entrada:
;    ax -> Registro de segmento (16 bits)
;    bx -> Registro de desplazamiento / offset (16 bits)
; Salida:
;    ecx -> Dirección lineal de 32 bits resultante (segmento * 16 + offset)
; Modifica: La parte alta de EBX es limpiada
;--------------------------------------------------------------------
calcadr:
    xor ecx, ecx       ; Limpiar el registro ECX
    mov cx, ax         ; Mover el segmento de 16 bits a CX
    shl ecx, 4         ; Multiplicar por 16 (desplazar 4 bits a la izquierda en modo real)
    and ebx, 0x0000FFFF ; Asegurar que solo conservamos los 16 bits bajos del offset
    add ecx, ebx       ; Sumar el offset para obtener la dirección lineal completa
    ret
;--------------------------------------------------------------------


;--------------------------------------------------------------------
; descInit - Macro para inicializar un descriptor de segmento de GDT
; Argumentos:
;    1: Dirección base de 32 bits (base)
;    2: Límite del segmento (limite, hasta 20 bits)
;    3: Derechos de acceso (acces, 8 bits)
;    4: Banderas adicionales (flags, 4 bits superiores)
;    5: Dirección de memoria destino del descriptor (adresse, 16 bits offset de memoria)
;--------------------------------------------------------------------
%macro descInit    5    ; base(32), limite(20/32), acces(8), flags(4/8), adresse(32)
    push eax
; 1. Escribir la Dirección Base en el descriptor:
    mov eax, %1
    mov word [%5+2], ax  ; Base bits 0..15 en los bytes 2 y 3 del descriptor
    shr eax, 16
    mov byte [%5+4], al  ; Base bits 16..23 en el byte 4 del descriptor
    shr eax, 8
    mov byte [%5+7], al  ; Base bits 24..31 en el byte 7 del descriptor
    
; 2. Escribir el Límite en el descriptor:
    mov eax, %2
    and eax, 0x000FFFFF  ; Forzar el límite a un máximo de 20 bits
    mov word [%5], ax    ; Límite bits 0..15 en los bytes 0 y 1 del descriptor
    shr eax, 16          ; Colocar los bits de límite 16..19 en la parte baja de AL
    mov byte [%5+6], 0   ; Limpiar el byte 6 del descriptor (límite 16..19 + flags)
    or  [%5+6], al       ; Escribir los bits de límite 16..19 en el byte 6
    
; 3. Escribir las Banderas (Flags) en el descriptor:
    mov al, %4
    and al, 0x0F         ; Conservar sólo los 4 bits inferiores
    shl al, 4            ; Desplazarlos a la parte alta del nibble
    or [%5+6], al        ; Combinarlos en el byte 6 del descriptor
    
; 4. Escribir el byte de Acceso en el descriptor:
    mov byte [%5+5], %3  ; Escribir los derechos de acceso en el byte 5 del descriptor
    pop eax
%endmacro
;--------------------------------------------------------------------
