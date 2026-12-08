/*
 * analizador.h
 * Declara el analizador lexico y sintactico: convierte cada linea de texto
 * en una estructura LineaClasif lista para ser traducida.
 */
#ifndef ANALIZADOR_H              /* Guarda de inclusion */
#define ANALIZADOR_H

#include "estructuras.h"          /* Necesario para struct LineaClasif, Operando, etc. */

#define MAX_TOKENS 64             /* Cantidad maxima de tokens que puede tener una linea */

/* Tipos de token que reconoce el analisis lexico */
enum TipoToken {
    TOK_PALABRA,         /* Mnemonicos, registros y nombres de seccion */
    TOK_ETIQUETA,        /* Nombre seguido de ':' */
    TOK_NUMERO,          /* Numero en decimal, 0x... o ...h */
    TOK_COMA,            /* Coma separadora ',' */
    TOK_CORCHETE_IZQ,    /* '[' */
    TOK_CORCHETE_DER,    /* ']' */
    TOK_OPERADOR,        /* Operadores + - * / */
    TOK_DESCONOCIDO      /* Cualquier caracter o numero que no se pudo reconocer */
};

/* Un token: su tipo, su texto original y, si es numero, su valor */
struct Token {
    enum TipoToken tipo;      /* Clase del token */
    char lexema[MAX_NOMBRE];  /* Texto tal como aparece en la linea */
    long valor;               /* Valor numerico (solo para TOK_NUMERO) */
};

/* Divide la linea en tokens. Devuelve la cantidad de tokens o -1 si excede maxTokens */
int tokenizarLinea(const char linea[], struct Token tokens[], int maxTokens);

/* Analiza una linea completa y devuelve su clasificacion */
struct LineaClasif analizarLinea(const char linea[], int numeroLinea);

/* Marca la linea con un error (solo guarda el primero) */
void reportarError(struct LineaClasif *linea, const char *mensaje, const char *detalle);

#endif /* ANALIZADOR_H */