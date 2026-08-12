#include <stdarg.h>

/* libc/syscalls.c — Wrappers de las Llamadas al Sistema en modo usuario.
 * Cada función de aquí es la versión "de usuario" de una syscall: carga el
 * NÚMERO de llamada en eax y los argumentos en ebx/ecx/edx, y lanza la
 * interrupción int $0x30 (el vector 0x30, enganchado en la IDT a
 * _asm_syscalls, ver idt.c / int.asm). El núcleo responde en eax. */

void console_write(char *msg)		/* sys_write: imprime una cadena. */
{
	int sys_num = 1;		/* número de la llamada. */

	asm volatile ("		   \
		mov %0, %%eax	\n \
		mov %1, %%ebx	\n \
		int $0x30"		/* eax=nº de llamada, ebx=cadena. */
		:: "g" (sys_num), "g" (msg)
	);
}

void exit(int status)			/* sys_exit: termina el proceso. */
{
	int sys_num = 2;

	asm volatile ("		   \
		mov %0, %%eax	\n \
		mov %1, %%ebx	\n \
		int $0x30"		/* ebx=código de salida. */
		:: "g" (sys_num), "g" (status)
	);
}

int open(char *file)			/* sys_open: devuelve un descriptor. */
{
	int fd;
	int sys_num = 3;

	asm volatile("			   \
		mov %1, %%eax		\n \
		mov %2, %%ebx		\n \
		int $0x30		\n \
		mov %%eax, %0"		/* el núcleo responde con el fd. */
		: "=g" (fd) 
		: "g" (sys_num), "m" (file)
	);
	
	return fd;
}

int read(int fd, char *buf, int size)	/* sys_read: lee de un descriptor. */
{
	int count;
	int sys_num = 4;

	asm volatile ("			   \
		mov %1, %%eax		\n \
		mov %2, %%ebx		\n \
		mov %3, %%ecx		\n \
		mov %4, %%edx		\n \
		int $0x30		\n \
		mov %%eax, %0"		/* devuelve el nº de bytes leídos. */
		: "=g" (count) 
		: "g" (sys_num), "g" (fd), "g" (buf), "g" (size)
	);
	
	return count;
}

void close(int fd)			/* sys_close: cierra un descriptor. */
{
	int sys_num = 5;
	asm volatile ("		   \
		mov %0, %%eax	\n \
		mov %1, %%ebx	\n \
		int $0x30"		/* ebx=descriptor a cerrar. */
		:: "g" (sys_num), "g" (fd)
	);
}

int console_read(char *buf)		/* sys_console_read: lee una línea. */
{
	int count;
	int sys_num = 6;

	asm volatile ("		   \
		mov %1, %%eax	\n \
		mov %2, %%ebx	\n \
		int $0x30	\n \
		mov %%eax, %0"		/* devuelve la longitud de la línea. */
		: "=g" (count) 
		: "g" (sys_num), "g" (buf)
	);

	return count;
}
		
void chdir(char *path)			/* sys_chdir: cambia de directorio. */
{
	int sys_num = 7;

	asm volatile ("		   \
		mov %0, %%eax	\n \
		mov %1, %%ebx	\n \
		int $0x30"		/* ebx=ruta destino. */
		:: "g" (sys_num), "g" (path)
	);
}

void pwd(char *buf)			/* sys_pwd: ruta del cwd. */
{
	int sys_num = 8;

	asm volatile ("		   \
		mov %0, %%eax	\n \
		mov %1, %%ebx	\n \
		int $0x30"		/* ebx=buffer de salida. */
		:: "g" (sys_num), "g" (buf)
	);
}
		
int exec(char *path, char *argv[])	/* sys_exec: ejecuta un programa. */
{
	int ret;
	int sys_num = 9;

	asm volatile ("		   \
		mov %1, %%eax	\n \
		mov %2, %%ebx	\n \
		mov %3, %%ecx	\n \
		int $0x30	\n \
		mov %%eax, %0"		/* devuelve el pid del hijo. */
		: "=g" (ret) 
		: "g" (sys_num), "g" (path), "g" (argv)
	);

	return ret;
}

void* sbrk(int n)			/* sys_sbrk: amplía el heap. */
{
	char *addr;
	int sys_num = 10;

	asm volatile("			   \
		mov %1, %%eax		\n \
		mov %2, %%ebx		\n \
		int $0x30		\n \
		mov %%eax, %0"		/* devuelve la dirección anterior del fin del heap. */
		: "=g" (addr) 
		: "g" (sys_num), "m" (n)
	);
	
	return addr;
}