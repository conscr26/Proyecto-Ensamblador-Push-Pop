#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

#include <stdio.h>

#define MAX_NOMBRE         50
#define MAX_BYTES          64
#define MAX_DATOS          16
#define MAX_MENSAJE        120
#define MAX_SIMBOLOS       100
#define MAX_PENDIENTES     200
#define MAX_LINEAS_CODIGO  500

enum TipoLinea {
    INSTRUCCION,
    ETIQUETA,
    DATO,
    CAMBIO_SECCION,
    DIRECTIVA,
    COMENTARIO
};

enum Seccion {
    CODIGO,
    DATOS
};

enum Mnemonico {
    M_DESCONOCIDO,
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

enum TipoOperando {
    OP_NINGUNO,
    OP_REG32,
    OP_REG8,
    OP_INMEDIATO,
    OP_MEMORIA,
    OP_ETIQUETA
};

struct Operando {
    enum TipoOperando tipo;
    int reg;                  // codigo del registro (0 a 7)
    int tamano;               // solo memoria: 8 o 32 si se declaro BYTE/DWORD, 0 si no
    int base;                 // solo memoria: registro base, -1 si no hay
    long valor;               // inmediato, desplazamiento o direccion
    char nombre[MAX_NOMBRE];  // etiqueta usada como operando (o nombre de seccion)
};

struct LineaClasif {
    int numeroLinea;
    enum TipoLinea tipo;
    enum Mnemonico mnemonico;
    enum Seccion seccion;          // solo para CAMBIO_SECCION
    char etiqueta[MAX_NOMBRE];
    char operacion[MAX_NOMBRE];
    int numOperandos;
    struct Operando op1;
    struct Operando op2;
    long datos[MAX_DATOS];         // valores de DB, DW, DD
    int numDatos;
    int error;                     // 1 si la linea tiene error
    char mensajeError[MAX_MENSAJE];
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

enum TipoRef {
    REF_ABSOLUTA,    // se escribe la direccion completa
    REF_RELATIVA     // se escribe el desplazamiento para JMP
};

// Referencia a una etiqueta que aun no estaba definida al traducir la linea
struct RefPendiente {
    char etiqueta[MAX_NOMBRE];
    int numeroLinea;   // linea del archivo donde aparece la referencia
    int indiceLinea;   // posicion de la linea dentro de Programa.lineas
    int posicion;      // byte dentro de esa linea donde va el valor
    int tamano;        // cuantos bytes ocupa el valor (1 o 4)
    int direccion;     // direccion de la instruccion que la contiene
    enum TipoRef tipo;
};

// Una linea ya traducida, guardada para escribirla al final
struct LineaCodigo {
    struct BufferCodigo buf;
    int direccion;
};

// Todo el estado del programa durante la traduccion
struct Programa {
    struct Simbolo simbolos[MAX_SIMBOLOS];
    int totalSimbolos;
    struct LineaCodigo lineas[MAX_LINEAS_CODIGO];
    int totalLineas;
    struct RefPendiente pendientes[MAX_PENDIENTES];
    int totalPendientes;
};

struct ContextoEns {
    FILE *archivo_entrada;
    int dir_codigo;
    int dir_datos;
    enum Seccion seccion_actual;
};

#endif
