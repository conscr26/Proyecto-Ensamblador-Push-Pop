#include "analizador.h"
#include <string.h>
#include <ctype.h>

static int igualSinCaso(const char *a, const char *b) {
    while (*a && *b) {
        if (toupper((unsigned char)*a) != toupper((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return (*a == '\0' && *b == '\0');
}

static enum TipoToken clasificarPalabra(const char *lexema) {
    const char *mnemonicos[] = {"MOV", "ADD", "SUB", "CMP", "JMP"};
    const char *registros[]  = {"EAX", "EBX", "ECX", "EDX", "ESI", "EDI", "ESP", "EBP"};
    const char *directivas[] = {"BITS", "SECTION", "DB", "DW", "DD"};

    for (int i = 0; i < 5; i++) {
        if (igualSinCaso(lexema, mnemonicos[i])) return TOK_MNEMONICO;
    }
    for (int i = 0; i < 8; i++) {
        if (igualSinCaso(lexema, registros[i])) return TOK_REGISTRO;
    }
    for (int i = 0; i < 5; i++) {
        if (igualSinCaso(lexema, directivas[i])) return TOK_DIRECTIVA;
    }
    return TOK_IDENTIFICADOR;
}

const char *nombreTipoToken(enum TipoToken tipo) {
    switch (tipo) {
        case TOK_MNEMONICO:     return "Mnemonico";
        case TOK_REGISTRO:      return "Registro";
        case TOK_DIRECTIVA:     return "Directiva";
        case TOK_ETIQUETA:      return "Etiqueta";
        case TOK_IDENTIFICADOR: return "Identificador";
        case TOK_NUMERO_DEC:    return "Numero decimal";
        case TOK_NUMERO_HEX:    return "Numero hexadecimal";
        case TOK_COMA:          return "Coma (Delimitador)";
        case TOK_CORCHETE_IZQ:  return "Corchete izq (Delimitador)";
        case TOK_CORCHETE_DER:  return "Corchete der (Delimitador)";
        case TOK_OPERADOR:      return "Operador aritmetico";
        case TOK_COMENTARIO:    return "Comentario";
        case TOK_FIN_LINEA:     return "Fin de linea";
        default:                return "Desconocido";
    }
}

int tokenizarLinea(const char linea[], struct Token tokens[], int maxTokens) {
    int count = 0;
    size_t i = 0;

    if (linea == NULL) return 0;

    while (linea[i] != '\0' && count < maxTokens) {
        char c = linea[i];

        if (c == '\r') {
            i++;
        } else if (c == '\n') {
            tokens[count].tipo = TOK_FIN_LINEA;
            strcpy(tokens[count].lexema, "\\n");
            count++;
            i++;
        } else if (isspace((unsigned char)c)) {
            i++;
        } else if (c == ';') {
            size_t j = 0;
            while (linea[i] != '\0' && linea[i] != '\n' && linea[i] != '\r' && j < MAX_NOMBRE - 1) {
                tokens[count].lexema[j++] = linea[i++];
            }
            tokens[count].lexema[j] = '\0';
            tokens[count].tipo = TOK_COMENTARIO;
            count++;
        } else if (c == ',') {
            tokens[count].tipo = TOK_COMA;
            strcpy(tokens[count].lexema, ",");
            count++;
            i++;
        } else if (c == '[') {
            tokens[count].tipo = TOK_CORCHETE_IZQ;
            strcpy(tokens[count].lexema, "[");
            count++;
            i++;
        } else if (c == ']') {
            tokens[count].tipo = TOK_CORCHETE_DER;
            strcpy(tokens[count].lexema, "]");
            count++;
            i++;
        } else if (c == '+' || c == '-' || c == '*' || c == '/') {
            tokens[count].tipo = TOK_OPERADOR;
            tokens[count].lexema[0] = c;
            tokens[count].lexema[1] = '\0';
            count++;
            i++;
        } else if (isdigit((unsigned char)c)) {
            size_t j = 0;
            int es_hex = 0;

            if (c == '0' && (linea[i + 1] == 'x' || linea[i + 1] == 'X')) {
                es_hex = 1;
                tokens[count].lexema[j++] = linea[i++];
                tokens[count].lexema[j++] = linea[i++];
            }
            while (isxdigit((unsigned char)linea[i]) && j < MAX_NOMBRE - 2) {
                if (isalpha((unsigned char)linea[i])) es_hex = 1;
                tokens[count].lexema[j++] = linea[i++];
            }
            if (linea[i] == 'h' || linea[i] == 'H') {
                es_hex = 1;
                tokens[count].lexema[j++] = linea[i++];
            }
            tokens[count].lexema[j] = '\0';
            tokens[count].tipo = es_hex ? TOK_NUMERO_HEX : TOK_NUMERO_DEC;
            count++;
        } else if (isalpha((unsigned char)c) || c == '_' || c == '.') {
            size_t j = 0;
            while ((isalnum((unsigned char)linea[i]) || linea[i] == '_' || linea[i] == '.') && j < MAX_NOMBRE - 1) {
                tokens[count].lexema[j++] = linea[i++];
            }
            tokens[count].lexema[j] = '\0';

            if (linea[i] == ':') {
                i++;
                tokens[count].tipo = TOK_ETIQUETA;
            } else {
                tokens[count].tipo = clasificarPalabra(tokens[count].lexema);
            }
            count++;
        } else {
            tokens[count].tipo = TOK_DESCONOCIDO;
            tokens[count].lexema[0] = c;
            tokens[count].lexema[1] = '\0';
            count++;
            i++;
        }
    }
    return count;
}

struct LineaClasif analizarLinea(char linea[], struct ContextoEns *contexto) {
    struct LineaClasif res;
    struct Token tokens[MAX_TOKENS];
    int nTokens = tokenizarLinea(linea, tokens, MAX_TOKENS);
    int idx = 0;

    res.tipo = COMENTARIO;
    res.etiqueta[0] = '\0';
    res.operacion[0] = '\0';
    res.operandos[0] = '\0';
    res.opcode = 0x00;

    if (nTokens == 0) return res;

    // 1. Etiqueta opcional al inicio
    if (idx < nTokens && tokens[idx].tipo == TOK_ETIQUETA) {
        strncpy(res.etiqueta, tokens[idx].lexema, sizeof(res.etiqueta) - 1);
        res.etiqueta[sizeof(res.etiqueta) - 1] = '\0';
        idx++;
    }

    // Si solo había etiqueta (seguida de comentario o fin de línea)
    if (idx >= nTokens || tokens[idx].tipo == TOK_COMENTARIO || tokens[idx].tipo == TOK_FIN_LINEA) {
        if (res.etiqueta[0] != '\0') {
            res.tipo = ETIQUETA;
        }
        return res;
    }

    // 2. Operación (Mnemónico o Directiva)
    if (tokens[idx].tipo == TOK_MNEMONICO || tokens[idx].tipo == TOK_DIRECTIVA || tokens[idx].tipo == TOK_IDENTIFICADOR) {
        strncpy(res.operacion, tokens[idx].lexema, sizeof(res.operacion) - 1);
        res.operacion[sizeof(res.operacion) - 1] = '\0';

        if (igualSinCaso(res.operacion, "SECTION") || igualSinCaso(res.operacion, "BITS")) {
            res.tipo = CAMBIO_SECCION;
        } else if (igualSinCaso(res.operacion, "DB") || igualSinCaso(res.operacion, "DW") || igualSinCaso(res.operacion, "DD")) {
            res.tipo = DATO;
        } else {
            res.tipo = INSTRUCCION;
        }
        idx++;
    }

    // 3. Reconstruir los operandos limpios a partir de los tokens restantes
    size_t pos = 0;
    while (idx < nTokens && tokens[idx].tipo != TOK_COMENTARIO && tokens[idx].tipo != TOK_FIN_LINEA) {
        size_t len = strlen(tokens[idx].lexema);
        if (pos + len + 2 < sizeof(res.operandos)) {
            if (pos > 0 && tokens[idx].tipo != TOK_COMA && tokens[idx].tipo != TOK_CORCHETE_DER) {
                res.operandos[pos++] = ' ';
            }
            strcpy(&res.operandos[pos], tokens[idx].lexema);
            pos += len;
        }
        idx++;
    }
    res.operandos[pos] = '\0';

    // Actualizar contexto si es cambio de sección o instrucción
    if (contexto != NULL) {
        if (res.tipo == CAMBIO_SECCION) {
            if (strstr(res.operandos, "data") != NULL || strstr(res.operandos, "DATA") != NULL) {
                contexto->seccion_actual = DATOS;
            } else if (strstr(res.operandos, "text") != NULL || strstr(res.operandos, "TEXT") != NULL ||
                       strstr(res.operandos, "code") != NULL || strstr(res.operandos, "CODE") != NULL) {
                contexto->seccion_actual = CODIGO;
            }
        } else if (res.tipo == INSTRUCCION) {
            contexto->dir_codigo += 2;
        } else if (res.tipo == DATO) {
            contexto->dir_datos += 1;
        }
    }

    return res;
}