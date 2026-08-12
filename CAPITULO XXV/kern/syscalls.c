#include "types.h"
#include "list.h"
#include "lib.h"
#include "io.h"
#include "process.h"
#include "kmalloc.h"
#include "mm.h"
#include "schedule.h"
#include "file.h"
#include "syscalls.h"
#include "console.h"
#include "signal.h"

/* syscalls.c — Despachador de llamadas al sistema ("syscalls").
 * El núcleo ofrece a los programas de usuario servicios como imprimir en
 * consola, terminar, abrir/leer/cerrar archivos, cambiar de directorio,
 * ejecutar, asignar más memoria, etc. El usuario invoca la interrupción
 * correspondiente (ver int.asm _asm_syscalls) dejando el NÚMERO de syscall en
 * eax y los argumentos en ebx/ecx/edx. do_syscalls() atiende el servicio y
 * deja el resultado en stack_ptr[14] (que es donde el proceso lo recupera en
 * eax al volver). */

void do_syscalls(int sys_num)
{
	u32 *stack_ptr;		/* reflejo de los registros guardados por la interrupción. */

	/* 
	 * stack_ptr apunta a los registros que dejó la interrupción del teclado.
	 * Los argumentos llegan en: ebx, ecx, edx, esi, edi.
	 * El código de RETORNO se transmitirá en %eax <-> stack_ptr[14]. */
	asm("mov %%ebp, %0": "=m"(stack_ptr):);

	/* sys_write (1): imprimir en consola una cadena del usuario */
	if (sys_num == 1) {
		char *u_str;
		int i;

		asm("mov %%ebx, %0": "=m"(u_str):);	/* ebx = dirección de la cadena. */
		for (i = 0; i < 100000; i++);	/* pequeña temporización. */

		cli;				/* desactiva interrupciones... */
		printk(u_str);			/* ...escribe la cadena... */
		sti;				/* ...y las vuelve a activar. */
	}

	/* sys_exit (2): termina el proceso actual */
	else if (sys_num == 2) {
		int status;

		cli;
		asm("mov %%ebx, %0": "=m"(status):);	/* ebx = código de salida. */
		sys_exit(status);
	}

	/* sys_open (3): abre un archivo y devuelve su descriptor (fd) */
	else if (sys_num == 3) {
		char *path;

		cli;
		asm("mov %%ebx, %0": "=m"(path):);	/* ebx = ruta del archivo. */
		stack_ptr[14] = sys_open(path);		/* deja el fd en eax. */
	}

	/* sys_read (4): leer 'bufsize' bytes del descriptor fd */
	else if (sys_num == 4) {
		char *u_buf;		/* buffer de entrada del usuario. */
		u32 fd;
		u32 bufsize;
		struct open_file *of;

		asm("	mov %%ebx, %0;	\
			mov %%ecx, %1;	\
			mov %%edx, %2": "=m"(fd), "=m"(u_buf), "=m"(bufsize):);
		/* ebx=fd, ecx=buffer usuario, edx=tamaño. */

		//// printk("DEBUG: sys_read(): reading %d bytes on fd %d\n", bufsize, fd);

		of = current->fd;			/* recorre los ficheros abiertos... */
		while (fd) {				/* ...hasta el que toca por su número: */
			of = of->next;
			if (of == 0) {
				printk ("ERROR: sys_read(): invalid file descriptor\n");
				stack_ptr[14] = -1;
				return;
			}
			fd--;
		}

		/* Limita la lectura para no pasarse del final del archivo */
		if ((of->ptr + bufsize) > of->file->inode->i_size)
			bufsize = of->file->inode->i_size - of->ptr;

		memcpy(u_buf, (char *) (of->file->mmap + of->ptr), bufsize);	/* copia los datos al usuario. */
		of->ptr += bufsize;			/* avanza el puntero de lectura. */

		stack_ptr[14] = bufsize;		/* devuelve el nº de bytes leídos. */
	}

	/* sys_close (5): cerrar un archivo */
	else if (sys_num == 5) {
		u32 fd;
		struct open_file *of;

		asm("mov %%ebx, %0": "=m"(fd):);	/* ebx = descriptor a cerrar. */

		//// printk("DEBUG: sys_close(): process[%d] closing fd %d\n", current->pid, fd);

		of = current->fd;			/* localiza el open_file (mismo recorrido): */
		while (fd) {
			of = of->next;
			if (of == 0) {
				printk("ERROR: sys_close(): invalid file descriptor\n");
				return;
			}
			fd--;
		}

		kfree(of->file->mmap);			/* suelta el buffer del archivo... */
		of->file->mmap = 0;
		of->file = 0;				/* ...y desenlaza el descriptor. */
		of->ptr = 0;
	}

	/* sys_console_read (6): leer una línea escrita en el teclado */
	else if (sys_num == 6) {
		char *u_buf;			/* buffer de entrada del usuario. */

		asm("mov %%ebx, %0": "=m"(u_buf):);	/* ebx = buffer donde dejar la línea. */

		stack_ptr[14] = sys_console_read(u_buf);	/* -> eax (cuando se pulsa Intro). */
	}

	/* sys_chdir (7): cambiar el directorio de trabajo del proceso */
	else if (sys_num == 7) {
		char *path;
		struct file *fp;

		asm("mov %%ebx, %0": "=m"(path):);	/* ebx = ruta destino. */

		if (!(fp = path_to_file(path))) {	/* resuelve la ruta: */
			printk("can't chdir to %s\n", path);
			return;				/* no existe. */
		}

		if (!fp->inode)				/* lee el inodo bajo demanda... */
			fp->inode = ext2_read_inode(fp->disk, fp->inum);

		if (!is_directory(fp)) {		/* tiene que ser un directorio: */
			printk("%s is not a directory\n", path);
			return;
		}

		current->pwd = fp;			/* y se fija como cwd. */
		//// printk("DEBUG: sys_chdir() to %s\n", current->pwd->name);
	}


	/* sys_pwd (8): devuelve la ruta completa del directorio de trabajo */
	else if (sys_num == 8) {
		char *u_buf;
		int sz;
		struct file *fp;

		asm("mov %%ebx, %0": "=m"(u_buf):);	/* ebx = buffer de destino. */

		if (current->pwd == f_root) {		/* en la raíz "/": */
			u_buf[0] = '/';
			u_buf[1] = 0;
			return;
		}

		fp = current->pwd;
		sz = strlen(fp->name) + 1;
		while (fp->parent != f_root) {		/* mide la longitud total acumulada... */
			fp = fp->parent;
			sz += (strlen(fp->name) + 1);
		}

		fp = current->pwd;
		u_buf[sz] = 0;				/* y terminal. */

		while (sz > 0) {			/* reconstruye la cadena: */
			memcpy(u_buf + sz - strlen(fp->name), fp->name,		/* cuadra el búfer... */
			       strlen(fp->name));
			sz -= (strlen(fp->name) + 1);
			u_buf[sz] = '/';				/* con revés (estilo "/a/b/c"). */
			fp = fp->parent;
		}

		//// printk("DEBUG: sys_pwd(): %s\n", current->pwd->name);
	}

	/* sys_exec (9): sustituye el programa del proceso por el indicado */
	else if (sys_num == 9) {
		char *path;
		char **argv;

		asm("	mov %%ebx, %0	\n \
			mov %%ecx, %1": "=m"(path), "=m"(argv) :);
		/* ebx=path, ecx=argv. */

		stack_ptr[14] = sys_exec(path, argv);	/* -> eax. */
	}

	/* sys_sbrk (10): ampliar el heap del proceso (B) */
	else if (sys_num == 10) {
		int  size;

		asm("mov %%ebx, %0": "=m"(size):);	/* ebx = bytes a aumentar. */
		stack_ptr[14] = (u32) sys_sbrk(size);	/* -> eax (nueva cima del heap). */
	}

	/* sys_wait (11): esperar a que muera un hijo */
	else if (sys_num == 11) {
		int *status;

		asm("mov %%ebx, %0": "=m"(status):);
		stack_ptr[14] = sys_wait(status);
	}

	/* sys_kill (12): enviar una señal a un proceso */
	else if (sys_num == 12) {
		int pid, sig;

		cli;
		asm("	mov %%ebx, %0	\n \
			mov %%ecx, %1"
			: "=m"(pid), "=m"(sig) :);

		printk("DEBUG: sys_kill(): sending signal %d to process %d\n", sig, pid);

		if (p_list[pid].state > 0) {
			set_signal(&p_list[pid].signal, sig);
			stack_ptr[14] = 0;
		}
		else 
			stack_ptr[14] = -1;
	}

	/* sys_sigaction (13): instalar un manejador de señal */
	else if (sys_num == 13) {
		char *fn;
		int sig;

		cli;
		asm("	mov %%ebx, %0	\n \
			mov %%ecx, %1"
			: "=m"(sig), "=m"(fn) :);

		printk("DEBUG: sys_sigaction(): senal %d capturada en %p por el proceso %d\n", 
			sig, fn, current->pid);
		
		if (sig < 32)
			current->sigfn[sig] = fn;

		stack_ptr[14] = 0;
	}

	/* sys_sigreturn (14): volver del manejador de señal */
	else if (sys_num == 14) {
		cli;
		sys_sigreturn();
	}

	/* debug (100): volcar registros */
	else if (sys_num == 100) {
		u32 *pa;
		asm("mov %%ebp, %0": "=m"(pa):);
		printk("eax: %p ecx: %p edx: %p ebx: %p\n", pa[12], pa[11], pa[10], pa[9]);
		printk("ds: %p esi: %p edi: %p\n", pa[4], pa[6], pa[5]);
		printk("ss: %p ebp: %p esp: %p\n", pa[17], pa[7], pa[16]);
		printk("cs: %p eip: %p\n", pa[14], pa[13]);
	}

	else
		printk("unknown syscall %d\n", sys_num);	/* syscall no reconocida. */

	sti;

	return;
}