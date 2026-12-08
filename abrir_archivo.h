/*
 * abrir_archivo.h
 * Declara la funcion que abre y valida el archivo fuente.
 */
#ifndef ABRIR_ARCHIVO_H           /* Guarda de inclusion */
#define ABRIR_ARCHIVO_H

#include "estructuras.h"          /* Necesario para struct ContextoEns */

/* Abre el archivo indicado y lo deja listo para leerse desde el inicio */
int abrirArchivo(char nombreArchivo[], struct ContextoEns *contexto);

#endif /* ABRIR_ARCHIVO_H */