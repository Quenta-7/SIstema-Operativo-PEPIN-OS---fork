#include "types.h"
#include "gdt.h"
#include "screen.h"

/*
 * do_syscalls — Despachador de llamadas al sistema (Syscalls) en modo kernel.
 * Parámetro:
 *   sys_num: Número de syscall solicitado.
 *
 * Explicación detallada del stack frame con EBP:
 * Cuando se invoca "int 0x30", la CPU cambia de nivel de privilegio y guarda
 * el estado del proceso de usuario en la pila de kernel.
 * Luego, la macro SAVE_REGS en int.asm empuja otros registros.
 * Cuando entra a do_syscalls, el stack frame referenciado por EBP contiene:
 *   EBP + 0  --> EBP anterior (guardado por el prólogo de la función)
 *   EBP + 4  --> Dirección de retorno a _asm_syscalls
 *   EBP + 8  --> Parámetro sys_num (EAX empujado justo antes del call)
 *   EBP + 12 --> GS (salvado por SAVE_REGS)
 *   EBP + 16 --> FS (salvado por SAVE_REGS)
 *   EBP + 20 --> ES (salvado por SAVE_REGS)
 *   EBP + 24 --> DS (salvado por SAVE_REGS, selector de datos del usuario)
 *   EBP + 28 --> EDI (salvado por pushad)
 *   EBP + 32 --> ESI (salvado por pushad)
 *   EBP + 36 --> EBP (salvado por pushad)
 *   EBP + 40 --> ESP (salvado por pushad)
 *   EBP + 44 --> EBX (salvado por pushad, contiene la dirección virtual del buffer de mensaje del usuario)
 */
void do_syscalls(int sys_num)
{
	u16 ds_select;
	u32 ds_base;
	struct gdtdesc *ds;
	uchar *message;

	/* Syscall 1: Imprimir mensaje del usuario */
	if (sys_num == 1) {
		/* Obtiene el puntero al mensaje (EBX, en EBP + 44) y el selector de datos (DS, en EBP + 24)
		 * directamente de la pila de la interrupción */
		asm("	mov 44(%%ebp), %%eax	\n \
			mov %%eax, %0		\n \
			mov 24(%%ebp), %%ax	\n \
			mov %%ax, %1" : "=m"(message), "=m"(ds_select) : );

		/* Obtiene el descriptor de segmento DS del usuario en la GDT base usando el selector */
		ds = (struct gdtdesc *) (GDTBASE + (ds_select & 0xF8));
		
		/* Reconstruye la dirección física base de 32 bits a partir de los campos del descriptor */
		ds_base = ds->base0_15 + (ds->base16_23 << 16) + (ds->base24_31 << 24);

		/* Imprime la cadena sumando la base física del segmento de usuario y la dirección offset */
		print((char*) (ds_base + message));
	} else {
		print("syscall\n");
	}

	return;
}

