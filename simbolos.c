/*
 * simbolos.c
 * Administra la tabla de simbolos: inserta cada etiqueta con su direccion
 * y verifica que no se repita ni se exceda la capacidad.
 */
#include "simbolos.h"             /* Declaracion de registrarEtiqueta */
#include "analizador.h"           /* reportarError, para informar errores de la linea */
#include <stdio.h>                /* snprintf */
#include <string.h>               /* strcmp */


/*
 * registrarEtiqueta
 * Agrega la etiqueta de la linea a la tabla de simbolos.
 *   tabla         : arreglo donde se guardan los simbolos.
 *   totalSimbolos : apuntador al contador de simbolos ya registrados (se incrementa).
 *   linea         : linea clasificada; de aqui se toma la etiqueta.
 *   direccion     : direccion que se asigna a la etiqueta.
 *   seccion       : segmento (CODIGO o DATOS) donde se define.
 * Devuelve 1 si la etiqueta se registro o la linea no tiene etiqueta; 0 si hubo error.
 */
int registrarEtiqueta(struct Simbolo tabla[], int *totalSimbolos, struct LineaClasif *linea,
                      int direccion, enum Seccion seccion) {
    int i;                                                  /* Indice para recorrer la tabla */

    if (linea->etiqueta[0] == '\0') {                       /* La linea no define etiqueta */
        return 1;                                           /* No hay nada que registrar */
    }

    for (i = 0; i < *totalSimbolos; i++) {                  /* Revisa los simbolos ya registrados */
        if (strcmp(tabla[i].nombre, linea->etiqueta) == 0) {  /* Ya existe con ese nombre */
            reportarError(linea, "etiqueta duplicada", linea->etiqueta);
            return 0;                                       /* Error: etiqueta repetida */
        }
    }

    if (*totalSimbolos >= MAX_SIMBOLOS) {                   /* La tabla ya esta llena */
        reportarError(linea, "tabla de simbolos llena", NULL);
        return 0;                                           /* Error: no cabe otra etiqueta */
    }

    snprintf(tabla[*totalSimbolos].nombre, MAX_NOMBRE, "%s", linea->etiqueta);  /* Copia el nombre sin desbordar */
    tabla[*totalSimbolos].direccion = direccion;            /* Guarda la direccion de la etiqueta */
    tabla[*totalSimbolos].seccion = seccion;                /* Guarda el segmento donde se definio */
    (*totalSimbolos)++;                                     /* Cuenta un simbolo mas */
    return 1;                                               /* Registro exitoso */
}