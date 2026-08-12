/* syscalls.h — API de llamadas al sistema (la interfaz que usan los
 * programas de usuario para pedir servicios al núcleo). Cada prototipo
 * corresponde a una syscall real: terminar (exit), abrir un archivo (open),
 * ampliar memoria (sbrk), ejecutar un programa (exec) y leer una línea de
 * teclado (console_read). El despachador también atiende la escritura, chdir,
 * pwd, read y close (en syscalls.c). */

void sys_exit(int);
int sys_open(char*);
char* sys_sbrk(int);
int sys_exec(char *, char **);
int sys_console_read(char*);
int sys_wait(int*);
void sys_sigreturn(void);