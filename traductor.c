/*
 * traductor.c
 * Motor de traduccion: genera los bytes IA-32 de cada instruccion y directiva
 * de datos, en formato little-endian, y resuelve las referencias hacia adelante.
 */
#include "traductor.h"            /* Declaraciones publicas del modulo */
#include "analizador.h"           /* reportarError */
#include <stdio.h>                /* printf en resolverPendientes */
#include <string.h>               /* memset, strcmp, snprintf */


/* Contexto de la traduccion de una linea: programa completo y direccion actual */
struct Entorno {
    struct Programa *prog;   /* Estado global: tabla de simbolos, lineas y pendientes */
    int direccion;           /* Direccion de la instruccion que se traduce */
};

/*
 * escribirByte
 * Agrega un byte al final del buffer. Si el buffer ya esta lleno, el byte se descarta.
 */
static void escribirByte(struct BufferCodigo *b, unsigned char v) {
    if (b->tamano < MAX_BYTES) {         /* Solo escribe si hay espacio */
        b->bytes[b->tamano++] = v;       /* Guarda el byte y avanza el contador */
    }
}

/*
 * escribirValor
 * Escribe un valor en little-endian usando la cantidad de bytes indicada.
 * Primero va el byte menos significativo.
 */
static void escribirValor(struct BufferCodigo *b, long valor, int bytes) {
    int k;                                                       /* Indice del byte que se escribe */
    for (k = 0; k < bytes; k++) {                                /* Repite por cada byte */
        escribirByte(b, (unsigned char)((valor >> (8 * k)) & 0xFF));  /* Extrae el byte k */
    }
}

/*
 * rangoValido
 * Verifica que un valor quepa en 1 o 2 bytes. Para 4 bytes siempre devuelve 1.
 * Rango de 8 bits: -128 a 255. Rango de 16 bits: -32768 a 65535.
 */
static int rangoValido(long v, int bytes) {
    if (bytes == 1) {                            /* Un byte */
        return v >= -128 && v <= 255;
    }
    if (bytes == 2) {                            /* Dos bytes */
        return v >= -32768 && v <= 65535;
    }
    return 1;                                    /* Cuatro bytes: no se verifica */
}

/*
 * buscarSimbolo
 * Busca una etiqueta en la tabla de simbolos del programa.
 * Devuelve un apuntador al simbolo, o NULL si aun no esta definido.
 */
static const struct Simbolo *buscarSimbolo(const struct Programa *prog, const char nombre[]) {
    int i;                                                       /* Indice de recorrido */
    for (i = 0; i < prog->totalSimbolos; i++) {                  /* Revisa todos los simbolos */
        if (strcmp(prog->simbolos[i].nombre, nombre) == 0) {     /* Coincide el nombre */
            return &prog->simbolos[i];                           /* Devuelve el simbolo */
        }
    }
    return NULL;                                                 /* No definida todavia */
}

/*
 * escribirEtiqueta
 * Escribe el valor de una etiqueta en el buffer.
 * Si ya esta definida, escribe su valor (absoluto o relativo) de inmediato.
 * Si aun no esta definida, escribe ceros y registra una referencia pendiente
 * para completarla al final del archivo.
 *   l      : linea que contiene la referencia (para errores).
 *   e      : contexto de traduccion.
 *   b      : buffer donde se escribe.
 *   nombre : etiqueta usada.
 *   bytes  : cuantos bytes ocupa el valor (1 o 4).
 *   tipo   : REF_ABSOLUTA o REF_RELATIVA (para JMP).
 * Devuelve 1 si todo salio bien, 0 si hubo error.
 */
