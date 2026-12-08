/*
 * salida.h
 * Declara la funcion que escribe los bytes de una linea en formato hexadecimal.
 */
#ifndef SALIDA_H                  /* Guarda de inclusion */
#define SALIDA_H

#include <stdio.h>                /* Necesario para el tipo FILE */
#include "estructuras.h"          /* Necesario para struct BufferCodigo */

/* Escribe los bytes del buffer en hexadecimal, separados por espacios, seguidos de un salto de linea */
int generarSalida(struct BufferCodigo buffer, FILE *archivo_salida);

#endif /* SALIDA_H */