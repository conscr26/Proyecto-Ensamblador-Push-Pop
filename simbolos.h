/*
 * simbolos.h
 * Declara la funcion que registra etiquetas en la tabla de simbolos.
 */
#ifndef SIMBOLOS_H                /* Guarda de inclusion */
#define SIMBOLOS_H

#include "estructuras.h"          /* Necesario para struct Simbolo, LineaClasif y enum Seccion */

/* Registra la etiqueta de la linea con su direccion y seccion. Devuelve 1 si fue bien, 0 si hubo error */
int registrarEtiqueta(struct Simbolo tabla[], int *totalSimbolos, struct LineaClasif *linea,
                      int direccion, enum Seccion seccion);

#endif /* SIMBOLOS_H */