
extern void scrollup(unsigned int);
extern void print(char *);

extern char kY;
extern char kattr;

void _start(void)
{
	kY = 18;
	kattr = 0x5E; /* Fondo gris, texto amarillo */
	print("un mensaje\n");

	kattr = 0x4E; /* Fondo rojo, texto amarillo */
	print("otro mensaje\n");

	scrollup(2);

	while (1);
}
