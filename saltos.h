#ifndef SALTOS_H
#define SALTOS_H

#include "estructuras.h"

struct BufferCodigo resolverSaltos(struct Simbolo tabla[], int totalSimbolos,
                                   struct RefPendiente pendientes[], int totalPendientes,
                                   struct BufferCodigo codigo);

#endif