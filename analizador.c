/*
 * analizador.c
 * Implementa el analisis de cada linea en tres fases: tokenizacion,
 * busqueda de registros y mnemonicos, y analisis sintactico de operandos.
 */
#include "analizador.h"           /* Declaraciones publicas del modulo */
#include <stdio.h>                /* snprintf */
#include <stdlib.h>               /* strtol */
#include <string.h>               /* strlen, memcpy, memset */
#include <ctype.h>                /* tolower, isspace, isdigit, isalnum */

/* Entrada de la tabla de registros */
struct InfoRegistro {
    const char *nombre;   /* Nombre del registro en minusculas */
    int codigo;           /* Codigo IA-32 del registro (0 a 7) */
    int bits;             /* Ancho del registro: 32 u 8 */
};

/* Tabla con los 16 registros soportados: 8 de 32 bits y 8 de 8 bits */
static const struct InfoRegistro tablaRegistros[] = {
    {"eax", 0, 32}, {"ecx", 1, 32}, {"edx", 2, 32}, {"ebx", 3, 32},
    {"esp", 4, 32}, {"ebp", 5, 32}, {"esi", 6, 32}, {"edi", 7, 32},
    {"al", 0, 8},   {"cl", 1, 8},   {"dl", 2, 8},   {"bl", 3, 8},
    {"ah", 4, 8},   {"ch", 5, 8},   {"dh", 6, 8},   {"bh", 7, 8}
};

/* Cantidad de elementos de tablaRegistros, calculada en tiempo de compilacion */
#define TOTAL_REGISTROS ((int)(sizeof(tablaRegistros) / sizeof(tablaRegistros[0])))

/*
 * igual
 * Compara dos cadenas ignorando mayusculas y minusculas.
 * Devuelve 1 si son iguales, 0 si no.
 */
static int igual(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {                          /* Recorre mientras ninguna cadena termine */
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {  /* Compara caracter en minusculas */
            return 0;                                           /* Si difieren, no son iguales */
        }
        a++;                                                    /* Avanza al siguiente caracter de a */
        b++;                                                    /* Avanza al siguiente caracter de b */
    }
    return *a == '\0' && *b == '\0';                            /* Iguales solo si ambas terminaron juntas */
}

/*
 * buscarRegistro
 * Busca un nombre en la tabla de registros.
 * Devuelve un apuntador a la entrada encontrada, o NULL si no es registro.
 */
static const struct InfoRegistro *buscarRegistro(const char *nombre) {
    int i;                                                      /* Indice de recorrido */
    for (i = 0; i < TOTAL_REGISTROS; i++) {                     /* Revisa cada registro de la tabla */
        if (igual(nombre, tablaRegistros[i].nombre)) {          /* Si coincide el nombre */
            return &tablaRegistros[i];                          /* Devuelve su entrada */
        }
    }
    return NULL;                                                /* No se encontro: no es registro */
}

/*
 * buscarMnemonico
 * Asocia una palabra con su mnemonico o directiva.
 * Devuelve el valor de enum Mnemonico, o M_DESCONOCIDO si no existe.
 */
static enum Mnemonico buscarMnemonico(const char *nombre) {
    /* Tabla local de mnemonicos y directivas con su valor de enum */
    static const struct {
        const char *nombre;             /* Texto del mnemonico */
        enum Mnemonico mnemonico;       /* Valor asociado */
    } tabla[] = {
        {"mov", M_MOV}, {"add", M_ADD}, {"sub", M_SUB}, {"cmp", M_CMP},
        {"jmp", M_JMP}, {"nop", M_NOP}, {"bits", M_BITS}, {"section", M_SECTION},
        {"db", M_DB}, {"dw", M_DW}, {"dd", M_DD}
    };
    int i;                                                      /* Indice de recorrido */
    int n = (int)(sizeof(tabla) / sizeof(tabla[0]));            /* Cantidad de entradas */

