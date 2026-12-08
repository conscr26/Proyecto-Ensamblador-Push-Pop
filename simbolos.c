#include "simbolos.h"
#include "analizador.h"
#include <stdio.h>
#include <string.h>


// Registra la etiqueta de la linea. Devuelve 1 si se registro, 0 si hay error.
int registrarEtiqueta(struct Simbolo tabla[], int *totalSimbolos, struct LineaClasif *linea,
                      int direccion, enum Seccion seccion) {
    int i;

    if (linea->etiqueta[0] == '\0') {
        return 1;
    }

    for (i = 0; i < *totalSimbolos; i++) {
        if (strcmp(tabla[i].nombre, linea->etiqueta) == 0) {
            reportarError(linea, "etiqueta duplicada", linea->etiqueta);
            return 0;
        }
    }

    if (*totalSimbolos >= MAX_SIMBOLOS) {
        reportarError(linea, "tabla de simbolos llena", NULL);
        return 0;
    }

    snprintf(tabla[*totalSimbolos].nombre, MAX_NOMBRE, "%s", linea->etiqueta);
    tabla[*totalSimbolos].direccion = direccion;
    tabla[*totalSimbolos].seccion = seccion;
    (*totalSimbolos)++;
    return 1;
}