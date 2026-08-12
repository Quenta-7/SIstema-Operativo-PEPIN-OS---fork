/* lib.h — Prototipos de la mini-biblioteca C escrita para el núcleo.
   Pépin no puede usar la libc estándar (es un kernel freestanding), así que
   implementa sus propias funciones de memoria/cadenas/formato. */

void *memcpy(void *, void *, int);   /* Copia n bytes de origen a destino. */
int strcpy(char *, char *);          /* Copia una cadena (hasta el '\0'). */
int strcmp(char *, char *);          /* Compara dos cadenas, devuelve 0 si son iguales. */
int strlen(char *);                  /* Devuelve la longitud de la cadena. */
void itoa(char *, long int, int);    /* Convierte un entero a su texto en una base. */
void printk(char *, ...);            /* printf del kernel (variables argumentos) - imprime a pantalla. */