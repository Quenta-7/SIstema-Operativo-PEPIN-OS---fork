/* ==============================================================================
 * Sistema Operativo Pepin - Capítulo XIX
 * Archivo: kern/schedule.h
 * Descripción: Declaración de las funciones del planificador de tareas y conmutación.
 * ==============================================================================
 */

#ifndef __SCHEDULE_H__
#define __SCHEDULE_H__

/*
 * Función de planificación de tareas (scheduler).
 * Selecciona el siguiente proceso listo en la tabla de procesos y desencadena
 * el cambio de contexto.
 */
void schedule(void);

/*
 * Prepara el contexto del procesador y conmuta a la tarea especificada.
 * 'pid': identificador del proceso destino.
 * 'mode': KERNELMODE o USERMODE según el origen de la interrupción.
 */
void switch_to_task(int pid, int mode);

#endif /* __SCHEDULE_H__ */
