/*
 * traductor.h
 * Declara las funciones que convierten cada linea en bytes de codigo maquina
 * y que completan las referencias hacia adelante al final del archivo.
 */
#ifndef TRADUCTOR_H               /* Guarda de inclusion */
#define TRADUCTOR_H

#include "estructuras.h"          /* Necesario para LineaClasif, Programa y BufferCodigo */

/* Traduce una linea. Si usa una etiqueta aun no definida, deja la referencia pendiente */
void traducirLinea(struct LineaClasif *linea, struct Programa *prog,
                   struct BufferCodigo *b, int direccion);

/* Al terminar el archivo, completa las referencias pendientes.
 * Devuelve 1 si todo esta bien, 0 si alguna etiqueta nunca se definio. */
int resolverPendientes(struct Programa *prog);

#endif /* TRADUCTOR_H */