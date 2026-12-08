#ifndef TRADUCTOR_H
#define TRADUCTOR_H

#include "estructuras.h"

// Traduce una linea. Si usa una etiqueta aun no definida, deja la referencia pendiente.
void traducirLinea(struct LineaClasif *linea, struct Programa *prog,
                   struct BufferCodigo *b, int direccion);

// Al terminar el archivo, completa las referencias pendientes.
// Devuelve 1 si todo esta bien, 0 si alguna etiqueta nunca se definio.
int resolverPendientes(struct Programa *prog);

#endif
