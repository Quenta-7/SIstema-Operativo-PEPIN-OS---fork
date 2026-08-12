/* ============================================================
 * kernel.c — Punto de entrada del núcleo (Capítulo X)
 * Inicializa el hardware y lanza la primera tarea en modo usuario (ring 3)
 * ============================================================ */

#include "types.h"    /* Tipos básicos: u8, u16, u32, uchar */
#include "lib.h"      /* Función memcpy para copiar bloques de memoria */
#include "gdt.h"      /* GDT, TSS y descriptores de segmento */
#include "screen.h"   /* Funciones de pantalla: print, putcar, hide_cursor */
#include "io.h"       /* Acceso a puertos de E/S: inb, outb */
#include "idt.h"      /* IDT y descriptores de interrupción */

/* Declaración adelantada: init_pic() está definida en pic.c */
void init_pic(void);

/* Declaración adelantada de la función principal */
int main(void);

/* ============================================================
 * _start — Punto de entrada real del kernel
 * Es llamado directamente por el bootloader (bootsect.asm)
 * en modo protegido de 32 bits con paginación desactivada
 * ============================================================ */
void _start(void)
{
    /* kY = 16: la pantalla VGA tiene 25 filas; empezamos en la fila 16
     * para dejar espacio al mensaje del bootloader en las filas 0-15 */
    kY = 16;

    /* kattr = 0x0E: color de texto amarillo (0E) sobre fondo negro (00)
     * Formato del byte de atributo VGA: [fondo(4 bits) | texto(4 bits)]
     * 0x0E = 0000 1110 → fondo negro, texto amarillo */
    kattr = 0x0E;

    /* Inicializa la Tabla de Descriptores de Interrupciones (IDT)
     * Configura los 255 vectores de interrupción: excepciones del CPU,
     * IRQs del hardware y el vector de syscall (int 0x30) */
    init_idt();
    print("kernel : idt loaded\n");

    /* Inicializa el Controlador Programable de Interrupciones (PIC 8259A)
     * Configura los dos PICs (maestro y esclavo) y habilita IRQ0 (reloj)
     * e IRQ1 (teclado). Remapea los vectores a 0x20-0x2F (evita conflicto
     * con las excepciones del CPU que usan 0x00-0x1F) */
    init_pic();
    print("kernel : pic configured\n");

    /* Inicializa la Tabla Global de Descriptores (GDT)
     * Crea los descriptores de segmento para:
     *   - Código kernel  (ring 0, selector 0x08)
     *   - Datos kernel   (ring 0, selector 0x10)
     *   - Pila kernel    (ring 0, selector 0x18)
     *   - Código usuario (ring 3, selector 0x23)
     *   - Datos usuario  (ring 3, selector 0x2B)
     *   - Pila usuario   (ring 3, selector 0x33)
     *   - TSS            (selector 0x38) */
    init_gdt();
    print("kernel : gdt loaded\n");

    /* Carga el registro TR (Task Register) con el selector 0x38
     * El TR apunta al TSS en la GDT. La CPU usa el TSS automáticamente
     * al recibir una interrupción en ring 3: lee esp0/ss0 del TSS para
     * cambiar a la pila de kernel antes de ejecutar el manejador */
    asm("   movw $0x38, %ax \n \
            ltr %ax");
    print("kernel : tr loaded\n");

    /* Carga el selector de segmento de pila de kernel (0x18) en SS
     * y establece ESP en 0x20000 (inicio de la pila del kernel)
     * 0x20000 = 128 KB: zona de memoria física reservada para la pila */
    asm("   movw $0x18, %ax \n \
                movw %ax, %ss \n \
                movl $0x20000, %esp");

    /* Llama a la función principal del kernel */
    main();
}

/* ============================================================
 * task1 — Primera tarea de usuario (corre en ring 3)
 * Esta función es copiada a la dirección física 0x30000
 * y ejecutada desde la dirección virtual 0x30000 en ring 3
 * ============================================================ */
