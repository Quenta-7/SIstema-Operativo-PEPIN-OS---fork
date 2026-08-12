#include "libc/libc.h"
#include "libc/syscalls.h"
#include "libc/malloc.h"
#include "dir.h"

#define PROMPT	"minishell> "

void sigtrap(void)
{
	console_write("signal trapped\n");
}

int main(void)
{
	struct directory_entry *dir;
	char buf[512], out[512]; 
	char *beg_p, *end_p;
	int fd, count;
	int status, pid;
	int i, num;

	sigaction(10, &sigtrap);

	num = 0;
	while(1) {
		num++;
		sprintf(out, "%d:%s", num, PROMPT);
		console_write(out);
		// console_write(PROMPT);

		for(i=0;i<512;i++)
			buf[i]=0;

		console_read(buf);

		beg_p = buf;
		while (*beg_p == ' ' || *beg_p == '\t')		/* enleve les blancs */
			beg_p++;

		/* exit */
		if (strncmp("exit", beg_p, 4) == 0) {
			exit(0);
		}

		/* ls */
		else if (strncmp("ls", beg_p, 2) == 0) {
			fd = open(".");
			count = read(fd, buf, sizeof(buf));
			dir = (struct directory_entry*) buf;

			while(count>0 && dir->inode) {
				memcpy(out, &dir->name, dir->name_len);
				out[dir->name_len] = 0;
				
				console_write(out);
				console_write("\n");

				count -= dir->rec_len;
				dir = (struct directory_entry*) ((char*) dir + dir->rec_len);
			}
			close(fd);
		}

		/* cd */
		else if (strncmp("cd", beg_p, 2) == 0) {
			beg_p += 2;
			while (*beg_p == ' ' || *beg_p == '\t') 
				beg_p++;

			end_p = beg_p;
	       		while (*end_p && *end_p != '\n' && *end_p != ' ' && *end_p != '\t') 
				end_p++;
			*end_p = 0;

			chdir(beg_p);
		}

		/* pwd */
		else if (strncmp("pwd", beg_p, 3) == 0) {
			pwd(buf);
			console_write(buf);
			console_write("\n");
		}

		/* help */
		else if (strncmp("help", beg_p, 4) == 0) {
			console_write("usage:\n\tcd\n\tcat\n\texit\n\tls\n\tpwd\n");
		}

		/* cat (incluido en el shell): abre el archivo y lo imprime. */
		else if (strncmp("cat ", beg_p, 4) == 0) {
			char *p, *fname;

			p = beg_p + 4;
			while (*p == ' ' || *p == '\t')
				p++;
			fname = p;
			while (*p && *p != '\n' && *p != ' ' && *p != '\t')
				p++;
			*p = 0;

			if (-1 == (fd = open(fname))) {
				sprintf(out, "error: open %s failed\n", fname);
				console_write(out);
			} else {
				do {
					count = read(fd, out, sizeof(out));
					if (count <= 0)
						break;
					out[count] = 0;
					console_write(out);
				} while (1);
				close(fd);
			}
		}

		/* exec command */
		else {
			/* Tokenizacion sobre un buffer de pila (sin malloc, evita
			 * colisiones de bloques del heap) */
			char *tokens[8];
			char tbuf[8][32];
			int na = 0;
			int j;

			end_p = beg_p;
			while (na < 7) {
				while (*end_p == ' ' || *end_p == '\t')
					end_p++;
				if (!*end_p || *end_p == '\n')
					break;
				beg_p = end_p;
				while (*end_p && *end_p != '\n' && *end_p != ' ' && *end_p != '\t')
					end_p++;
				{
					int l = end_p - beg_p;
					if (l > 31) l = 31;
					for (j = 0; j < l; j++)
						tbuf[na][j] = beg_p[j];
					tbuf[na][l] = 0;
					tokens[na] = &tbuf[na][0];
					na++;
				}
			}
			tokens[na] = 0;

			if (na >= 1) {
				pid = exec(tokens[0], tokens);

				if (pid > 0) {
					sprintf(out, "shell: hijo creado [%d]\n", pid);
					console_write(out);
					pid = wait(&status);
				}
			}
		}
	}

	exit(0);

	return 0;
}

