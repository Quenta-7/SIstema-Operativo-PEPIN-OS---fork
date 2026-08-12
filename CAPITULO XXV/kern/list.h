
/* list.h — lista doblemente enlazada genérica (estilo Linux kernel).
 * Las estructuras se encadenan con un "nodo" (struct list_head) que se
 * incrusta DENTRO de la estructura de datos, y no al revés. Así no hace
 * falta reescribir primitivas para cada tipo: bastan macros como
 * list_entry() para obtener el puntero a la estructura contenedor a partir
 * del nodo. Se usa, p. ej., en las listas de páginas por proceso (pglist). */

#ifndef __LIST__
#define __LIST__


struct list_head {			/* nodo de la lista: */
	struct list_head *next, *prev;	/* enlaces al siguiente y al anterior. */
};

/* Inicializador estático: apunta a sí mismo (lista vacía). */
#define LIST_HEAD_INIT(name) { &(name), &(name) }

/* Declara una lista "cabeza" ya inicializada como vacía. */
#define LIST_HEAD(name) \
	struct list_head name = LIST_HEAD_INIT(name)

/* Inicializa el nodo como cabecera de lista vacía. */
static inline void INIT_LIST_HEAD(struct list_head *list)
{
	list->next = list;
	list->prev = list;
}

/* Inserta el nodo "new" a continuación de la cabecera "head" (al principio). */
static inline void list_add(struct list_head *new, struct list_head *head)
{
	new->next = head->next;			/* encadena new con el primero... */
	new->prev = head;				/* ...y con la cabecera. */
	head->next->prev = new;			/* el primero pasa a apuntar a new... */
	head->next = new;				/* ...y new es ahora el primero. */
}

/* Elimina de la lista el nodo "p" (se resalta, pero no libera memoria). */
static inline void list_del(struct list_head *p)
{
	p->next->prev = p->prev;				/* salta p por delante... */
	p->prev->next = p->next;				/* ...y por detrás. */
	p->next = 0;						/* (deja los enlaces de p a 0). */
	p->prev = 0;
}

/* Devuelve 1 si la lista (su cabeza) está vacía. */
static inline int list_empty(const struct list_head *head)
{
	return head->next == head;
}

/* Obtiene el puntero a la estructura contenedor a partir del puntero al
 * nodo, restando el desplazamiento (offset) del campo dentro de la estructura. */
#define list_entry(ptr, type, member) \
	(type*) ((char*) ptr - (char*) &((type*)0)->member)

/* Como list_entry pero con el PRIMER elemento de la lista. */
#define list_first_entry(head, type, member) \
	list_entry((head)->next, type, member)

/* Recorre la lista: p recorre los nodos desde el primero hasta la cabeza. */
#define list_for_each(p, head) \
	for (p = (head)->next; p != (head); p = p->next) 

/* Igual pero permitiendo borrar los nodos (guarda n el próximo ANTES). */
#define list_for_each_safe(p, n, head) \
	for (p = (head)->next, n = p->next; p != (head); p = n, n = n->next) 

/* Recorre los elementos (estructuras contenedor) de la lista directamente. */
#define list_for_each_entry(p, head, member)				\
	for (p = list_entry((head)->next, typeof(*p), member);		\
	     &p->member != (head);					\
	     p = list_entry(p->member.next, typeof(*p), member))	\


#endif	/* __LIST__ */
