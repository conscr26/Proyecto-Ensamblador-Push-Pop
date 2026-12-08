/*
 * estructuras.h
 * Archivo de cabecera global del ensamblador de una pasada.
 * Centraliza las constantes de capacidad, las enumeraciones y las
 * estructuras de datos que comparten todos los modulos.
 */
#ifndef ESTRUCTURAS_H          /* Guarda de inclusion: evita definir dos veces lo mismo */
#define ESTRUCTURAS_H

#include <stdio.h>             /* Necesario para el tipo FILE usado en ContextoEns */

/* ---------- Constantes de capacidad ---------- */
#define MAX_NOMBRE         50     /* Longitud maxima de nombres (etiquetas, operaciones, secciones) */
#define MAX_BYTES          64     /* Bytes maximos que puede producir una sola linea */
#define MAX_DATOS          16     /* Valores maximos en una directiva DB, DW o DD */
#define MAX_MENSAJE        120    /* Longitud maxima del mensaje de error de una linea */
#define MAX_SIMBOLOS       100    /* Etiquetas maximas en la tabla de simbolos */
#define MAX_PENDIENTES     200    /* Referencias hacia adelante maximas pendientes de resolver */
#define MAX_LINEAS_CODIGO  500    /* Lineas traducidas que se guardan en memoria antes de escribir */

/* Clasificacion gramatical de cada linea del archivo fuente */
enum TipoLinea {
    INSTRUCCION,      /* Instruccion ejecutable: MOV, ADD, SUB, CMP, JMP, NOP */
    ETIQUETA,         /* Linea que solo contiene una etiqueta (nombre:) */
    DATO,             /* Directiva de datos: DB, DW o DD */
    CAMBIO_SECCION,   /* Directiva SECTION que cambia entre .text y .data */
    DIRECTIVA,        /* Otras directivas, como BITS */
    COMENTARIO        /* Linea vacia o que solo tiene comentario */
};

/* Segmento activo durante la traduccion */
enum Seccion {
    CODIGO,           /* Segmento de codigo (.text / .code) */
    DATOS             /* Segmento de datos (.data) */
};

/* Mnemonicos y directivas reconocidos por el ensamblador */
enum Mnemonico {
    M_DESCONOCIDO,    /* Valor de error: el mnemonico no existe en la tabla */
    M_MOV,
    M_ADD,
    M_SUB,
    M_CMP,
    M_JMP,
    M_NOP,
    M_BITS,
    M_SECTION,
    M_DB,
    M_DW,
    M_DD
};

/* Modos posibles de un operando */
enum TipoOperando {
    OP_NINGUNO,       /* Sin operando */
    OP_REG32,         /* Registro de 32 bits (EAX, EBX, ...) */
    OP_REG8,          /* Registro de 8 bits (AL, BL, ...) */
    OP_INMEDIATO,     /* Valor numerico literal */
    OP_MEMORIA,       /* Direccion entre corchetes [ ... ] */
    OP_ETIQUETA       /* Nombre de etiqueta */
};

/* Un operando de una instruccion */
struct Operando {
    enum TipoOperando tipo;   /* Que clase de operando es */
    int reg;                  /* Codigo del registro (0 a 7) */
    int tamano;               /* Solo memoria: 8 o 32 si se uso BYTE/DWORD, 0 si no */
    int base;                 /* Solo memoria: codigo del registro base, -1 si no hay */
    long valor;               /* Inmediato, desplazamiento o direccion */
    char nombre[MAX_NOMBRE];  /* Nombre de etiqueta usada como operando (o de la seccion) */
};

/* Resultado del analisis de una linea del archivo fuente */
struct LineaClasif {
    int numeroLinea;               /* Numero de linea en programa.asm (empieza en 1) */
    enum TipoLinea tipo;           /* Clasificacion de la linea */
    enum Mnemonico mnemonico;      /* Mnemonico o directiva encontrada */
    enum Seccion seccion;          /* Solo para CAMBIO_SECCION: a que segmento cambia */
    char etiqueta[MAX_NOMBRE];     /* Etiqueta definida en la linea, vacia si no hay */
    char operacion[MAX_NOMBRE];    /* Texto original del mnemonico */
    int numOperandos;              /* Cantidad de operandos validos encontrados */
    struct Operando op1;           /* Primer operando (destino) */
    struct Operando op2;           /* Segundo operando (origen) */
    long datos[MAX_DATOS];         /* Valores de DB, DW o DD */
    int numDatos;                  /* Cantidad de valores en datos[] */
    int error;                     /* 1 si la linea tiene error, 0 si no */
    char mensajeError[MAX_MENSAJE];/* Descripcion del error */
};

/* Entrada de la tabla de simbolos */
struct Simbolo {
    char nombre[MAX_NOMBRE];  /* Nombre de la etiqueta */
    int direccion;            /* Direccion donde fue definida */
    enum Seccion seccion;     /* Segmento donde fue definida */
};

/* Bytes de codigo maquina producidos por una linea */
struct BufferCodigo {
    unsigned char bytes[MAX_BYTES];  /* Arreglo de bytes generados */
    int tamano;                      /* Cuantos bytes validos hay en bytes[] */
};

/* Tipo de referencia pendiente */
enum TipoRef {
    REF_ABSOLUTA,    /* Se escribe la direccion completa de la etiqueta */
    REF_RELATIVA     /* Se escribe el desplazamiento relativo (usado por JMP) */
};

/* Referencia a una etiqueta que aun no estaba definida al traducir la linea */
struct RefPendiente {
    char etiqueta[MAX_NOMBRE];  /* Nombre de la etiqueta que falta definir */
    int numeroLinea;            /* Linea del archivo donde aparece la referencia */
    int indiceLinea;            /* Posicion de esa linea dentro de programa.lineas */
    int posicion;               /* Byte dentro de esa linea donde se debe escribir el valor */
    int tamano;                 /* Cuantos bytes ocupa el valor (1 o 4) */
    int direccion;              /* Direccion de la instruccion que contiene la referencia */
    enum TipoRef tipo;          /* Absoluta o relativa */
};

/* Una linea ya traducida, guardada para poder escribirla al final */
struct LineaCodigo {
    struct BufferCodigo buf;    /* Bytes de la linea */
    int direccion;              /* Direccion donde empieza esa linea */
};

/* Estado completo del programa durante la traduccion */
struct Programa {
    struct Simbolo simbolos[MAX_SIMBOLOS];        /* Tabla de simbolos */
    int totalSimbolos;                            /* Cuantos simbolos hay registrados */
    struct LineaCodigo lineas[MAX_LINEAS_CODIGO]; /* Lineas ya traducidas */
    int totalLineas;                              /* Cuantas lineas hay guardadas */
    struct RefPendiente pendientes[MAX_PENDIENTES]; /* Referencias sin resolver */
    int totalPendientes;                          /* Cuantas referencias pendientes hay */
};

/* Contexto de lectura y ubicacion del ensamblador */
struct ContextoEns {
    FILE *archivo_entrada;      /* Flujo abierto de programa.asm */
    int dir_codigo;             /* Contador de direcciones del segmento de codigo */
    int dir_datos;              /* Contador de direcciones del segmento de datos */
    enum Seccion seccion_actual;/* Segmento activo en este momento */
};

#endif /* ESTRUCTURAS_H */