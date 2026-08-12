/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/process.h
 * Descripción: Estructuras de datos para el Bloque de Control de Proceso (PCB),
 *              modos de ejecución y prototipos de la tabla de procesos.
 * ==============================================================================
 */

#ifndef __PROCESS_H__
#define __PROCESS_H__

#include "types.h"

/* Modos de ejecución del procesador */
#define KERNELMODE 0    /* Ejecución en Anillo 0 (Kernel) */
#define USERMODE   1    /* Ejecución en Anillo 3 (Usuario) */

/* Número máximo de procesos soportados simultáneamente */
#define MAXPID	32

/*
 * Estructura de Control del Proceso (PCB).
 * Almacena los registros, estado de pila, directorio de páginas y contexto.
 */
struct process {
	int pid;        /* Identificador de proceso */

	/* Registros del procesador preservados durante conmutación */
	struct {
		u32 eax, ecx, edx, ebx;
		u32 esp, ebp, esi, edi;
		u32 eip, eflags;
		u32 cs:16, ss:16, ds:16, es:16, fs:16, gs:16;
		u32 cr3;    /* Dirección física del directorio de páginas */
	} regs __attribute__ ((packed));

	/* Pila en nivel de kernel (Anillo 0) para interrupciones / syscalls */
	struct {
		u32 esp0;
		u16 ss0;
	} kstack __attribute__ ((packed));

	/* 
	 * ATENCIÓN: No agregar campos por encima de este límite sin actualizar
	 * la rutina en ensamblador do_switch() que efectúa la conmutación de tarea.
	 */

	/* Puntero al directorio de páginas del proceso */
	struct page_directory *pd;

	/* Lista de páginas físicas reservadas para la imagen ejecutable */
	struct page_list *pglist;

	int state;		/* Estado del proceso: 0 no usado, 1 listo/ejecutando, 2 dormido */

} __attribute__ ((packed));


#ifdef __PLIST__

struct process p_list[MAXPID + 1];  /* Tabla global de procesos */
struct process *current = 0;        /* Puntero al proceso actualmente en ejecución */
int n_proc = 0;                     /* Conteo de procesos activos */

#else

extern struct process p_list[];
extern struct process *current;
extern int n_proc;

#endif

/* Carga una tarea o ejecutable en memoria a partir de una función/binario */
int load_task(char *fn, u32 code_size);

/* Función principal del planificador de tareas (Round-Robin) */
void schedule(void);

/* Prepara y conmuta al proceso indicado */
void switch_to_task(int pid, int mode);

#endif /* __PROCESS_H__ */