    for (i = 0; i < n; i++) {                                   /* Revisa cada entrada */
        if (igual(nombre, tabla[i].nombre)) {                   /* Si el nombre coincide */
            return tabla[i].mnemonico;                          /* Devuelve su mnemonico */
        }
    }
    return M_DESCONOCIDO;                                       /* No existe en la tabla */
}

/*
 * reportarError
 * Marca la linea con error y guarda el mensaje. Si ya habia un error,
 * no hace nada, para conservar solo el primero.
 *   linea   : linea clasificada que se marca.
 *   mensaje : descripcion del error.
 *   detalle : texto extra (por ejemplo, el token problematico); puede ser NULL.
 */
void reportarError(struct LineaClasif *linea, const char *mensaje, const char *detalle) {
    if (linea->error) {                                         /* Ya hay un error guardado: no lo reemplaza */
        return;
    }
    linea->error = 1;                                           /* Marca la linea como erronea */
    if (detalle != NULL) {                                      /* Si hay detalle, lo agrega entre comillas simples */
        snprintf(linea->mensajeError, MAX_MENSAJE, "%s '%s'", mensaje, detalle);
    } else {                                                    /* Si no, solo el mensaje */
        snprintf(linea->mensajeError, MAX_MENSAJE, "%s", mensaje);
    }
}

/*
 * esIdentificador
 * Indica si un caracter puede formar parte de un nombre o de un numero:
 * letras, digitos, guion bajo o punto.
 * Devuelve 1 si lo es, 0 si no.
 */
static int esIdentificador(char c) {
    return isalnum((unsigned char)c) || c == '_' || c == '.';   /* Letra, digito, '_' o '.' */
}

/*
 * convertirNumero
 * Convierte un lexema a numero. Acepta decimal (123), hexadecimal con
 * prefijo (0x7B) y hexadecimal con sufijo (7Bh).
 *   lex   : texto del numero.
 *   valor : donde se guarda el resultado.
 * Devuelve 1 si la conversion fue completa, 0 si no.
 */
static int convertirNumero(const char *lex, long *valor) {
    char copia[MAX_NOMBRE];                  /* Copia temporal para quitar el sufijo h */
    const char *cuerpo = lex;                /* Parte del texto que se convertira */
    size_t n = strlen(lex);                  /* Longitud del lexema */
    int base = 10;                           /* Base por defecto: decimal */
    char *fin;                               /* Apuntara al primer caracter no convertido */

    if (n > 2 && lex[0] == '0' && (lex[1] == 'x' || lex[1] == 'X')) {  /* Prefijo 0x: hexadecimal */
        cuerpo = lex + 2;                    /* Salta el prefijo 0x */
        base = 16;
    } else if (n > 1 && (lex[n - 1] == 'h' || lex[n - 1] == 'H')) {    /* Sufijo h: hexadecimal */
        memcpy(copia, lex, n - 1);           /* Copia todo menos la h final */
        copia[n - 1] = '\0';                 /* Cierra la cadena copiada */
        cuerpo = copia;                      /* Convierte la copia sin la h */
        base = 16;
    }

    *valor = strtol(cuerpo, &fin, base);     /* Convierte el texto en numero */
    return *fin == '\0' && fin != cuerpo;    /* Valido si se consumio todo y hubo al menos un digito */
}

/*
 * tokenizarLinea
 * Recorre la linea caracter por caracter y la divide en tokens.
 * Ignora espacios y todo lo que sigue a ';'.
 * Devuelve la cantidad de tokens, o -1 si se supera maxTokens.
 */
