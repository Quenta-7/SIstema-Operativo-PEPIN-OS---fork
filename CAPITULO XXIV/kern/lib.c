/* lib.c — Implementación de la mini-biblioteca C del núcleo.
   Como el kernel vuela "sin sistema operativo" (freestanding), definimos
   aquí las operaciones de memoria y cadenas que usaremos en TODO el resto del
   capítulo XXIV (copias de archivos, nombres de rutas, formateo de mensajes, ...). */

void *memcpy(char* dst, char* src, int n)   /* Copia n bytes de src a dst. */
 {
	char *p = dst;               /* Guardamos la dirección inicial (a devolver). */
	while (n--)                  /* Mientras queden bytes... */
		*dst++ = *src++;      /* ...copia oj byte de src a dst y avanza ambos. */
	return p;                    /* Devolvemos el puntero al inicio del destino. */
}

int strcpy(char *dst, char *src)     /* Copia una cadena terminada en '\0'. */
{
	int i = 0;
	while (src[i]) {             /* Mientras el carácter no sea el final... */
		dst[i] = src[i];     /* ...copia el carácter a dst. */
		i++;
	}
	dst[i] = '\0';               /* Cierra dst con el carácter nulo. */
	return i;                    /* Longitud de la cadena. */
}

int strcmp(char *dst, char *src)     /* Compara dos cadenas. */
{
	int i = 0;
	while ((dst[i] == src[i])) { /* Mientras los caracteres coincidan... */
		if (src[i++] == 0)   /* ...y llegamos al final de src, */
			return 0;        /* las cadenas son iguales -> 0. */
	}
	return 1;                    /* Se diferencian en algún sitio -> 1. */
}

int strlen(char *s)                  /* Longitud de la cadena s. */
{
	int i = 0;
	while (*s++)                 /* Avanza hasta el '\0' final... */
		i++;                 /* ...contando caracteres. */
	return i;
}

void itoa(char *buf, unsigned long int n, int base)  /* Convierte entero a texto.
	Emite dígitos de menor a mayor peso y luego los ordena (invierte). */
{
	unsigned long int tmp;
	int i, j;

	tmp = n;
	i = 0;

	do {                         /* Bucle que genera al menos un dígito. */
		tmp = n % base;                  /* Dio encontrar el dígito más bajo. */
		buf[i++] = (tmp < 10) ? (tmp + '0') : (tmp + 'a' - 10);
		                             /* Si <10 -> '0'..'9'; si no -> 'a'.. */
	} while (n /= base);         /* Dividimos por la base y seguimos. */
	buf[i--] = 0;                /* Terminador nulo; i apunta al último dígito. */

	for (j = 0; j < i; j++, i--) {  /* Invertimos: los dígitos se habían generado */
		tmp = buf[j];            /*  al revés (unidades primero). Los damos la vuelta. */
		buf[j] = buf[i];
		buf[i] = tmp;
	}
}