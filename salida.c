#include "salida.h"
#include <stdio.h>

int generarSalida(struct BufferCodigo buffer, FILE *archivo_salida) {
    int i;

    if (archivo_salida == NULL) {
        return 0;
    }

    if (buffer.tamano <= 0) {
        return 1;
    }

    for (i = 0; i < buffer.tamano; i++) {
        fprintf(archivo_salida, "%02X", buffer.bytes[i]);
        if (i < buffer.tamano - 1) {
            fprintf(archivo_salida, " ");
        }
    }
    fprintf(archivo_salida, "\n");

    return 1;
}