int tokenizarLinea(const char linea[], struct Token tokens[], int maxTokens) {
    int count = 0;                           /* Cantidad de tokens generados */
    size_t i = 0;                            /* Posicion actual en la linea */

    /* Continua hasta fin de cadena, salto de linea, retorno de carro o comentario */
    while (linea[i] != '\0' && linea[i] != '\n' && linea[i] != '\r' && linea[i] != ';') {
        char c = linea[i];                   /* Caracter que se esta analizando */
        struct Token *t;                     /* Token que se va a llenar */
        size_t j = 0;                        /* Posicion dentro del lexema */

        if (isspace((unsigned char)c)) {     /* Los espacios separan tokens y no se guardan */
            i++;
            continue;
        }

        if (count >= maxTokens) {            /* Si ya no caben mas tokens */
            return -1;                       /* Devuelve error */
        }
        t = &tokens[count++];                /* Apunta al siguiente lugar libre y cuenta el token */
        t->valor = 0;                        /* Valor inicial en cero */

        if (c == ',' || c == '[' || c == ']' || c == '+' || c == '-' || c == '*' || c == '/') {
            /* Signos de puntuacion y operadores: un solo caracter */
            if (c == ',') {
                t->tipo = TOK_COMA;
            } else if (c == '[') {
                t->tipo = TOK_CORCHETE_IZQ;
            } else if (c == ']') {
                t->tipo = TOK_CORCHETE_DER;
            } else {
                t->tipo = TOK_OPERADOR;
            }
            t->lexema[0] = c;                /* Guarda el caracter como lexema */
            t->lexema[1] = '\0';             /* Termina la cadena */
            i++;                             /* Avanza un caracter */
        } else if (isdigit((unsigned char)c)) {
            /* Empieza con digito: se lee todo el lexema numerico */
            while (esIdentificador(linea[i]) && j < MAX_NOMBRE - 1) {
                t->lexema[j++] = linea[i++]; /* Copia caracter por caracter sin pasar del limite */
            }
            t->lexema[j] = '\0';             /* Termina el lexema */
            /* Si se puede convertir es numero; si no, token desconocido */
            t->tipo = convertirNumero(t->lexema, &t->valor) ? TOK_NUMERO : TOK_DESCONOCIDO;
        } else if (esIdentificador(c)) {
            /* Empieza con letra, '_' o '.': se lee un identificador */
            while (esIdentificador(linea[i]) && j < MAX_NOMBRE - 1) {
                t->lexema[j++] = linea[i++]; /* Copia el identificador */
            }
            t->lexema[j] = '\0';             /* Termina el lexema */
            if (linea[i] == ':') {           /* Si le sigue ':' es una etiqueta */
                i++;                         /* Consume los dos puntos */
                t->tipo = TOK_ETIQUETA;
            } else {                         /* Si no, es palabra (mnemonico, registro, seccion) */
                t->tipo = TOK_PALABRA;
            }
        } else {
            /* Cualquier otro caracter no reconocido */
            t->tipo = TOK_DESCONOCIDO;
            t->lexema[0] = c;                /* Guarda el caracter */
            t->lexema[1] = '\0';
            i++;                             /* Avanza para no quedarse en bucle */
        }
    }
    return count;                            /* Devuelve la cantidad de tokens encontrados */
}

/* ---------- Lector de tokens ---------- */

/* Estado del lector: tokens de la linea, cuantos son y en cual va */
struct Parser {
    const struct Token *tok;  /* Arreglo de tokens de la linea */
    int n;                    /* Cantidad total de tokens */
    int idx;                  /* Indice del token actual */
    struct LineaClasif *res;  /* Resultado que se va llenando */
};

/* Devuelve 1 si aun quedan tokens por leer, 0 si ya se termino */
static int hayToken(const struct Parser *p) {
    return p->idx < p->n;
}

/* Devuelve 1 si el token actual existe y es del tipo t */
static int esTipo(const struct Parser *p, enum TipoToken t) {
    return p->idx < p->n && p->tok[p->idx].tipo == t;
}

/* Devuelve 1 si el token actual es un operador con el caracter c */
static int esOperador(const struct Parser *p, char c) {
    return esTipo(p, TOK_OPERADOR) && p->tok[p->idx].lexema[0] == c;
}

