/* libc.h — Mini biblioteca estándar de usuario: funciones de memoria y de
 * cadenas que los programas usan. Implementada en libc/libc.c. */
void *memcpy(char*, char*, int);
int strlen (char*);
int strcpy (char*, char*);
int strncpy (char*, char*, int);
int strcmp (char*, char*);
int strncmp (char*, char*, int);
void itoa(char*, unsigned long int, int);
int sprintf(char*, const char*, ...);