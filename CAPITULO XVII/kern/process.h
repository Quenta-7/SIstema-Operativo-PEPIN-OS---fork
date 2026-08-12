#include "types.h"

#define KERNELMODE 0  /* Indica que el proceso fue interrumpido mientras estaba en Ring 0 (syscall) */
#define USERMODE   1  /* Indica que el proceso fue interrumpido mientras estaba en Ring 3 (usuario) */

/* Estructura que representa el Bloque de Control de Proceso (PCB) */
struct process {
	unsigned int pid; /* Identificador único del proceso (Process ID) */

	/* Estructura para almacenar los registros de la CPU durante un cambio de contexto */
	struct {
		u32 eax, ecx, edx, ebx;
		u32 esp, ebp, esi, edi;
		u32 eip, eflags;
		u32 cs:16, ss:16, ds:16, es:16, fs:16, gs:16;
		u32 cr3; /* Dirección física del Directorio de Páginas propio del proceso */
	} regs __attribute__ ((packed));

	/* Estructura que almacena la pila de kernel exclusiva de este proceso (TSS.esp0/ss0) */
	struct {
		u32 esp0; /* Dirección de la pila de kernel */
		u16 ss0;  /* Segmento de la pila de kernel */
	} kstack __attribute__ ((packed));

} __attribute__ ((packed));

#ifdef __PLIST__
struct process p_list[32];   /* Tabla global de procesos (soporta hasta 32 procesos) */
struct process *current = 0; /* Puntero al proceso que se está ejecutando actualmente */
int n_proc = 0;              /* Contador de procesos registrados en el sistema */
#else
	extern struct process p_list[];
	extern struct process *current;
	extern int n_proc;
#endif

void load_task(u32 *, u32 *, unsigned int);
