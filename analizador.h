#ifndef ANALIZADOR_H
#define ANALIZADOR_H

#include "estructuras.h"

#define MAX_TOKENS 32

enum TipoToken {
    TOK_MNEMONICO,      // MOV, ADD, SUB, CMP, JMP
    TOK_REGISTRO,       // EAX, EBX, ECX, EDX, ESI, EDI, ESP, EBP
    TOK_DIRECTIVA,      // BITS, SECTION, DB, DW, DD
    TOK_ETIQUETA,       // etiqueta:
    TOK_IDENTIFICADOR,  // nombres de variables o saltos
    TOK_NUMERO_DEC,     // 4, 100
    TOK_NUMERO_HEX,     // 0x10, 1Ah
    TOK_COMA,           // ,
    TOK_CORCHETE_IZQ,   // [
    TOK_CORCHETE_DER,   // ]
    TOK_OPERADOR,       // +, -, *, /
    TOK_COMENTARIO,     // ; ...
    TOK_FIN_LINEA,      // \n o \r\n
    TOK_DESCONOCIDO
};

struct Token {
    enum TipoToken tipo;
    char lexema[MAX_NOMBRE];
};

int tokenizarLinea(const char linea[], struct Token tokens[], int maxTokens);
const char *nombreTipoToken(enum TipoToken tipo);
struct LineaClasif analizarLinea(char linea[], struct ContextoEns *contexto);

#endif