/*
 * leerNumero
 * Lee un numero con signo opcional (por ejemplo -5 o 10).
 * Devuelve 1 si lo leyo, 0 si no habia un numero.
 */
static int leerNumero(struct Parser *p, long *valor) {
    int neg = 0;                                /* Bandera: 1 si hay signo menos */
    if (esOperador(p, '-')) {                   /* Si el token actual es '-' */
        neg = 1;
        p->idx++;                               /* Consume el signo */
    }
    if (!esTipo(p, TOK_NUMERO)) {               /* Debe seguir un numero */
        return 0;
    }
    *valor = neg ? -p->tok[p->idx].valor : p->tok[p->idx].valor;  /* Aplica el signo */
    p->idx++;                                   /* Consume el numero */
    return 1;
}

/*
 * leerMemoria
 * Lee lo que va entre corchetes: [reg], [reg+n], [reg-n], [n] o [etiqueta].
 * Llena op con el tipo OP_MEMORIA y reporta error si la forma no es valida.
 */
static void leerMemoria(struct Parser *p, struct Operando *op) {
    struct LineaClasif *r = p->res;             /* Atajo al resultado de la linea */
    const struct InfoRegistro *reg;             /* Registro encontrado dentro de los corchetes */

    op->tipo = OP_MEMORIA;                      /* Marca el operando como memoria */
    p->idx++;  /* Consume el '[' */

    /* Si el primer token es un registro, lo busca; si no, deja reg en NULL */
    reg = esTipo(p, TOK_PALABRA) ? buscarRegistro(p->tok[p->idx].lexema) : NULL;

    if (reg != NULL) {                          /* Caso [registro...] */
        p->idx++;                               /* Consume el registro */
        if (reg->bits != 32) {                  /* Solo se permiten registros de 32 bits como base */
            reportarError(r, "en una direccion solo se permiten registros de 32 bits", NULL);
            return;
        }
        op->base = reg->codigo;                 /* Guarda el codigo del registro base */
        if (esOperador(p, '+') || esOperador(p, '-')) {  /* Hay desplazamiento */
            if (esOperador(p, '+')) {
                p->idx++;                       /* Consume el '+' (el '-' lo consume leerNumero) */
            }
            if (!leerNumero(p, &op->valor)) {   /* Lee el desplazamiento numerico */
                reportarError(r, "se esperaba un desplazamiento numerico", NULL);
                return;
            }
        }
    } else if (esTipo(p, TOK_NUMERO)) {         /* Caso [numero]: direccion directa */
        op->valor = p->tok[p->idx].valor;       /* Guarda la direccion */
        p->idx++;
    } else if (esTipo(p, TOK_PALABRA)) {        /* Caso [etiqueta]: direccion por nombre */
        snprintf(op->nombre, MAX_NOMBRE, "%s", p->tok[p->idx].lexema);
        p->idx++;
    } else {                                    /* Cualquier otra cosa no es valida dentro de [] */
        reportarError(r, "contenido de [] no valido", NULL);
        return;
    }

    if (!esTipo(p, TOK_CORCHETE_DER)) {         /* Debe cerrar con ']' */
        reportarError(r, "falta ']'", NULL);
        return;
    }
    p->idx++;                                   /* Consume el ']' */
}

/*
 * leerOperando
 * Lee un operando: registro, inmediato, etiqueta o memoria.
 * Acepta el prefijo opcional BYTE o DWORD antes de los corchetes.
 */
