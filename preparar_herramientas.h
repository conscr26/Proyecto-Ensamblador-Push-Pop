/*
 * preparar_herramientas.h
 * Declara la funcion que inicializa el contexto del ensamblador.
 */
#ifndef PREPARAR_HERRAMIENTAS_H   /* Guarda de inclusion */
#define PREPARAR_HERRAMIENTAS_H

#include "estructuras.h"          /* Necesario para struct ContextoEns */

/* Inicializa el contexto con las direcciones base de codigo y datos */
void prepararHerramientas(struct ContextoEns *contexto, int baseCodigo, int baseDatos);

#endif /* PREPARAR_HERRAMIENTAS_H */