#ifndef ANALIZADOR_H
#define ANALIZADOR_H

#include "estructuras.h"

#define MAX_TOKENS 64

enum TipoToken {
    TOK_PALABRA,         // mnemonicos, registros, nombres de seccion
    TOK_ETIQUETA,        // nombre seguido de ':'
    TOK_NUMERO,          // decimal, 0x... o ...h
    TOK_COMA,            // ,
    TOK_CORCHETE_IZQ,    // [
    TOK_CORCHETE_DER,    // ]
    TOK_OPERADOR,        // + - * /
    TOK_DESCONOCIDO
};

struct Token {
    enum TipoToken tipo;
    char lexema[MAX_NOMBRE];
    long valor;
};

int tokenizarLinea(const char linea[], struct Token tokens[], int maxTokens);
struct LineaClasif analizarLinea(const char linea[], int numeroLinea);
void reportarError(struct LineaClasif *linea, const char *mensaje, const char *detalle);

#endif