static int escribirEtiqueta(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b,
                            const char nombre[], int bytes, enum TipoRef tipo) {
    const struct Simbolo *s = buscarSimbolo(e->prog, nombre);  /* Busca la etiqueta */
    struct RefPendiente *rp;                                    /* Entrada de pendiente, si hace falta */
    long valor;                                                 /* Valor que se va a escribir */
    int k;                                                      /* Indice para escribir ceros */

    if (s != NULL) {                                            /* La etiqueta ya esta definida */
        valor = s->direccion;                                   /* Empieza con su direccion */
        if (tipo == REF_RELATIVA) {                             /* Para JMP se calcula el desplazamiento */
            /* El desplazamiento es relativo al final de la instruccion */
            valor -= e->direccion + b->tamano + bytes;
        }
        if (bytes == 1 && !rangoValido(valor, 1)) {             /* El desplazamiento no cabe en 1 byte */
            reportarError(l, "valor fuera de rango para 8 bits", NULL);
            return 0;
        }
        escribirValor(b, valor, bytes);                         /* Escribe el valor ya calculado */
        return 1;
    }

    /* La etiqueta aun no esta definida: hay que guardar la referencia */
    if (e->prog->totalPendientes >= MAX_PENDIENTES) {           /* No hay espacio para otra pendiente */
        reportarError(l, "demasiadas referencias a etiquetas sin definir", NULL);
        return 0;
    }

    rp = &e->prog->pendientes[e->prog->totalPendientes++];      /* Toma la siguiente entrada libre y cuenta una mas */
    snprintf(rp->etiqueta, MAX_NOMBRE, "%s", nombre);           /* Nombre de la etiqueta que falta */
    rp->numeroLinea = l->numeroLinea;                           /* Linea del archivo donde aparece */
    rp->indiceLinea = e->prog->totalLineas;                     /* Posicion de la linea en programa.lineas */
    rp->posicion = b->tamano;                                   /* Byte dentro de la linea donde ira el valor */
    rp->tamano = bytes;                                         /* Cuantos bytes ocupa */
    rp->direccion = e->direccion;                               /* Direccion de la instruccion */
    rp->tipo = tipo;                                            /* Absoluta o relativa */

    for (k = 0; k < bytes; k++) {                               /* Reserva el espacio con ceros */
        escribirByte(b, 0);                                     /* Marcador temporal, se parchea despues */
    }
    return 1;
}

/*
 * escribirInmediato
 * Escribe un operando inmediato: un numero o una etiqueta.
 * Devuelve 1 si se escribio bien, 0 si hubo error.
 */
static int escribirInmediato(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b,
                             const struct Operando *o, int bytes) {
    if (o->tipo == OP_ETIQUETA) {                               /* El inmediato es una etiqueta */
        return escribirEtiqueta(l, e, b, o->nombre, bytes, REF_ABSOLUTA);  /* Direccion absoluta */
    }
    if (bytes == 1 && !rangoValido(o->valor, 1)) {              /* Numero que no cabe en 8 bits */
        reportarError(l, "valor fuera de rango para 8 bits", NULL);
        return 0;
    }
    escribirValor(b, o->valor, bytes);                          /* Escribe el numero en little-endian */
    return 1;
}

/*
 * codificarMemoria
 * Escribe el byte ModR/M, el byte SIB si hace falta y el desplazamiento
 * para una direccion indirecta.
 *   b    : buffer donde se escribe.
 *   reg  : registro o extension de opcode que va en el campo reg (0 a 7).
 *   base : registro base (0 a 7), o -1 si no hay base (direccion absoluta).
 *   disp : desplazamiento o direccion.
 */
static void codificarMemoria(struct BufferCodigo *b, int reg, int base, long disp) {
    unsigned char mod;                                          /* Campo mod del byte ModR/M */

    if (base < 0) {                                             /* Sin registro base */
        /* mod 00, rm 101: direccion absoluta de 32 bits */
        escribirByte(b, (unsigned char)((reg << 3) | 0x05));    /* ModR/M con rm = 101 */
        escribirValor(b, disp, 4);                              /* Direccion de 4 bytes */
        return;
    }

    if (disp == 0 && base != 5) {          /* Sin desplazamiento; EBP siempre lo necesita */
        mod = 0x00;                        /* mod 00: sin desplazamiento */
    } else if (disp >= -128 && disp <= 127) {
        mod = 0x40;                        /* mod 01: desplazamiento de 8 bits */
    } else {
        mod = 0x80;                        /* mod 10: desplazamiento de 32 bits */
    }

    escribirByte(b, (unsigned char)(mod | (reg << 3) | base));  /* Byte ModR/M: mod | reg | rm */
    if (base == 4) {                       /* ESP como base necesita el byte SIB */
        escribirByte(b, 0x24);             /* SIB que indica base ESP sin indice */
    }
    if (mod == 0x40) {                     /* Escribe el desplazamiento de 1 byte */
        escribirValor(b, disp, 1);
    } else if (mod == 0x80) {              /* Escribe el desplazamiento de 4 bytes */
        escribirValor(b, disp, 4);
    }
}

/*
 * escribirMemoria
 * Escribe la parte de memoria de una instruccion (ModR/M, SIB y desplazamiento).
 * Si el operando es [etiqueta], usa direccion absoluta y la resuelve al final.
 *   reg : valor del campo reg (registro o extension de opcode).
 *   m   : operando de memoria.
 * Devuelve 1 si se escribio bien, 0 si hubo error.
 */
