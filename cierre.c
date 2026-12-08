/*
 * cierre.c
 * Cierra el archivo de salida y libera la memoria dinamica si la hubiera.
 */
#include "cierre.h"               /* Declaracion de liberarRecursos */
#include <stdlib.h>               /* free */

/*
 * liberarRecursos
 * Libera los recursos usados durante el ensamblado.
 *   archivo_salida   : flujo de salida.hex; puede ser NULL.
 *   tabla_simbolos   : tabla de simbolos; solo se libera si liberar_tabla es distinto de 0.
 *   liberar_tabla    : 1 si la tabla esta en el heap, 0 si esta en memoria estatica.
 * Devuelve siempre 1.
 */
int liberarRecursos(FILE *archivo_salida, struct Simbolo *tabla_simbolos, int liberar_tabla) {
    if (archivo_salida != NULL) {        /* Solo cierra si el archivo realmente se abrio */
        fclose(archivo_salida);          /* Vacia el buffer a disco y libera el descriptor */
    }
    if (liberar_tabla && tabla_simbolos != NULL) {  /* Libera solo si la bandera lo indica y hay apuntador */
        free(tabla_simbolos);            /* Devuelve al sistema la memoria del heap */
    }
    return 1;                            /* Confirma que la limpieza termino */
}