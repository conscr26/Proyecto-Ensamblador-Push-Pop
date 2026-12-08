#ifndef CIERRE_H
#define CIERRE_H

#include <stdio.h>
#include "estructuras.h"

int liberarRecursos(FILE *archivo_salida, struct Simbolo *tabla_simbolos, int liberar_tabla);

#endif
