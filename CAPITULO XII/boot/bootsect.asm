
%define    BASE    0x100  ; Dirección de segmento donde se cargará el núcleo (0x0100:0x0000 -> 0x1000 dirección física)
%define KSIZE    30       ; Número de sectores del núcleo a leer desde el disquete (30 sectores = 15 KB)

[BITS 16]   ; Directiva de NASM indicando código en modo real de 16 bits
[ORG 0x0]   ; Dirección de origen establecida en 0x0000 (cargado en 0x07C0:0x0000 por la BIOS)

jmp start   ; Salto para saltar las funciones auxiliares e ir al inicio del programa

%include "UTIL.INC" ; Incluir la función afficher
%include "GDT.INC"  ; Incluir la macro de inicialización de la GDT y la función calcadr

start:

; 1. Inicialización de los registros de segmento en 0x07C0 (segmento de arranque estándar)
    mov ax, 0x07C0
    mov ds, ax
    mov es, ax
    mov ax, 0x8000    ; Ubicar la pila en el segmento 0x8000 (puntero de pila ESP a 0xF000)
    mov ss, ax
    mov sp, 0xf000

; 2. Recuperación e identificación de la unidad de arranque (guardada por la BIOS en DL)
    mov [bootdrv], dl    

; 3. Mostrar mensaje de inicio en pantalla
    mov si, msgDebut
    call afficher

; 4. Cargar el kernel desde el disco a memoria
    xor ax, ax        ; Función 0x00 de la INT 0x13: Restablecer la controladora de disco
    int 0x13

    push es
    mov ax, BASE      ; Cargar ES con el segmento destino (0x0100)
    mov es, ax
    mov bx, 0         ; Desplazamiento de destino en ES:BX -> 0x0100:0x0000 (0x1000 física)
    
    mov ah, 2         ; Función 0x02 de la INT 0x13: Leer sectores del disco
    mov al, KSIZE     ; Leer KSIZE sectores
    mov ch, 0         ; Cilindro 0
    mov cl, 2         ; Sector inicial 2 (el sector 1 contiene el sector de arranque)
    mov dh, 0         ; Cabezal 0
    mov dl, [bootdrv] ; Unidad de arranque guardada
    int 0x13          ; Interrupción de servicios de disco de la BIOS
    pop es


; 5. Inicialización de la Tabla Global de Descriptores (GDT) temporal
    ; descInit base(32), limite(20/32), acces/type(8), flags(4/8), adresse(16)
    ; Descriptor de código: base=0, límite=4GB, lectura/ejecución privilegios=0
    descInit 0, 0xFFFFF, 10011011b, 1101b, gdt_cs
    ; Descriptor de datos: base=0, límite=4GB, lectura/escritura privilegios=0
    descInit 0, 0xFFFFF, 10010011b, 1101b, gdt_ds

; 6. Configuración del puntero GDTR (registro del puntero de la GDT)
    mov ax, gdtend    ; Calcular el límite restando la dirección final menos la inicial
    mov bx, gdt
    sub ax, bx
    mov word [gdtptr], ax

    xor eax, eax      ; Calcular la dirección lineal real de 32 bits de la estructura de la GDT
    mov  ax, ds
    mov  bx, gdt
    call calcadr      ; Retorna en ECX la dirección lineal
    mov dword [gdtptr+2], ecx

; 7. Transición al Modo Protegido de 32 bits (Modep)
    cli               ; Deshabilitar interrupciones por hardware antes del cambio de modo
    lgdt [gdtptr]     ; Cargar el registro GDTR
    mov eax, cr0
    or   ax, 1        ; Activar el bit de Modo Protegido (bit PE en CR0)
    mov cr0, eax      ; Modo protegido activado inmediatamente

    jmp next          ; Salto corto para limpiar la cola de instrucciones de 16 bits del procesador
next:
    ; Configurar todos los registros de segmento de datos con el descriptor de datos de 32 bits (0x10)
    mov ax, 0x10
    mov ds, ax
    mov fs, ax
    mov gs, ax
    mov es, ax
    mov ss, ax
    mov esp, 0x9F000  ; Inicializar el puntero de pila de 32 bits en 0x9F000    

    ; Salto largo inter-segmento para cargar CS con 0x08 (segmento código) y saltar a 0x1000 (núcleo)
    jmp dword 0x8:0x1000

end:
    jmp end           ; Bucle de seguridad en caso de fallo de retorno del núcleo


;--------------------------------------------------------------------
msgDebut db "loading kernel", 13, 10, 0

; Estructura física de la GDT del sector de arranque
gdt:
gdt_null:
    dw 0, 0, 0, 0
gdt_cs:
    dw 0, 0, 0, 0
gdt_ds:
    dw 0, 0, 0, 0
gdtend:

gdtptr:
    dw    0x0000    ; Límite de la GDT
    dd    0         ; Dirección base de la GDT

bootdrv: db 0       ; Identificador de unidad de disquete guardada

;--------------------------------------------------------------------
;; NOP (instrucciones vacías) de relleno hasta alcanzar el byte 510
times 510-($-$$) db 144
dw 0xAA55           ; Firma de arranque requerida por la BIOS (bytes 511 y 512)
