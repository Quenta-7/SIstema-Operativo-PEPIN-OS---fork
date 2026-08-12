# ==============================================================================
# Sistema Operativo Pepin - Capítulo XIX
# Archivo: Makefile (Raíz del Capítulo XIX)
# Descripción: Makefile principal para coordinar la compilación del kernel
#              y la limpieza de archivos de construcción en la carpeta 'kern'.
# ==============================================================================

# Nombre del ejecutable del kernel
OBJ=kernel 

# Regla principal por defecto
all: $(OBJ) 

# Regla para delegar la compilación al Makefile del directorio 'kern'
kernel: 
	make -C kern

# Regla para limpiar archivos generados de compilación y logs
clean:
	rm -f $(OBJ) *.o bochs.log
	make -C kern clean
