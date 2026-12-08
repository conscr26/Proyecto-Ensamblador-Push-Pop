/*
 * salida.c
 * Convierte los bytes de una linea traducida a texto hexadecimal
 * (por ejemplo, "B8 05 00 00 00") y lo escribe en un flujo.
 */
#include "salida.h"               /* Declaracion de generarSalida */
#include <stdio.h>                /* fprintf */

/*
 * generarSalida
 * Escribe en archivo_salida los bytes de buffer, cada uno con dos digitos
 * hexadecimales en mayusculas, separados por un espacio, y termina con '\n'.
 *   buffer        : bytes ya traducidos de una linea (se pasa por valor).
 *   archivo_salida: flujo abierto en modo escritura.
 * Devuelve 1 si escribio bien o si el buffer estaba vacio; 0 si el flujo es NULL.
 */
int generarSalida(struct BufferCodigo buffer, FILE *archivo_salida) {
    int i;                                          /* Indice del byte que se escribe */

    if (archivo_salida == NULL) {                   /* No hay flujo donde escribir */
        return 0;                                   /* Informa el error */
    }

    if (buffer.tamano <= 0) {                       /* La linea no produjo bytes (etiqueta, comentario, seccion) */
        return 1;                                   /* No escribe nada y no imprime linea vacia */
    }

    for (i = 0; i < buffer.tamano; i++) {           /* Recorre cada byte valido del buffer */
        fprintf(archivo_salida, "%02X", buffer.bytes[i]);  /* Dos digitos hexadecimales en mayusculas */
        if (i < buffer.tamano - 1) {                /* Pone espacio entre bytes, pero no despues del ultimo */
            fprintf(archivo_salida, " ");
        }
    }
    fprintf(archivo_salida, "\n");                  /* Termina la linea de salida */

    return 1;                                       /* Escritura completada */
}