static int escribirMemoria(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b,
                           int reg, const struct Operando *m) {
    if (m->nombre[0] != '\0') {                                 /* Operando del tipo [etiqueta] */
        /* Direccion absoluta: ModR/M con rm = 101 seguido de la direccion de 4 bytes */
        escribirByte(b, (unsigned char)((reg << 3) | 0x05));
        return escribirEtiqueta(l, e, b, m->nombre, 4, REF_ABSOLUTA);
    }
    codificarMemoria(b, reg, m->base, m->valor);                /* Caso [reg], [reg+n] o [n] */
    return 1;
}

/*
 * tamanoCoincide
 * Revisa que el tamano declarado en la memoria (BYTE o DWORD) coincida con el esperado.
 * Si el operando no declaro tamano (0), no hay nada que comparar.
 * Devuelve 1 si coincide, 0 si no.
 */
static int tamanoCoincide(struct LineaClasif *l, const struct Operando *m, int tam) {
    if (m->tamano != 0 && m->tamano != tam) {                   /* Declaro un tamano distinto */
        reportarError(l, "el tamano de la memoria no coincide con el registro", NULL);
        return 0;
    }
    return 1;
}

/* Reporta el error de operandos con tamanos distintos (por ejemplo, registro de 32 con 8 bits) */
static void errorTamanos(struct LineaClasif *l) {
    reportarError(l, "los operandos deben tener el mismo tamano", NULL);
}

/*
 * traducirMov
 * Traduce MOV. Las combinaciones posibles dependen del tipo del destino:
 * registro de 32 bits, registro de 8 bits o memoria.
 */
static void traducirMov(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b) {
    const struct Operando *d = &l->op1;         /* Destino */
    const struct Operando *o = &l->op2;         /* Origen */

    switch (d->tipo) {

        case OP_REG32:                          /* Destino: registro de 32 bits */
            switch (o->tipo) {
                case OP_REG32:                  /* MOV reg32, reg32 */
                    escribirByte(b, 0x89);      /* Opcode MOV r/m32, r32 */
                    escribirByte(b, (unsigned char)(0xC0 | (o->reg << 3) | d->reg));  /* ModR/M con mod 11 */
                    break;
                case OP_INMEDIATO:              /* MOV reg32, inmediato */
                case OP_ETIQUETA:               /* MOV reg32, etiqueta (direccion de 4 bytes) */
                    escribirByte(b, (unsigned char)(0xB8 + d->reg));  /* Opcode MOV r32, imm32 */
                    escribirInmediato(l, e, b, o, 4);
                    break;
                case OP_MEMORIA:                /* MOV reg32, [memoria] */
                    if (tamanoCoincide(l, o, 32)) {
                        escribirByte(b, 0x8B);  /* Opcode MOV r32, r/m32 */
                        escribirMemoria(l, e, b, d->reg, o);
                    }
                    break;
                case OP_REG8:                   /* Mezcla de 32 y 8 bits: error */
                    errorTamanos(l);
                    break;
                default:
                    reportarError(l, "operando fuente no valido en MOV", NULL);
                    break;
            }
            break;

        case OP_REG8:                           /* Destino: registro de 8 bits */
            switch (o->tipo) {
                case OP_REG8:                   /* MOV reg8, reg8 */
                    escribirByte(b, 0x88);      /* Opcode MOV r/m8, r8 */
                    escribirByte(b, (unsigned char)(0xC0 | (o->reg << 3) | d->reg));  /* ModR/M con mod 11 */
                    break;
                case OP_INMEDIATO:              /* MOV reg8, inmediato */
                case OP_ETIQUETA:
                    escribirByte(b, (unsigned char)(0xB0 + d->reg));  /* Opcode MOV r8, imm8 */
                    escribirInmediato(l, e, b, o, 1);
                    break;
                case OP_MEMORIA:                /* MOV reg8, [memoria] */
                    if (tamanoCoincide(l, o, 8)) {
                        escribirByte(b, 0x8A);  /* Opcode MOV r8, r/m8 */
                        escribirMemoria(l, e, b, d->reg, o);
                    }
                    break;
                case OP_REG32:                  /* Mezcla de 8 y 32 bits: error */
                    errorTamanos(l);
                    break;
                default:
                    reportarError(l, "operando fuente no valido en MOV", NULL);
                    break;
            }
            break;

        case OP_MEMORIA:                        /* Destino: memoria */
            switch (o->tipo) {
                case OP_REG32:                  /* MOV [mem], reg32 */
                    if (tamanoCoincide(l, d, 32)) {
                        escribirByte(b, 0x89);  /* Opcode MOV r/m32, r32 */
                        escribirMemoria(l, e, b, o->reg, d);  /* El campo reg lleva el registro origen */
                    }
                    break;
                case OP_REG8:                   /* MOV [mem], reg8 */
                    if (tamanoCoincide(l, d, 8)) {
                        escribirByte(b, 0x88);  /* Opcode MOV r/m8, r8 */
                        escribirMemoria(l, e, b, o->reg, d);
                    }
                    break;
                case OP_INMEDIATO:              /* MOV [mem], inmediato */
                case OP_ETIQUETA:
                    if (d->tamano == 0) {       /* Sin BYTE ni DWORD no se sabe cuantos bytes escribir */
                        reportarError(l, "falta BYTE o DWORD para el tamano de la memoria", NULL);
                        break;
                    }
                    /* 0xC6 para 8 bits y 0xC7 para 32 bits */
                    escribirByte(b, (unsigned char)(d->tamano == 8 ? 0xC6 : 0xC7));
                    escribirMemoria(l, e, b, 0, d);  /* El campo reg vale 0 (extension de opcode) */
                    escribirInmediato(l, e, b, o, d->tamano == 8 ? 1 : 4);  /* Inmediato del tamano correcto */
                    break;
                default:
                    reportarError(l, "operando fuente no valido en MOV", NULL);
                    break;
            }
            break;

        default:                                /* Destino que no es registro ni memoria */
            reportarError(l, "destino no valido en MOV", NULL);
            break;
    }
}