static void leerOperando(struct Parser *p, struct Operando *op) {
    struct LineaClasif *r = p->res;             /* Atajo al resultado de la linea */
    const struct Token *t;                      /* Token actual del operando */
    const struct InfoRegistro *reg;             /* Registro encontrado, si lo hay */
    int tamano = 0;                             /* 8 o 32 si hay prefijo BYTE/DWORD, 0 si no */

    if (!hayToken(p)) {                         /* No queda nada: falta el operando */
        reportarError(r, "falta un operando", NULL);
        return;
    }
    t = &p->tok[p->idx];                        /* Token que se va a interpretar */

    /* Prefijo de tamano: una palabra seguida de '[' como BYTE [...] o DWORD [...] */
    if (t->tipo == TOK_PALABRA && p->idx + 1 < p->n && p->tok[p->idx + 1].tipo == TOK_CORCHETE_IZQ) {
        if (igual(t->lexema, "byte")) {
            tamano = 8;
        } else if (igual(t->lexema, "dword")) {
            tamano = 32;
        } else {                                /* Otro prefijo no esta soportado */
            reportarError(r, "tamano no soportado (use BYTE o DWORD)", t->lexema);
            return;
        }
        p->idx++;                               /* Consume el prefijo */
        t = &p->tok[p->idx];                    /* El operando real es el token que sigue (el '[') */
    }

    switch (t->tipo) {
        case TOK_PALABRA:                       /* Puede ser registro o etiqueta */
            reg = buscarRegistro(t->lexema);
            if (reg != NULL) {                  /* Es registro */
                op->tipo = (reg->bits == 32) ? OP_REG32 : OP_REG8;  /* Segun su ancho */
                op->reg = reg->codigo;          /* Guarda su codigo */
            } else {                            /* No es registro: es una etiqueta */
                op->tipo = OP_ETIQUETA;
                snprintf(op->nombre, MAX_NOMBRE, "%s", t->lexema);
            }
            p->idx++;                           /* Consume el token */
            break;

        case TOK_NUMERO:                        /* Valor inmediato */
            op->tipo = OP_INMEDIATO;
            op->valor = t->valor;
            p->idx++;
            break;

        case TOK_OPERADOR:                      /* Solo se acepta un '-' seguido de numero (inmediato negativo) */
            if (t->lexema[0] == '-' && leerNumero(p, &op->valor)) {
                op->tipo = OP_INMEDIATO;
            } else {
                reportarError(r, "operando no valido", t->lexema);
            }
            break;

        case TOK_CORCHETE_IZQ:                  /* Direccion de memoria entre corchetes */
            leerMemoria(p, op);
            op->tamano = tamano;                /* Guarda el tamano declarado (0 si no hubo prefijo) */
            break;

        default:                                /* Cualquier otro token no sirve como operando */
            reportarError(r, "operando no valido", t->lexema);
            break;
    }
}

/*
 * leerDosOperandos
 * Lee la forma "destino, origen" de MOV, ADD, SUB y CMP.
 * Reporta error si falta la coma o alguno de los operandos.
 */
static void leerDosOperandos(struct Parser *p) {
    struct LineaClasif *r = p->res;             /* Atajo al resultado de la linea */

    leerOperando(p, &r->op1);                   /* Lee el destino */
    if (r->error) {                             /* Si hubo error, se detiene */
        return;
    }
    r->numOperandos = 1;                        /* Ya hay un operando valido */

    if (!hayToken(p)) {                         /* No hay mas tokens: falta el segundo operando */
        reportarError(r, "falta el segundo operando", NULL);
        return;
    }
    if (!esTipo(p, TOK_COMA)) {                 /* Debe venir una coma entre los dos operandos */
        reportarError(r, "falta la coma entre los operandos", NULL);
        return;
    }
    p->idx++;                                   /* Consume la coma */

    leerOperando(p, &r->op2);                   /* Lee el origen */
    if (r->error) {
        return;
    }
    r->numOperandos = 2;                        /* Ambos operandos son validos */
}

/*
 * leerUnOperando
 * Lee un solo operando (usado por JMP).
 */
static void leerUnOperando(struct Parser *p) {
    struct LineaClasif *r = p->res;             /* Atajo al resultado de la linea */

    leerOperando(p, &r->op1);                   /* Lee el unico operando */
    if (!r->error) {                            /* Si fue valido, lo cuenta */
        r->numOperandos = 1;
    }
}

