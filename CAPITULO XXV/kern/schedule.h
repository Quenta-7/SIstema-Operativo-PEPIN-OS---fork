/* schedule.h — API del planificador (scheduler) de tareas.
 * schedule(): lo invoca el reloj (isr_clock_int) y decide qué proceso pasa a
 * tener la CPU aplicando un round-robin simple.
 * switch_to_task(): prepara y desencadena realmente la conmutación de
 * contexto hacia un proceso dado, a través de do_switch() (sched.asm). */
void schedule(void);
void switch_to_task(int, int);