/*
 * traducirAritmetica
 * Traduce ADD, SUB y CMP. Solo admiten un registro de 32 bits como destino.
 *   opRR : opcode para registro, registro.
 *   opRM : opcode para registro, memoria.
 *   ext  : extension del campo reg para el caso con inmediato (0x81 /ext).
 */
static void traducirAritmetica(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b,
                               unsigned char opRR, unsigned char opRM, unsigned char ext) {
    const struct Operando *d = &l->op1;         /* Destino */
    const struct Operando *o = &l->op2;         /* Origen */

    if (d->tipo != OP_REG32) {                  /* El destino debe ser un registro de 32 bits */
        reportarError(l, "ADD, SUB y CMP solo admiten un registro de 32 bits como destino", NULL);
        return;
    }

    switch (o->tipo) {
        case OP_REG32:                          /* Operacion registro, registro */
            escribirByte(b, opRR);              /* Opcode de la operacion */
            escribirByte(b, (unsigned char)(0xC0 | (o->reg << 3) | d->reg));  /* ModR/M con mod 11 */
            break;
        case OP_INMEDIATO:                      /* Operacion registro, inmediato */
        case OP_ETIQUETA:
            escribirByte(b, 0x81);              /* Opcode del grupo que usa inmediato de 32 bits */
            escribirByte(b, (unsigned char)(0xC0 | (ext << 3) | d->reg));  /* ext va en el campo reg */
            escribirInmediato(l, e, b, o, 4);   /* Inmediato de 4 bytes */
            break;
        case OP_MEMORIA:                        /* Operacion registro, memoria */
            if (tamanoCoincide(l, o, 32)) {
                escribirByte(b, opRM);          /* Opcode de la operacion con memoria */
                escribirMemoria(l, e, b, d->reg, o);
            }
            break;
        default:
            reportarError(l, "operando fuente no valido", NULL);
            break;
    }
}

/*
 * traducirJmp
 * Traduce JMP con desplazamiento relativo de 32 bits (opcode E9).
 * El desplazamiento se calcula desde la instruccion siguiente, de 5 bytes de largo.
 */
static void traducirJmp(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b) {
    escribirByte(b, 0xE9);                      /* Opcode JMP rel32 */
    escribirEtiqueta(l, e, b, l->op1.nombre, 4, REF_RELATIVA);  /* Desplazamiento de 4 bytes */
}

/*
 * traducirDatos
 * Traduce DB (1 byte), DW (2 bytes) o DD (4 bytes) por cada valor de la lista.
 * Reporta error si algun valor no cabe en su tamano.
 */
static void traducirDatos(struct LineaClasif *l, struct BufferCodigo *b) {
    /* Tamano de cada valor segun la directiva: DB = 1, DW = 2, DD = 4 */
    int tam = (l->mnemonico == M_DB) ? 1 : (l->mnemonico == M_DW) ? 2 : 4;
    int i;                                      /* Indice del valor actual */

    for (i = 0; i < l->numDatos; i++) {         /* Recorre cada valor de la lista */
        if (!rangoValido(l->datos[i], tam)) {   /* El valor no cabe en el tamano de la directiva */
            reportarError(l, "valor fuera de rango para el tipo de dato", NULL);
            return;
        }
        escribirValor(b, l->datos[i], tam);     /* Escribe el valor en little-endian */
    }
}

