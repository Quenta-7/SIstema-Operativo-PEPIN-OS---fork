/* process.h - Estructuras y definiciones para la gestión de procesos */

#include "types.h"

/* Estructura del Bloque de Control de Procesos (PCB) */
struct process {
	unsigned int pid; /* Identificador único del proceso */

	/* Registro de estado y contexto del proceso guardado al suspenderlo */
	struct {
		u32 eax, ecx, edx, ebx;
		u32 esp, ebp, esi, edi;
		u32 eip, eflags;
		u32 cs:16, ss:16, ds:16, es:16, fs:16, gs:16;
		u32 cr3;
	} regs __attribute__ ((packed));
} __attribute__ ((packed));

#ifdef __PLIST__
struct process p_list[32];       /* Lista global de procesos del sistema */
struct process *current = 0;     /* Puntero al proceso actualmente en ejecución */
int n_proc = 0;                  /* Número de procesos activos */
#else
extern struct process p_list[];
extern struct process *current;
extern int n_proc;
#endif

void load_task(u32 *, u32 *, unsigned int);
