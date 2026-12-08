/*
 * cierre.h
 * Declara la funcion que cierra los recursos al terminar el programa.
 */
#ifndef CIERRE_H                  /* Guarda de inclusion */
#define CIERRE_H

#include <stdio.h>                /* Necesario para el tipo FILE */
#include "estructuras.h"          /* Necesario para struct Simbolo */

/* Cierra el archivo de salida y, si corresponde, libera la tabla de simbolos */
int liberarRecursos(FILE *archivo_salida, struct Simbolo *tabla_simbolos, int liberar_tabla);

#endif /* CIERRE_H */