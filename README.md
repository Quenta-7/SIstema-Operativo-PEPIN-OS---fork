# PEPIN — Sistema Operativo Educativo

![UNSAAC](logounsaac%20(1).png)

`PEPIN` es un **sistema operativo educativo** desarrollado incrementalmente siguiendo el
tutorial *"Réaliser son propre système d'exploitation"* de Michel Izzan, como parte del
curso de **Sistemas Operativos (2026-I)**.

El proyecto construye un núcleo propio desde cero, incorporando características clásicas
de sistemas operativos modernos: paginación, planificación de procesos, señales, sistemas
de archivos, intérpretes de comandos y más.

## Integrantes

- Quentasi Juachin, Jose Francisco
- Ramos Aguirre, Luis Alejandro
- Ramos Alata, Hernan Washington
- Vitorino Marin, Efrain

**Docente:** Edwin Carrasco Poblete

## Estructura del repositorio

El trabajo está organizado por capítulos, cada uno como una iteración sobre el núcleo:

| Carpeta | Tema |
|---|---|
| `CAPITULO II` – `CAPITULO XXV` | Código fuente del núcleo y avances por capítulo |
| `DOCUMENTACION_CAP_*.md` | Informes técnicos en Markdown por capítulo |
| `DOCUMENTACION_CAP_*.pdf` / `.html` | Informes exportados (PDF/HTML) |
| `logounsaac (1).png` | Logo institucional UNSAAC |

> `CAPITULOS_PEPIN.zip` y los archivos `.ppm`/`.img` están ignorados por `.gitignore`
> (tamaño grande / archivos generados).

## Contenido: del Capítulo II al Capítulo XXV

El núcleo Pépin se desarrolla de forma incremental. Entre lo más destacado:

- Entorno de compilación y _build_ del kernel (GNU toolchain, Makefile).
- Gestión de interrupciones y llamadas al sistema (syscalls).
- **Paginación y gestión de memoria virtual**.
- **Planificador round-robin** y multiprocesamiento en modo usuario.
- Procesos: creación, jerarquía padre/hijo, espera (`wait`) y **señales** (`kill`, `sigaction`).
- Driver de teclado, terminal y consola.
- Sistema de archivos **Ext2** y carga de binarios **ELF**.
- **Minishell** integrada en el sistema.

## Uso

Consulta los informes técnicos dentro de cada capítulo para conocer los requisitos de
compilación y las instrucciones de ejecución de la versión actual del núcleo.

---
*Proyecto educativo — Curso de Sistemas Operativos, Escuela Profesional de Ingeniería de Sistemas, UNSAAC.*