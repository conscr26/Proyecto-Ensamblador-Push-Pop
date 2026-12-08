#include "analizador.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

struct InfoRegistro {
    const char *nombre;
    int codigo;
    int bits;
};

static const struct InfoRegistro tablaRegistros[] = {
    {"eax", 0, 32}, {"ecx", 1, 32}, {"edx", 2, 32}, {"ebx", 3, 32},
    {"esp", 4, 32}, {"ebp", 5, 32}, {"esi", 6, 32}, {"edi", 7, 32},
    {"al", 0, 8},   {"cl", 1, 8},   {"dl", 2, 8},   {"bl", 3, 8},
    {"ah", 4, 8},   {"ch", 5, 8},   {"dh", 6, 8},   {"bh", 7, 8}
};

#define TOTAL_REGISTROS ((int)(sizeof(tablaRegistros) / sizeof(tablaRegistros[0])))

// Compara dos cadenas sin distinguir mayusculas
static int igual(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static const struct InfoRegistro *buscarRegistro(const char *nombre) {
    int i;
    for (i = 0; i < TOTAL_REGISTROS; i++) {
        if (igual(nombre, tablaRegistros[i].nombre)) {
            return &tablaRegistros[i];
        }
    }
    return NULL;
}

static enum Mnemonico buscarMnemonico(const char *nombre) {
    static const struct {
        const char *nombre;
        enum Mnemonico mnemonico;
    } tabla[] = {
        {"mov", M_MOV}, {"add", M_ADD}, {"sub", M_SUB}, {"cmp", M_CMP},
        {"jmp", M_JMP}, {"nop", M_NOP}, {"bits", M_BITS}, {"section", M_SECTION},
        {"db", M_DB}, {"dw", M_DW}, {"dd", M_DD}
    };
    int i;
    int n = (int)(sizeof(tabla) / sizeof(tabla[0]));

    for (i = 0; i < n; i++) {
        if (igual(nombre, tabla[i].nombre)) {
            return tabla[i].mnemonico;
        }
    }
    return M_DESCONOCIDO;
}

// Marca la linea con error. Solo guarda el primer error encontrado.
void reportarError(struct LineaClasif *linea, const char *mensaje, const char *detalle) {
    if (linea->error) {
        return;
    }
    linea->error = 1;
    if (detalle != NULL) {
        snprintf(linea->mensajeError, MAX_MENSAJE, "%s '%s'", mensaje, detalle);
    } else {
        snprintf(linea->mensajeError, MAX_MENSAJE, "%s", mensaje);
    }
}

static int esIdentificador(char c) {
    return isalnum((unsigned char)c) || c == '_' || c == '.';
}

// Convierte 123, 0x7B o 7Bh a numero. Devuelve 1 si es valido.
static int convertirNumero(const char *lex, long *valor) {
    char copia[MAX_NOMBRE];
    const char *cuerpo = lex;
    size_t n = strlen(lex);
    int base = 10;
    char *fin;

    if (n > 2 && lex[0] == '0' && (lex[1] == 'x' || lex[1] == 'X')) {
        cuerpo = lex + 2;
        base = 16;
    } else if (n > 1 && (lex[n - 1] == 'h' || lex[n - 1] == 'H')) {
        memcpy(copia, lex, n - 1);
        copia[n - 1] = '\0';
        cuerpo = copia;
        base = 16;
    }

    *valor = strtol(cuerpo, &fin, base);
    return *fin == '\0' && fin != cuerpo;
}

int tokenizarLinea(const char linea[], struct Token tokens[], int maxTokens) {
    int count = 0;
    size_t i = 0;

    while (linea[i] != '\0' && linea[i] != '\n' && linea[i] != '\r' && linea[i] != ';') {
        char c = linea[i];
        struct Token *t;
        size_t j = 0;

        if (isspace((unsigned char)c)) {
            i++;
            continue;
        }

        if (count >= maxTokens) {
            return -1;
        }
        t = &tokens[count++];
        t->valor = 0;

        if (c == ',' || c == '[' || c == ']' || c == '+' || c == '-' || c == '*' || c == '/') {
            if (c == ',') {
                t->tipo = TOK_COMA;
            } else if (c == '[') {
                t->tipo = TOK_CORCHETE_IZQ;
            } else if (c == ']') {
                t->tipo = TOK_CORCHETE_DER;
            } else {
                t->tipo = TOK_OPERADOR;
            }
            t->lexema[0] = c;
            t->lexema[1] = '\0';
            i++;
        } else if (isdigit((unsigned char)c)) {
            while (esIdentificador(linea[i]) && j < MAX_NOMBRE - 1) {
                t->lexema[j++] = linea[i++];
            }
            t->lexema[j] = '\0';
            t->tipo = convertirNumero(t->lexema, &t->valor) ? TOK_NUMERO : TOK_DESCONOCIDO;
        } else if (esIdentificador(c)) {
            while (esIdentificador(linea[i]) && j < MAX_NOMBRE - 1) {
                t->lexema[j++] = linea[i++];
            }
            t->lexema[j] = '\0';
            if (linea[i] == ':') {
                i++;
                t->tipo = TOK_ETIQUETA;
            } else {
                t->tipo = TOK_PALABRA;
            }
        } else {
            t->tipo = TOK_DESCONOCIDO;
            t->lexema[0] = c;
            t->lexema[1] = '\0';
            i++;
        }
    }
    return count;
}

// ---------- Lector de tokens ----------

struct Parser {
    const struct Token *tok;
    int n;
    int idx;
    struct LineaClasif *res;
};

static int hayToken(const struct Parser *p) {
    return p->idx < p->n;
}

static int esTipo(const struct Parser *p, enum TipoToken t) {
    return p->idx < p->n && p->tok[p->idx].tipo == t;
}

static int esOperador(const struct Parser *p, char c) {
    return esTipo(p, TOK_OPERADOR) && p->tok[p->idx].lexema[0] == c;
}

// Lee un numero con signo opcional
static int leerNumero(struct Parser *p, long *valor) {
    int neg = 0;
    if (esOperador(p, '-')) {
        neg = 1;
        p->idx++;
    }
    if (!esTipo(p, TOK_NUMERO)) {
        return 0;
    }
    *valor = neg ? -p->tok[p->idx].valor : p->tok[p->idx].valor;
    p->idx++;
    return 1;
}

// Lee el contenido entre corchetes: [reg], [reg+n], [reg-n], [n] o [etiqueta]
static void leerMemoria(struct Parser *p, struct Operando *op) {
    struct LineaClasif *r = p->res;
    const struct InfoRegistro *reg;

    op->tipo = OP_MEMORIA;
    p->idx++;  // consume '['

    reg = esTipo(p, TOK_PALABRA) ? buscarRegistro(p->tok[p->idx].lexema) : NULL;

    if (reg != NULL) {
        p->idx++;
        if (reg->bits != 32) {
            reportarError(r, "en una direccion solo se permiten registros de 32 bits", NULL);
            return;
        }
        op->base = reg->codigo;
        if (esOperador(p, '+') || esOperador(p, '-')) {
            if (esOperador(p, '+')) {
                p->idx++;
            }
            if (!leerNumero(p, &op->valor)) {
                reportarError(r, "se esperaba un desplazamiento numerico", NULL);
                return;
            }
        }
    } else if (esTipo(p, TOK_NUMERO)) {
        op->valor = p->tok[p->idx].valor;
        p->idx++;
    } else if (esTipo(p, TOK_PALABRA)) {
        snprintf(op->nombre, MAX_NOMBRE, "%s", p->tok[p->idx].lexema);
        p->idx++;
    } else {
        reportarError(r, "contenido de [] no valido", NULL);
        return;
    }

    if (!esTipo(p, TOK_CORCHETE_DER)) {
        reportarError(r, "falta ']'", NULL);
        return;
    }
    p->idx++;
}

// Lee un operando: registro, inmediato, etiqueta o memoria (con BYTE/DWORD opcional)
static void leerOperando(struct Parser *p, struct Operando *op) {
    struct LineaClasif *r = p->res;
    const struct Token *t;
    const struct InfoRegistro *reg;
    int tamano = 0;

    if (!hayToken(p)) {
        reportarError(r, "falta un operando", NULL);
        return;
    }
    t = &p->tok[p->idx];

    // Prefijo de tamano: BYTE [...] o DWORD [...]
    if (t->tipo == TOK_PALABRA && p->idx + 1 < p->n && p->tok[p->idx + 1].tipo == TOK_CORCHETE_IZQ) {
        if (igual(t->lexema, "byte")) {
            tamano = 8;
        } else if (igual(t->lexema, "dword")) {
            tamano = 32;
        } else {
            reportarError(r, "tamano no soportado (use BYTE o DWORD)", t->lexema);
            return;
        }
        p->idx++;
        t = &p->tok[p->idx];
    }

    switch (t->tipo) {
        case TOK_PALABRA:
            reg = buscarRegistro(t->lexema);
            if (reg != NULL) {
                op->tipo = (reg->bits == 32) ? OP_REG32 : OP_REG8;
                op->reg = reg->codigo;
            } else {
                op->tipo = OP_ETIQUETA;
                snprintf(op->nombre, MAX_NOMBRE, "%s", t->lexema);
            }
            p->idx++;
            break;

        case TOK_NUMERO:
            op->tipo = OP_INMEDIATO;
            op->valor = t->valor;
            p->idx++;
            break;

        case TOK_OPERADOR:
            if (t->lexema[0] == '-' && leerNumero(p, &op->valor)) {
                op->tipo = OP_INMEDIATO;
            } else {
                reportarError(r, "operando no valido", t->lexema);
            }
            break;

        case TOK_CORCHETE_IZQ:
            leerMemoria(p, op);
            op->tamano = tamano;
            break;

        default:
            reportarError(r, "operando no valido", t->lexema);
            break;
    }
}

// Lee "destino, origen". Si falta la coma, da error.
static void leerDosOperandos(struct Parser *p) {
    struct LineaClasif *r = p->res;

    leerOperando(p, &r->op1);
    if (r->error) {
        return;
    }
    r->numOperandos = 1;

    if (!hayToken(p)) {
        reportarError(r, "falta el segundo operando", NULL);
        return;
    }
    if (!esTipo(p, TOK_COMA)) {
        reportarError(r, "falta la coma entre los operandos", NULL);
        return;
    }
    p->idx++;

    leerOperando(p, &r->op2);
    if (r->error) {
        return;
    }
    r->numOperandos = 2;
}

static void leerUnOperando(struct Parser *p) {
    struct LineaClasif *r = p->res;

    leerOperando(p, &r->op1);
    if (!r->error) {
        r->numOperandos = 1;
    }
}

// Lista de valores para DB, DW, DD separados por comas
static void leerListaDatos(struct Parser *p) {
    struct LineaClasif *r = p->res;
    long v;

    for (;;) {
        if (r->numDatos >= MAX_DATOS) {
            reportarError(r, "demasiados valores en la linea de datos", NULL);
            return;
        }
        if (!leerNumero(p, &v)) {
            reportarError(r, "se esperaba un numero en la lista de datos", NULL);
            return;
        }
        r->datos[r->numDatos++] = v;

        if (!esTipo(p, TOK_COMA)) {
            return;
        }
        p->idx++;
    }
}

// BITS y SECTION
static void leerDirectiva(struct Parser *p) {
    struct LineaClasif *r = p->res;

    if (r->mnemonico == M_BITS) {
        r->tipo = DIRECTIVA;
        if (esTipo(p, TOK_NUMERO)) {
            p->idx++;  // el valor se ignora
        }
        return;
    }

    // SECTION
    r->tipo = CAMBIO_SECCION;
    if (!esTipo(p, TOK_PALABRA)) {
        reportarError(r, "se esperaba el nombre de la seccion", NULL);
        return;
    }
    snprintf(r->op1.nombre, MAX_NOMBRE, "%s", p->tok[p->idx].lexema);

    if (igual(r->op1.nombre, ".data")) {
        r->seccion = DATOS;
    } else if (igual(r->op1.nombre, ".text") || igual(r->op1.nombre, ".code")) {
        r->seccion = CODIGO;
    } else {
        reportarError(r, "seccion desconocida", r->op1.nombre);
        return;
    }
    p->idx++;
}

struct LineaClasif analizarLinea(const char linea[], int numeroLinea) {
    struct Token tokens[MAX_TOKENS];
    struct LineaClasif res;
    struct Parser p;
    int n;

    memset(&res, 0, sizeof(res));
    res.numeroLinea = numeroLinea;
    res.tipo = COMENTARIO;
    res.mnemonico = M_DESCONOCIDO;
    res.seccion = CODIGO;
    res.op1.base = -1;
    res.op1.reg = -1;
    res.op2.base = -1;
    res.op2.reg = -1;

    n = tokenizarLinea(linea, tokens, MAX_TOKENS);
    if (n < 0) {
        reportarError(&res, "linea demasiado larga o con demasiados elementos", NULL);
        return res;
    }
    if (n == 0) {
        return res;  // linea vacia o solo comentario
    }

    p.tok = tokens;
    p.n = n;
    p.idx = 0;
    p.res = &res;

    // 1. Etiqueta opcional al inicio
    if (tokens[0].tipo == TOK_ETIQUETA) {
        snprintf(res.etiqueta, MAX_NOMBRE, "%s", tokens[0].lexema);
        p.idx = 1;
        if (!hayToken(&p)) {
            res.tipo = ETIQUETA;
            return res;
        }
    }

    // 2. Mnemonico o directiva
    switch (tokens[p.idx].tipo) {
        case TOK_PALABRA:
            break;
        case TOK_ETIQUETA:
            reportarError(&res, "etiqueta repetida en la misma linea", tokens[p.idx].lexema);
            return res;
        default:
            reportarError(&res, "se esperaba una instruccion o directiva, no", tokens[p.idx].lexema);
            return res;
    }

    snprintf(res.operacion, sizeof(res.operacion), "%s", tokens[p.idx].lexema);
    res.mnemonico = buscarMnemonico(tokens[p.idx].lexema);
    if (res.mnemonico == M_DESCONOCIDO) {
        reportarError(&res, "instruccion o directiva desconocida", tokens[p.idx].lexema);
        return res;
    }
    p.idx++;

    // 3. Operandos segun el mnemonico
    switch (res.mnemonico) {
        case M_MOV:
        case M_ADD:
        case M_SUB:
        case M_CMP:
            res.tipo = INSTRUCCION;
            leerDosOperandos(&p);
            break;

        case M_JMP:
            res.tipo = INSTRUCCION;
            leerUnOperando(&p);
            if (!res.error && res.op1.tipo != OP_ETIQUETA) {
                reportarError(&res, "JMP requiere una etiqueta como destino", NULL);
            }
            break;

        case M_NOP:
            res.tipo = INSTRUCCION;
            break;

        case M_BITS:
        case M_SECTION:
            leerDirectiva(&p);
            break;

        case M_DB:
        case M_DW:
        case M_DD:
            res.tipo = DATO;
            leerListaDatos(&p);
            break;

        default:
            break;
    }

    // 4. Nada debe sobrar al final de la linea
    if (!res.error && hayToken(&p)) {
        reportarError(&res, "texto sobrante al final de la linea", tokens[p.idx].lexema);
    }

    return res;
}
