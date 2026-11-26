#include "saltos.h"
#include <string.h>

struct BufferCodigo resolverSaltos(struct Simbolo tabla[], int totalSimbolos,
                                   struct RefPendiente pendientes[], int totalPendientes,
                                   struct BufferCodigo codigo) {
    int i, j;

    if (tabla == NULL || pendientes == NULL) {
        return codigo;
    }

    for (i = 0; i < totalPendientes; i++) {
        for (j = 0; j < totalSimbolos; j++) {
            if (strcmp(pendientes[i].etiqueta, tabla[j].nombre) == 0) {
                int pos = pendientes[i].dir_instruccion;
                int desp = tabla[j].direccion - pos;

                if (pos >= 0 && pos < codigo.tamano) {
                    codigo.bytes[pos] = (unsigned char)(desp & 0xFF);
                }
                break;
            }
        }
    }

    return codigo;
}