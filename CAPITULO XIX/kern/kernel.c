/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/kernel.c
 * Descripción: Función principal kmain() del kernel. Inicializa GDT, IDT, PIC,
 *              TSS, Paginación, Proceso 0, tareas de prueba y realiza pruebas
 *              de lectura del sistema de archivos Ext2 en el disco duro.
 * ==============================================================================
 */

#include "types.h"      // Definición de tipos de datos básicos (u8, u16, u32, etc.)
#include "lib.h"        // Funciones básicas de la biblioteca del kernel (printk, memset, etc.)
#include "gdt.h"        // Manejo de la Tabla Global de Descriptores (GDT)
#include "screen.h"     // Funciones para escribir en pantalla
#include "io.h"         // Funciones de entrada/salida (puertos de E/S)
#include "idt.h"        // Manejo de la Tabla de Descriptores de Interrupciones (IDT)
#include "mm.h"         // Administración de memoria y paginación
#include "process.h"    // Gestión de procesos y tareas
#include "boot.h"       // Información proporcionada por el cargador de arranque
#include "disk.h"       // Funciones para acceso al disco
#include "kmalloc.h"    // Asignación dinámica de memoria del kernel
#include "ext2.h"       // Funciones para trabajar con el sistema de archivos EXT2


/*
 * Muestra el mensaje "OK" en color verde para indicar que
 * una etapa de la inicialización terminó correctamente.
 */
void ok_msg(void)
{
    /* Posicionar el cursor en la columna 40 */
    kX = 40;

    /* Cambiar el color del texto a verde */
    kattr = 0x0A;

    /* Mostrar el mensaje */
    printk("OK\n");

    /* Restaurar el color normal */
    kattr = 0x07;
}


/*
 * Primera tarea de prueba.
 * Envía continuamente el texto "task1" al kernel mediante
 * una llamada al sistema (interrupción 0x30).
 */
void task1(void)
{
    /* Dirección de memoria donde se almacenará el mensaje */
    char *msg = (char *)0x40001000;

    int i;

    /* Construir el mensaje carácter por carácter */
    msg[0] = 't';
    msg[1] = 'a';
    msg[2] = 's';
    msg[3] = 'k';
    msg[4] = '1';
    msg[5] = '\n';
    msg[6] = 0;     // Fin de cadena

    /* Bucle infinito */
    while (1)
    {
        /*
         * EBX = dirección del mensaje
         * EAX = número de llamada al sistema (1)
         * int 0x30 = invocar el servicio del kernel
         */
        asm("mov %0, %%ebx; mov $0x01, %%eax; int $0x30"
            :
            : "m"(msg));

        /* Pequeña espera para que el mensaje no aparezca demasiado rápido */
        for (i = 0; i < 1000000; i++);
    }

    /* Nunca debería llegar aquí */
    return;
}


/*
 * Segunda tarea de prueba.
 * Funciona igual que task1(), pero envía el mensaje "task2".
 */
void task2(void)
{
    char *msg = (char *)0x40001000;

    int i;

    /* Construcción del mensaje */
    msg[0] = 't';
    msg[1] = 'a';
    msg[2] = 's';
    msg[3] = 'k';
    msg[4] = '2';
    msg[5] = '\n';
    msg[6] = 0;

    while (1)
    {
        asm("mov %0, %%ebx; mov $0x01, %%eax; int $0x30"
            :
            : "m"(msg));

        /* Retardo artificial */
        for (i = 0; i < 1000000; i++);
    }

    return;     /* Nunca debería ejecutarse */
}


/*
 * Función principal del kernel.
 * Se ejecuta inmediatamente después de que el cargador de
 * arranque (GRUB) transfiere el control al sistema operativo.
 */