void task1(void)
{
    /* Bucle infinito: la tarea simplemente espera interrupciones.
     * El reloj (IRQ0) genera un '.' cada ~100 ticks.
     * El teclado (IRQ1) imprime las teclas presionadas */
    while (1);
    return; /* Nunca se alcanza esta línea */
}

/* ============================================================
 * main — Función principal del kernel
 * Prepara el entorno de usuario y salta a ring 3
 * ============================================================ */
int main(void)
{
    /* Oculta el cursor parpadeante del terminal VGA */
    hide_cursor();

    /* Copia el código de task1() a la dirección física 0x30000
     * 0x30000 = 196 KB: zona reservada para el código de la tarea usuario
     * Se copian 100 bytes (suficiente para el código de task1) */
    memcpy((char*) 0x30000, &task1, 100);

    /* Cambia el color a azul brillante (0x47) para el mensaje de transición
     * 0x47 = 0100 0111 → fondo azul (4), texto blanco brillante (7) */
    kattr = 0x47;
    print("Switching to user task (ring3 mode)\n");

    /* Restaura color blanco sobre negro (0x07) para la tarea usuario */
    kattr = 0x07;

    /* Prepara el stack para la instrucción IRET que saltará a ring 3
     *
     * IRET espera en el stack (de arriba a abajo):
     *   [ESP+16]  SS    → 0x33 (selector segmento pila usuario, ring 3)
     *   [ESP+12]  ESP   → 0x30000 (puntero de pila del proceso usuario)
     *   [ESP+8]   EFLAGS → con bit IF=1 (interrupciones habilitadas)
     *   [ESP+4]   CS    → 0x23 (selector segmento código usuario, ring 3)
     *   [ESP+0]   EIP   → 0x0   (offset dentro del segmento de código)
     *
     * Los selectores terminan en b11 (RPL=3) para indicar ring 3:
     *   0x23 = 0010 0011 → entrada 4 de la GDT, RPL=3 → código usuario
     *   0x2B = 0010 1011 → entrada 5 de la GDT, RPL=3 → datos usuario
     *   0x33 = 0011 0011 → entrada 6 de la GDT, RPL=3 → pila usuario
     */
    asm("   cli \n \
            push $0x33 \n \
            push $0x30000 \n \
            pushfl \n \
            popl %%eax \n \
            orl $0x200, %%eax \n \
            and $0xFFFFBFFF, %%eax \n \
            push %%eax \n \
            push $0x23 \n \
            push $0x0 \n \
            movl $0x20000, %0 \n \
            movw $0x2B, %%ax \n \
            movw %%ax, %%ds \n \
            iret": "=m"(default_tss.esp0):);
    /*
     * cli              → Deshabilita interrupciones temporalmente
     * push $0x33       → SS de usuario (selector ring 3 para pila)
     * push $0x30000    → ESP de usuario: pila empieza en 0x30000
     * pushfl/popl/orl  → Lee EFLAGS, activa bit IF (bit 9 = interrupciones ON)
     * and $0xFFFFBFFF  → Limpia bit NT (bit 14) para evitar comportamiento de tarea
     * push %%eax       → EFLAGS modificado en el stack
     * push $0x23       → CS de usuario (selector ring 3 para código)
     * push $0x0        → EIP = 0x0 (inicio del segmento de código en 0x30000)
     * movl $0x20000,%0 → Guarda la dirección de pila kernel en default_tss.esp0
     *                    para que la CPU sepa dónde cambiar de pila al recibir
     *                    una interrupción desde ring 3
     * movw $0x2B,%%ax  → Carga selector de datos usuario (ring 3)
     * movw %%ax,%%ds   → Actualiza DS al segmento de datos de usuario
     * iret             → Retorno de interrupción: consume el stack preparado
     *                    y salta a ring 3 (CS:EIP = 0x23:0x0 → 0x30000)
     */

    /* Si iret falla, el sistema imprime error y se detiene */
    print("Critical error, halting system\n");
    asm("hlt"); /* Detiene el CPU */
}
