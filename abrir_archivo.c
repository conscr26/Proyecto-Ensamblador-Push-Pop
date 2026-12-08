/*
 * abrir_archivo.c
 * Abre programa.asm en modo lectura y verifica que exista y no este vacio.
 */
#include "abrir_archivo.h"        /* Declaracion de abrirArchivo */
#include <stdio.h>                /* fopen, fseek, ftell, rewind, fclose, printf */

/*
 * abrirArchivo
 * Abre el archivo fuente y guarda el flujo en contexto->archivo_entrada.
 *   nombreArchivo : nombre o ruta del archivo a abrir.
 *   contexto      : estructura donde se guardara el flujo abierto.
 * Devuelve 1 si el archivo se abrio y es valido; 0 si hubo algun error.
 */
int abrirArchivo(char nombreArchivo[], struct ContextoEns *contexto) {
    FILE *archivo = NULL;         /* Flujo del archivo, todavia no abierto */
    long tamano = 0;              /* Tamano del archivo en bytes */

    /* Valida los parametros: nombre no nulo, no vacio y contexto valido */
    if (nombreArchivo == NULL || nombreArchivo[0] == '\0' || contexto == NULL) {
        printf("Error: nombre del archivo o contexto invalido.\n");
        return 0;
    }

    archivo = fopen(nombreArchivo, "r");      /* Abre el archivo en modo lectura */
    if (archivo == NULL) {                    /* fopen devuelve NULL si no existe o no se puede abrir */
        printf("Error: el archivo %s no existe o no se puede abrir.\n", nombreArchivo);
        return 0;
    }

    fseek(archivo, 0, SEEK_END);              /* Mueve el cursor al final del archivo */
    tamano = ftell(archivo);                  /* Obtiene la posicion del cursor = tamano en bytes */
    if (tamano <= 0) {                        /* Si no tiene bytes, el archivo esta vacio */
        printf("Error: el archivo %s se encuentra vacio.\n", nombreArchivo);
        fclose(archivo);                      /* Cierra el flujo para no dejarlo abierto */
        return 0;
    }

    rewind(archivo);                          /* Regresa el cursor al inicio para leer desde el byte 0 */
    contexto->archivo_entrada = archivo;      /* Guarda el flujo en el contexto para el resto del programa */
    return 1;                                 /* Exito */
}
