/* lib.h - Prototipos de funciones auxiliares del kernel y formato de salida */

void *memcpy(char *dst, char *src, int n);
int strlen(char *s);
void itoa(char *buf, unsigned long int n, int base);
void printk(char *fmt, ...);
