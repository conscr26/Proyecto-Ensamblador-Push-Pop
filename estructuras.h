#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

#include <stdio.h>

#define MAX_NOMBRE 50
#define MAX_BYTES  32

enum TipoLinea {
    INSTRUCCION,
    ETIQUETA,
    DATO,
    CAMBIO_SECCION,
    COMENTARIO
};

enum Seccion {
    CODIGO,
    DATOS
};

struct LineaClasif {
    enum TipoLinea tipo;
    char etiqueta[50];
    char operacion[20];
    char operandos[50];
    unsigned char opcode;
};

struct Simbolo {
    char nombre[MAX_NOMBRE];
    int direccion;
    enum Seccion seccion;
};

struct BufferCodigo {
    unsigned char bytes[MAX_BYTES];
    int tamano;
};

struct RefPendiente {
    char etiqueta[MAX_NOMBRE];
    int dir_instruccion;
};

struct ContextoEns {
    FILE *archivo_entrada;
    int dir_codigo;
    int dir_datos;
    enum Seccion seccion_actual;
};

#endif