/*
 * leerListaDatos
 * Lee la lista de numeros de DB, DW o DD separados por comas.
 * Guarda cada valor en r->datos[] hasta MAX_DATOS.
 */
static void leerListaDatos(struct Parser *p) {
    struct LineaClasif *r = p->res;             /* Atajo al resultado de la linea */
    long v;                                     /* Valor leido en cada vuelta */

    for (;;) {                                  /* Repite hasta encontrar el fin de la lista */
        if (r->numDatos >= MAX_DATOS) {         /* Ya no cabe otro valor */
            reportarError(r, "demasiados valores en la linea de datos", NULL);
            return;
        }
        if (!leerNumero(p, &v)) {               /* Cada elemento debe ser un numero */
            reportarError(r, "se esperaba un numero en la lista de datos", NULL);
            return;
        }
        r->datos[r->numDatos++] = v;            /* Guarda el valor y cuenta uno mas */

        if (!esTipo(p, TOK_COMA)) {             /* Si no hay coma, la lista termino */
            return;
        }
        p->idx++;                               /* Consume la coma y sigue con el siguiente valor */
    }
}

/*
 * leerDirectiva
 * Procesa BITS (se ignora su valor) y SECTION (cambia .text/.code o .data).
 */
static void leerDirectiva(struct Parser *p) {
    struct LineaClasif *r = p->res;             /* Atajo al resultado de la linea */

    if (r->mnemonico == M_BITS) {               /* Directiva BITS */
        r->tipo = DIRECTIVA;                    /* Se clasifica como directiva */
        if (esTipo(p, TOK_NUMERO)) {            /* Si trae un numero (por ejemplo 32) */
            p->idx++;                           /* Lo consume y lo ignora */
        }
        return;
    }

    /* Directiva SECTION */
    r->tipo = CAMBIO_SECCION;                   /* La linea cambia de seccion */
    if (!esTipo(p, TOK_PALABRA)) {              /* Debe venir el nombre de la seccion */
        reportarError(r, "se esperaba el nombre de la seccion", NULL);
        return;
    }
    snprintf(r->op1.nombre, MAX_NOMBRE, "%s", p->tok[p->idx].lexema);  /* Guarda el nombre */

    if (igual(r->op1.nombre, ".data")) {        /* .data: segmento de datos */
        r->seccion = DATOS;
    } else if (igual(r->op1.nombre, ".text") || igual(r->op1.nombre, ".code")) {  /* .text o .code: codigo */
        r->seccion = CODIGO;
    } else {                                    /* Cualquier otro nombre no es valido */
        reportarError(r, "seccion desconocida", r->op1.nombre);
        return;
    }
    p->idx++;                                   /* Consume el nombre de la seccion */
}

/*
 * analizarLinea
 * Punto de entrada del analisis. Clasifica una linea completa y devuelve
 * una LineaClasif con su tipo, operandos o el error encontrado.
 *   linea        : texto de la linea leida con fgets.
 *   numeroLinea  : numero de esa linea en el archivo (para los mensajes).
 */
struct LineaClasif analizarLinea(const char linea[], int numeroLinea) {
    struct Token tokens[MAX_TOKENS];            /* Tokens de la linea */
    struct LineaClasif res;                     /* Resultado que se devolvera */
    struct Parser p;                            /* Lector de tokens */
    int n;                                      /* Cantidad de tokens encontrados */

    memset(&res, 0, sizeof(res));               /* Pone todos los campos en cero */
    res.numeroLinea = numeroLinea;              /* Guarda el numero de linea */
    res.tipo = COMENTARIO;                      /* Por defecto la linea no tiene codigo */
    res.mnemonico = M_DESCONOCIDO;              /* Aun no se sabe que instruccion es */
    res.seccion = CODIGO;                       /* Seccion por defecto */
    res.op1.base = -1;                          /* -1 indica que no hay registro base */
    res.op1.reg = -1;                           /* -1 indica que no hay registro */
    res.op2.base = -1;
    res.op2.reg = -1;

