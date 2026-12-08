#include "abrir_archivo.h"
#include <stdio.h>

int abrirArchivo(char nombreArchivo[], struct ContextoEns *contexto) {
    FILE *archivo = NULL;
    long tamano = 0;

    if (nombreArchivo == NULL || nombreArchivo[0] == '\0' || contexto == NULL) {
        printf("Error: nombre del archivo o contexto invalido.\n");
        return 0;
    }

    archivo = fopen(nombreArchivo, "r");
    if (archivo == NULL) {
        printf("Error: el archivo %s no existe o no se puede abrir.\n", nombreArchivo);
        return 0;
    }

    fseek(archivo, 0, SEEK_END);
    tamano = ftell(archivo);
    if (tamano <= 0) {
        printf("Error: el archivo %s se encuentra vacio.\n", nombreArchivo);
        fclose(archivo);
        return 0;
    }

    rewind(archivo);
    contexto->archivo_entrada = archivo;
    return 1;
}