void kmain(struct multiboot_info *mbi)
{
    /* Mensaje inicial */
    printk("Pepin is booting...\n");

    /* Mostrar la memoria RAM detectada por GRUB */
    printk("RAM detected : %uk (lower), %uk (upper)\n",
           mbi->low_mem,
           mbi->high_mem);

    /* Deshabilitar interrupciones durante la inicialización */
    cli;


    /*********************************************************
     * Inicialización de la GDT
     *********************************************************/
    printk("Loading GDT");

    /* Crear y cargar la Tabla Global de Descriptores */
    init_gdt();

    /*
     * Cambiar el segmento de pila (SS)
     * y establecer la pila del kernel (ESP).
     */
    asm(
        "movw $0x18, %%ax \n"
        "movw %%ax, %%ss \n"
        "movl %0, %%esp"
        :
        : "i"(KERN_STACK));

    ok_msg();


    /*********************************************************
     * Inicialización de la IDT
     *********************************************************/
    printk("Loading IDT");

    /* Crear y cargar la Tabla de Interrupciones */
    init_idt();

    ok_msg();


    /*********************************************************
     * Configuración del PIC
     *********************************************************/
    printk("Configure PIC");

    /* Configurar el controlador programable de interrupciones */
    init_pic();

    ok_msg();


    /*********************************************************
     * Cargar el Task Register
     *********************************************************/
    printk("Loading Task Register");

    /*
     * Cargar el registro TR con el selector 0x38,
     * correspondiente al TSS.
     */
    asm("movw $0x38, %ax; ltr %ax");

    ok_msg();


    /*********************************************************
     * Inicializar la memoria virtual
     *********************************************************/
    printk("Enabling paging");

    /*
     * Configurar la paginación utilizando la memoria
     * detectada por GRUB.
     */
    init_mm(mbi->high_mem);

    ok_msg();


    /*********************************************************
     * Inicialización del primer proceso del kernel
     *********************************************************/

    /* El proceso actual será el proceso 0 */
    current = &p_list[0];

    /* Identificador del proceso */
    current->pid = 0;

    /* Estado: activo */
    current->state = 1;

    /* Directorio de páginas que utilizará */
    current->regs.cr3 = (u32)pd0;


    /*********************************************************
     * Crear dos tareas de usuario
     *********************************************************/

    /* Crear la tarea task1 */
    load_task((char *)&task1, 0x2000);

    /* Crear la tarea task2 */
    load_task((char *)&task2, 0x2000);


    /*********************************************************
     * Prueba del sistema de archivos EXT2
     *********************************************************/
    {
        char *mmap;
        int i;

        struct disk *hd;
        struct ext2_inode *inode;

        /* Título en otro color */
        kattr = 0x47;
        printk("\nTesting Ext2\n");
        kattr = 0x07;


        /*
         * Obtener la información del disco.
         *
         * Esta función:
         * - Reserva memoria para la estructura disk.
         * - Lee el superbloque.
         * - Lee la tabla de descriptores de grupo.
         */
        hd = ext2_get_disk_info(0);


        /******************************************************
         * Mostrar información del primer grupo de bloques
         ******************************************************/
        kattr = 0x0E;
        printk("Group descriptor info for group[0]:\n");
        kattr = 0x07;

        printk("free blocks: %d, free inodes: %d\n",
               hd->gd[0].bg_free_blocks_count,
               hd->gd[0].bg_free_inodes_count);


        /******************************************************
         * Leer un inodo específico
         ******************************************************/

        kattr = 0x0E;
        printk("Infos about inode 14:\n");
        kattr = 0x07;

        /*
         * Leer el inodo número 14 del sistema EXT2.
         */
        inode = ext2_read_inode(hd, 14);


        /*
         * Mostrar información del inodo:
         * - permisos
         * - propietario
         * - grupo
         * - tamaño
         * - cantidad de enlaces
         */
        printk(
            "i_mode: %4x, i_uid: %d, i_gid: %d, i_size:%d, i_links_count:%d\n",
            inode->i_mode,
            inode->i_uid,
            inode->i_gid,
            inode->i_size,
            inode->i_links_count);


        /******************************************************
         * Leer el contenido del archivo asociado al inodo
         ******************************************************/

        kattr = 0x0E;
        printk("File content (inode 14) :\n");
        kattr = 0x07;

        /*
         * Leer completamente el archivo en memoria.
         * La función devuelve un puntero al contenido.
         */
        mmap = ext2_read_file(hd, inode);


        /*
         * Recorrer todos los bytes del archivo
         * y mostrarlos en pantalla.
         */
        for (i = 0; i < inode->i_size; i++)
            putcar(mmap[i]);

        printk("\n");


        /******************************************************
         * Finalizar la ejecución
         ******************************************************/

        /* Ocultar el cursor */
        hide_cursor();

        /*
         * Detener el procesador.
         * El sistema permanecerá detenido hasta una interrupción.
         */
        asm("hlt");
    }
}