/*
 * traducirLinea
 * Traduce una linea clasificada y deja sus bytes en el buffer b.
 *   linea     : linea ya analizada.
 *   prog      : estado global del programa (simbolos y pendientes).
 *   b         : buffer donde se escriben los bytes de la linea.
 *   direccion : direccion actual de la linea.
 * Etiquetas, directivas y cambios de seccion no generan bytes.
 */
void traducirLinea(struct LineaClasif *linea, struct Programa *prog,
                   struct BufferCodigo *b, int direccion) {
    struct Entorno e;                           /* Contexto para las funciones auxiliares */

    memset(b, 0, sizeof(*b));                   /* Limpia el buffer: tamano 0 y bytes en cero */
    e.prog = prog;                              /* Guarda el estado del programa */
    e.direccion = direccion;                    /* Guarda la direccion de la linea */

    if (linea->error) {                         /* Si la linea tiene error, no se traduce */
        return;
    }

    switch (linea->tipo) {
        case INSTRUCCION:                       /* Instrucciones ejecutables */
            switch (linea->mnemonico) {
                case M_NOP:                     /* NOP es un solo byte */
                    escribirByte(b, 0x90);
                    break;
                case M_MOV:
                    traducirMov(linea, &e, b);
                    break;
                case M_ADD:                     /* ADD: 0x01 (reg, reg), 0x03 (reg, mem), ext 0 */
                    traducirAritmetica(linea, &e, b, 0x01, 0x03, 0);
                    break;
                case M_SUB:                     /* SUB: 0x29 (reg, reg), 0x2B (reg, mem), ext 5 */
                    traducirAritmetica(linea, &e, b, 0x29, 0x2B, 5);
                    break;
                case M_CMP:                     /* CMP: 0x39 (reg, reg), 0x3B (reg, mem), ext 7 */
                    traducirAritmetica(linea, &e, b, 0x39, 0x3B, 7);
                    break;
                case M_JMP:
                    traducirJmp(linea, &e, b);
                    break;
                default:                        /* Mnemonico reconocido pero sin codificacion */
                    reportarError(linea, "instruccion no implementada", linea->operacion);
                    break;
            }
            break;

        case DATO:                              /* DB, DW o DD */
            traducirDatos(linea, b);
            break;

        default:
            break;                              /* Etiquetas, directivas y secciones no generan codigo */
    }
}

/*
 * resolverPendientes
 * Al terminar el archivo, completa las referencias hacia adelante:
 * escribe la direccion (o el desplazamiento para JMP) en el lugar reservado.
 * Devuelve 1 si todas se resolvieron; 0 si alguna etiqueta no se definio
 * o un desplazamiento de 8 bits no cabe.
 */
int resolverPendientes(struct Programa *prog) {
    int i;                                      /* Indice de la referencia pendiente */
    int k;                                      /* Indice del byte que se escribe */

    for (i = 0; i < prog->totalPendientes; i++) {          /* Revisa cada referencia guardada */
        const struct RefPendiente *rp = &prog->pendientes[i];  /* Referencia actual */
        const struct Simbolo *s = buscarSimbolo(prog, rp->etiqueta);  /* Busca la etiqueta ya completa */
        struct BufferCodigo *b = &prog->lineas[rp->indiceLinea].buf;  /* Linea donde hay que escribir */
        long valor;                             /* Valor que se va a escribir */

        if (s == NULL) {                        /* La etiqueta nunca se definio */
            printf("ERROR DE ENSAMBLADOR en la linea %d: etiqueta no definida '%s'\n",
                   rp->numeroLinea, rp->etiqueta);
            return 0;
        }

        valor = s->direccion;                   /* Empieza con la direccion de la etiqueta */
        if (rp->tipo == REF_RELATIVA) {         /* Para JMP se calcula el desplazamiento */
            /* Relativo a la instruccion siguiente: direccion + posicion + bytes del valor */
            valor -= rp->direccion + rp->posicion + rp->tamano;
        }
        if (rp->tamano == 1 && !rangoValido(valor, 1)) {  /* El desplazamiento no cabe en 8 bits */
            printf("ERROR DE ENSAMBLADOR en la linea %d: valor fuera de rango para 8 bits\n",
                   rp->numeroLinea);
            return 0;
        }

        for (k = 0; k < rp->tamano; k++) {      /* Sobrescribe los ceros reservados */
            b->bytes[rp->posicion + k] = (unsigned char)((valor >> (8 * k)) & 0xFF);  /* Little-endian */
        }
    }
    return 1;                                   /* Todas las referencias quedaron resueltas */
}