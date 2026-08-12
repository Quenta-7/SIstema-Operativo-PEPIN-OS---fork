
%define    BASE    0x100    ; Dirección de segmento donde se cargará el núcleo (0x100:0 = 0x1000 física)
%define KSIZE    30         ; Cantidad de sectores (512 bytes c/u) que ocupa el núcleo en el disco

[BITS 16]                   ; Instrucciones de 16 bits (Modo Real)
[ORG 0x0]                   ; El origen es 0 relativo al segmento actual (0x07C0)

jmp start                   ; Salto al inicio del código para saltar las inclusiones

%include "UTIL.INC"         ; Funciones de ayuda (imprimir, etc.)
%include "GDT.INC"          ; Macros para definir la Tabla de Descriptores Globales

start:

; --- Inicialización de los registros de segmento ---
; El BIOS carga este código en la dirección física 0x7C00.
; Usamos el segmento 0x07C0 porque 0x07C0 * 16 + 0 = 0x7C00.
    mov ax, 0x07C0
    mov ds, ax              ; DS = Segmento de Datos
    mov es, ax              ; ES = Segmento Extra
    
; --- Configuración de la pila (Stack) ---
; Colocamos la pila en una zona segura de la memoria convencional (0x8000:0xF000 = 0x8F000 física).
; Esta zona está libre y lejos de donde cargaremos el núcleo (0x1000).
    mov ax, 0x8000
    mov ss, ax
    mov sp, 0xf000

; --- Guardar la unidad de arranque ---
; El BIOS nos entrega en DL el índice del disco (0x00 floppy, 0x80 HDD).
    mov [bootdrv], dl    

; --- Mostrar mensaje de inicio ---
    mov si, msgDebut
    call afficher           ; Función de impresión definida en UTIL.INC

; --- Cargar el núcleo (Kernel) desde el disco ---
; Reiniciamos el controlador de disco (interrupción 0x13, función 0).
    xor ax, ax
    int 0x13

; Cargamos el Kernel en la dirección BASE (0x100:0x0000 = 0x1000 física).
; Elegimos 0x1000 porque es una dirección estándar baja después de la tabla de interrupciones (IVT).
    push es
    mov ax, BASE
    mov es, ax
    mov bx, 0               ; Offset 0
    
    mov ah, 2               ; Función 2: Leer sectores
    mov al, KSIZE           ; Cantidad de sectores (30)
    mov ch, 0               ; Cilindro 0
    mov cl, 2               ; Empezar en el sector 2 (el sector 1 es el bootloader)
    mov dh, 0               ; Cabeza 0
    mov dl, [bootdrv]
    int 0x13                ; Ejecutar lectura
    pop es

; --- Configuración de la GDT (Global Descriptor Table) ---
; Definimos cómo se verá la memoria en Modo Protegido.
; Cada descriptor tiene: Base(32bit), Límite(20bit), Acceso(8bit), Flags(4bit), Dirección variable(16bit).
    descInit 0, 0xFFFFF, 10011011b, 1101b, gdt_cs ; Segmento de Código: Base 0, Límite 4GB
    descInit 0, 0xFFFFF, 10010011b, 1101b, gdt_ds ; Segmento de Datos: Base 0, Límite 4GB

; --- Preparar el puntero para la GDT (GDTR) ---
; El registro GDTR necesita el tamaño de la tabla y su dirección física lineal.
    mov ax, gdtend
    mov bx, gdt
    sub ax, bx              ; ax = tamaño de la GDT en bytes
    mov word [gdtptr], ax

    xor eax, eax
    mov  ax, ds
    mov  bx, gdt
    call calcadr            ; Calcula la dirección física real (32 bits) de 'gdt'
    mov dword [gdtptr+2], ecx

; --- Paso al Modo Protegido ---
    cli                     ; Deshabilitar interrupciones (crucial antes del cambio)
    lgdt [gdtptr]           ; Cargar la GDT en el procesador
    
    mov eax, cr0
    or   ax, 1              ; Activar el Bit 0 (PE - Protection Enable) de CR0
    mov cr0, eax

    jmp next                ; Salto para limpiar el pipeline de instrucciones
next:
; --- Configuración de registros en Modo Protegido ---
; Ahora los registros de segmento son "selectores". 
; 0x10 (16 decimal) es el desplazamiento del descriptor de datos en la GDT.
    mov ax, 0x10
    mov ds, ax
    mov fs, ax
    mov gs, ax
    mov es, ax
    mov ss, ax
    mov esp, 0x9F000        ; Pila en 0x9F000 (justo debajo del área de video BIOS)

; --- Salto al Kernel en Modo Protegido ---
; 0x08 es el selector del segmento de código (primer descriptor después del nulo).
; 0x1000 es la dirección donde cargamos el código del núcleo.
    jmp dword 0x8:0x1000

end:
    jmp end


; --- Datos y Estructuras ---
msgDebut db "loading kernel", 13, 10, 0

gdt:
gdt_null:                   ; Descriptor nulo obligatorio
    dw 0, 0, 0, 0
gdt_cs:                     ; Espacio para descriptor de código
    dw 0, 0, 0, 0
gdt_ds:                     ; Espacio para descriptor de datos
    dw 0, 0, 0, 0
gdtend:

gdtptr:
    dw    0x0000            ; Límite de la GDT
    dd    0                 ; Dirección base de la GDT (32 bits)

bootdrv: db 0

; --- Firma de Arranque ---
times 510-($-$$) db 144     ; Rellenar con NOPs (0x90/144) hasta el byte 510
dw 0xAA55                   ; Firma mágica que indica al BIOS que este sector es arrancable
