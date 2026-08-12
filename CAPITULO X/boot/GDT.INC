
;--------------------------------------------------------------------
; calcadr
; Propósito: Calcula la dirección lineal de 32 bits a partir de
; un segmento de 16 bits y un desplazamiento (offset) de 16 bits.
; Entrada:
;    ax -> Segmento (modo real)
;    bx -> Desplazamiento (offset)
; Salida:
;    ecx -> Dirección lineal de 32 bits calculada (segmento * 16 + offset)
; Modifica: Parte alta de EBX (debido a operaciones de 32 bits)
;--------------------------------------------------------------------
calcadr:
    xor ecx, ecx         ; Limpia ECX
    mov cx, ax           ; Carga el segmento en CX
    shl ecx, 4           ; Desplaza ECX 4 bits a la izquierda (segmento * 16)
    and ebx, 0x0000FFFF  ; Asegura que la parte alta de EBX esté limpia (solo offset de 16 bits)
    add ecx, ebx         ; Suma el offset a la base desplazada
    ret                  ; Retorna de la subrutina
;--------------------------------------------------------------------


;--------------------------------------------------------------------
; descInit
; Macro para inicializar un descriptor de segmento de GDT en modo real de 16 bits.
; Parámetros:
;   %1 -> Base (dirección física de 32 bits)
;   %2 -> Límite (tamaño de 20 bits)
;   %3 -> Acceso (byte de propiedades de 8 bits)
;   %4 -> Flags (atributos altos de 4/8 bits)
;   %5 -> Dirección destino en memoria del descriptor (16 bits)
;--------------------------------------------------------------------
%macro descInit    5
    push eax             ; Guarda EAX
; Base del segmento:
    mov eax, %1          ; EAX contiene la dirección base física
    mov word [%5+2], ax  ; Escribe los bits 0..15 de la base (en offset + 2)
    shr eax, 16
    mov byte [%5+4], al  ; Escribe los bits 16..23 de la base (en offset + 4)
    shr eax, 8
    mov byte [%5+7], al  ; Escribe los bits 24..31 de la base (en offset + 7)
; Límite del segmento:
    mov eax, %2          ; EAX contiene el límite del segmento
    and eax, 0x000FFFFF  ; Asegura que solo se usen 20 bits de límite
    mov word [%5], ax    ; Escribe los bits 0..15 del límite (en offset + 0)
    shr eax, 16          ; Coloca los bits 16..19 en el nibble inferior
    mov byte [%5+6], 0   ; Inicializa a 0 el byte de flags y límite superior (offset + 6)
    or  [%5+6], al       ; Escribe los bits 16..19 del límite en el byte
; Flags:
    mov al, %4           ; Carga el valor de flags
    and al, 0x0F         ; Máscara para obtener solo los 4 bits inferiores de flags
    shl al, 4            ; Los desplaza al nibble superior (bits 4..7)
    or [%5+6], al        ; Combina los flags con los bits de límite superior en offset + 6
; Acceso:
    mov byte [%5+5], %3  ; Escribe el byte de acceso en offset + 5
    pop eax              ; Restaura EAX
%endmacro
;--------------------------------------------------------------------


