; ============================================================
; bootsect.asm — Sector de arranque del sistema (Capítulo X)
; Carga el kernel en memoria, configura una GDT temporal de 16 bits,
; activa el modo protegido y salta al punto de entrada del kernel.
; ============================================================

%define BASE    0x100      ; Segmento base donde se cargará el kernel (0x100 * 16 = 0x1000)
%define KSIZE   30         ; Tamaño del kernel a leer desde el disco (30 sectores × 512 bytes = 15 KB)

[BITS 16]                  ; Indica al ensamblador que genere código de 16 bits (Modo Real)
[ORG 0x0]                  ; Offset de origen inicial (0x0 dentro del segmento)

jmp start                  ; Salta a la etiqueta 'start' para iniciar la ejecución

%include "UTIL.INC"        ; Incluye funciones útiles de impresión y cálculo de direcciones
%include "GDT.INC"         ; Incluye macros para la inicialización de descriptores GDT

start:

; Inicialización de registros de segmento en 0x07C0 (dirección de carga del bootloader por la BIOS)
    mov ax, 0x07C0
    mov ds, ax             ; Segmento de datos en 0x07C0
    mov es, ax             ; Segmento extra en 0x07C0
    mov ax, 0x8000         ; Segmento de pila temporal en 0x8000
    mov ss, ax
    mov sp, 0xf000         ; Dirección del puntero de pila (ESP = 0x8F000)

; Recuperación y almacenamiento de la unidad de arranque (guardada por la BIOS en DL)
    mov [bootdrv], dl    

; Muestra mensaje de carga inicial en la pantalla usando la BIOS
    mov si, msgDebut
    call afficher          ; Llama a la función 'afficher' para imprimir "loading kernel"

; Carga el núcleo (kernel) desde el disquete floppy
    xor ax, ax             ; Función 0 de int 0x13: Restablece el controlador de disquete
    int 0x13

    push es                ; Salva ES
    mov ax, BASE           ; Carga el segmento base del kernel (0x100)
    mov es, ax             ; Establece ES al segmento de destino (0x100)
    mov bx, 0              ; Dirección de offset destino ES:BX (0x0100:0x0000 -> 0x1000 física)
    
    mov ah, 2              ; Función 2 de int 0x13: Leer sectores del disco
    mov al, KSIZE          ; Número de sectores a leer (30 sectores)
    mov ch, 0              ; Número de cilindro / pista (0)
    mov cl, 2              ; Número de sector inicial (sector 2, el 1 es el bootloader)
    mov dh, 0              ; Número de cabeza / cara (0)
    mov dl, [bootdrv]      ; Unidad de disco origen (recuperada de la BIOS)
    int 0x13               ; Interrupción de E/S de disco de la BIOS
    pop es                 ; Restaura ES


; Inicialización de la GDT temporal
    ; descInit base(32), limite(20/32), acces/type(8), flags(4/8), adresse(16)
    ; Descriptor de código: base=0, límite=4GB, acceso=ejecución/lectura, granularidad página
    descInit 0, 0xFFFFF, 10011011b, 1101b, gdt_cs
    ; Descriptor de datos: base=0, límite=4GB, acceso=lectura/escritura, granularidad página
    descInit 0, 0xFFFFF, 10010011b, 1101b, gdt_ds

; Inicialización del puntero del registro GDTR (gdtptr)
    mov ax, gdtend         ; Calcula el límite de la GDT (gdtend - gdt)
    mov bx, gdt
    sub ax, bx             ; AX contiene el tamaño de la GDT en bytes
    mov word [gdtptr], ax  ; Guarda el límite de la GDT

    xor eax, eax           ; Calcula la dirección física de la GDT
    mov  ax, ds            ; Segmento actual
    mov  bx, gdt           ; Desplazamiento de la GDT
    call calcadr           ; Calcula dirección de 32 bits en ECX
    mov dword [gdtptr+2], ecx ; Guarda la dirección física base en gdtptr

; Transición al Modo Protegido (32 bits)
    cli                    ; Deshabilita las interrupciones del modo real
    lgdt [gdtptr]          ; Carga el registro GDTR
    mov eax, cr0
    or   ax, 1             ; Activa el bit PE (Protection Enable, bit 0) en CR0
    mov cr0, eax           ; Escribe en CR0 activando el modo protegido

    jmp next               ; Salto inmediato para limpiar el pipeline de la CPU
next:
    mov ax, 0x10           ; Selector de segmento de datos (0x10 = descriptor de datos kernel)
    mov ds, ax             ; Recarga los selectores de datos
    mov fs, ax
    mov gs, ax
    mov es, ax
    mov ss, ax             ; Recarga el selector de segmento de pila
    mov esp, 0x9F000       ; Establece el nuevo puntero de pila en modo protegido (0x9F000)

    jmp dword 0x8:0x1000   ; Salto lejano (far jump) al segmento de código (0x08)
                           ; y dirección física del kernel (0x1000). Salta a _start() en C.

end:
    jmp end                ; Bucle de detención de seguridad en caso de fallo


;--------------------------------------------------------------------
msgDebut db "loading kernel", 13, 10, 0   ; Mensaje de carga finalizado en nulo

gdt:
gdt_null:
    dw 0, 0, 0, 0         ; Descriptor nulo obligatorio
gdt_cs:
    dw 0, 0, 0, 0         ; Reserva para descriptor de código
gdt_ds:
    dw 0, 0, 0, 0         ; Reserva para descriptor de datos
gdtend:

gdtptr:
    dw    0x0000           ; Espacio para límite de GDT
    dd    0                ; Espacio para base física de GDT

bootdrv: db 0             ; Guarda la unidad de disco de arranque

;--------------------------------------------------------------------
;; Relleno con NOPs (0x90 / 144) hasta completar 510 bytes
times 510-($-$$) db 144
dw 0xAA55                 ; Firma de sector de arranque obligatorio (55AAh)