    n = tokenizarLinea(linea, tokens, MAX_TOKENS);  /* Divide la linea en tokens */
    if (n < 0) {                                /* Demasiados tokens o linea muy larga */
        reportarError(&res, "linea demasiado larga o con demasiados elementos", NULL);
        return res;
    }
    if (n == 0) {
        return res;  /* Linea vacia o solo comentario: se queda como COMENTARIO */
    }

    p.tok = tokens;                             /* El lector apunta a los tokens */
    p.n = n;                                    /* Cantidad de tokens */
    p.idx = 0;                                  /* Empieza en el primero */
    p.res = &res;                               /* Escribe el resultado en res */

    /* 1. Etiqueta opcional al inicio de la linea */
    if (tokens[0].tipo == TOK_ETIQUETA) {
        snprintf(res.etiqueta, MAX_NOMBRE, "%s", tokens[0].lexema);  /* Guarda el nombre de la etiqueta */
        p.idx = 1;                              /* Continua despues de la etiqueta */
        if (!hayToken(&p)) {                    /* Si la etiqueta es lo unico en la linea */
            res.tipo = ETIQUETA;                /* La linea solo define una etiqueta */
            return res;
        }
    }

    /* 2. Mnemonico o directiva */
    switch (tokens[p.idx].tipo) {
        case TOK_PALABRA:                       /* Lo esperado: una palabra */
            break;
        case TOK_ETIQUETA:                      /* Dos etiquetas en la misma linea */
            reportarError(&res, "etiqueta repetida en la misma linea", tokens[p.idx].lexema);
            return res;
        default:                                /* Cualquier otra cosa no es una instruccion */
            reportarError(&res, "se esperaba una instruccion o directiva, no", tokens[p.idx].lexema);
            return res;
    }

    snprintf(res.operacion, sizeof(res.operacion), "%s", tokens[p.idx].lexema);  /* Guarda el texto original */
    res.mnemonico = buscarMnemonico(tokens[p.idx].lexema);                       /* Busca su valor en el enum */
    if (res.mnemonico == M_DESCONOCIDO) {       /* No existe en la tabla */
        reportarError(&res, "instruccion o directiva desconocida", tokens[p.idx].lexema);
        return res;
    }
    p.idx++;                                    /* Consume el mnemonico */

    /* 3. Operandos segun el mnemonico */
    switch (res.mnemonico) {
        case M_MOV:                             /* Estas cuatro llevan destino y origen */
        case M_ADD:
        case M_SUB:
        case M_CMP:
            res.tipo = INSTRUCCION;
            leerDosOperandos(&p);
            break;

        case M_JMP:                             /* JMP lleva un solo operando */
            res.tipo = INSTRUCCION;
            leerUnOperando(&p);
            if (!res.error && res.op1.tipo != OP_ETIQUETA) {  /* El destino de JMP debe ser etiqueta */
                reportarError(&res, "JMP requiere una etiqueta como destino", NULL);
            }
            break;

        case M_NOP:                             /* NOP no lleva operandos */
            res.tipo = INSTRUCCION;
            break;

        case M_BITS:                            /* Directivas de modo y seccion */
        case M_SECTION:
            leerDirectiva(&p);
            break;

        case M_DB:                              /* Directivas de datos */
        case M_DW:
        case M_DD:
            res.tipo = DATO;
            leerListaDatos(&p);
            break;

        default:                                /* No deberia llegar aqui: todos los casos estan cubiertos */
            break;
    }

    /* 4. Nada debe sobrar al final de la linea */
    if (!res.error && hayToken(&p)) {           /* Si quedan tokens sin leer, hay texto de mas */
        reportarError(&res, "texto sobrante al final de la linea", tokens[p.idx].lexema);
    }

    return res;                                 /* Devuelve la clasificacion completa */
}