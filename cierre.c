#include "cierre.h"
#include <stdlib.h>

int liberarRecursos(FILE *archivo_salida, struct Simbolo *tabla_simbolos, int liberar_tabla) {
    if (archivo_salida != NULL) {
        fclose(archivo_salida);
    }
    if (liberar_tabla && tabla_simbolos != NULL) {
        free(tabla_simbolos);
    }
    return 1;
}
