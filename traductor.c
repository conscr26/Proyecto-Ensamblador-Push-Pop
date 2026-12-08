#include "traductor.h"
#include "analizador.h"
#include <stdio.h>
#include <string.h>


struct Entorno {
    struct Programa *prog;
    int direccion;   // direccion de la instruccion que se traduce
};

static void escribirByte(struct BufferCodigo *b, unsigned char v) {
    if (b->tamano < MAX_BYTES) {
        b->bytes[b->tamano++] = v;
    }
}

// Escribe un valor en little endian con la cantidad de bytes indicada
static void escribirValor(struct BufferCodigo *b, long valor, int bytes) {
    int k;
    for (k = 0; k < bytes; k++) {
        escribirByte(b, (unsigned char)((valor >> (8 * k)) & 0xFF));
    }
}

static int rangoValido(long v, int bytes) {
    if (bytes == 1) {
        return v >= -128 && v <= 255;
    }
    if (bytes == 2) {
        return v >= -32768 && v <= 65535;
    }
    return 1;
}

static const struct Simbolo *buscarSimbolo(const struct Programa *prog, const char nombre[]) {
    int i;
    for (i = 0; i < prog->totalSimbolos; i++) {
        if (strcmp(prog->simbolos[i].nombre, nombre) == 0) {
            return &prog->simbolos[i];
        }
    }
    return NULL;
}

// Escribe el valor de una etiqueta. Si aun no esta definida, escribe ceros
// y registra la referencia para completarla al final del archivo.
static int escribirEtiqueta(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b,
                            const char nombre[], int bytes, enum TipoRef tipo) {
    const struct Simbolo *s = buscarSimbolo(e->prog, nombre);
    struct RefPendiente *rp;
    long valor;
    int k;

    if (s != NULL) {
        valor = s->direccion;
        if (tipo == REF_RELATIVA) {
            // el desplazamiento es relativo al final de la instruccion
            valor -= e->direccion + b->tamano + bytes;
        }
        if (bytes == 1 && !rangoValido(valor, 1)) {
            reportarError(l, "valor fuera de rango para 8 bits", NULL);
            return 0;
        }
        escribirValor(b, valor, bytes);
        return 1;
    }

    if (e->prog->totalPendientes >= MAX_PENDIENTES) {
        reportarError(l, "demasiadas referencias a etiquetas sin definir", NULL);
        return 0;
    }

    rp = &e->prog->pendientes[e->prog->totalPendientes++];
    snprintf(rp->etiqueta, MAX_NOMBRE, "%s", nombre);
    rp->numeroLinea = l->numeroLinea;
    rp->indiceLinea = e->prog->totalLineas;
    rp->posicion = b->tamano;
    rp->tamano = bytes;
    rp->direccion = e->direccion;
    rp->tipo = tipo;

    for (k = 0; k < bytes; k++) {
        escribirByte(b, 0);
    }
    return 1;
}

// Escribe un inmediato (numero o etiqueta)
static int escribirInmediato(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b,
                             const struct Operando *o, int bytes) {
    if (o->tipo == OP_ETIQUETA) {
        return escribirEtiqueta(l, e, b, o->nombre, bytes, REF_ABSOLUTA);
    }
    if (bytes == 1 && !rangoValido(o->valor, 1)) {
        reportarError(l, "valor fuera de rango para 8 bits", NULL);
        return 0;
    }
    escribirValor(b, o->valor, bytes);
    return 1;
}

// Escribe ModRM, SIB y desplazamiento para una direccion con registro base
static void codificarMemoria(struct BufferCodigo *b, int reg, int base, long disp) {
    unsigned char mod;

    if (base < 0) {
        // mod 00, rm 101: direccion absoluta de 32 bits
        escribirByte(b, (unsigned char)((reg << 3) | 0x05));
        escribirValor(b, disp, 4);
        return;
    }

    if (disp == 0 && base != 5) {          // EBP siempre necesita desplazamiento
        mod = 0x00;
    } else if (disp >= -128 && disp <= 127) {
        mod = 0x40;                         // desplazamiento de 8 bits
    } else {
        mod = 0x80;                         // desplazamiento de 32 bits
    }

    escribirByte(b, (unsigned char)(mod | (reg << 3) | base));
    if (base == 4) {
        escribirByte(b, 0x24);              // ESP necesita byte SIB
    }
    if (mod == 0x40) {
        escribirValor(b, disp, 1);
    } else if (mod == 0x80) {
        escribirValor(b, disp, 4);
    }
}

// Escribe la parte de memoria de la instruccion (ModRM, SIB, desplazamiento)
static int escribirMemoria(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b,
                           int reg, const struct Operando *m) {
    if (m->nombre[0] != '\0') {
        // [etiqueta]: direccion absoluta, se completa al final
        escribirByte(b, (unsigned char)((reg << 3) | 0x05));
        return escribirEtiqueta(l, e, b, m->nombre, 4, REF_ABSOLUTA);
    }
    codificarMemoria(b, reg, m->base, m->valor);
    return 1;
}

static int tamanoCoincide(struct LineaClasif *l, const struct Operando *m, int tam) {
    if (m->tamano != 0 && m->tamano != tam) {
        reportarError(l, "el tamano de la memoria no coincide con el registro", NULL);
        return 0;
    }
    return 1;
}

static void errorTamanos(struct LineaClasif *l) {
    reportarError(l, "los operandos deben tener el mismo tamano", NULL);
}

static void traducirMov(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b) {
    const struct Operando *d = &l->op1;
    const struct Operando *o = &l->op2;

    switch (d->tipo) {

        case OP_REG32:
            switch (o->tipo) {
                case OP_REG32:
                    escribirByte(b, 0x89);
                    escribirByte(b, (unsigned char)(0xC0 | (o->reg << 3) | d->reg));
                    break;
                case OP_INMEDIATO:
                case OP_ETIQUETA:
                    escribirByte(b, (unsigned char)(0xB8 + d->reg));
                    escribirInmediato(l, e, b, o, 4);
                    break;
                case OP_MEMORIA:
                    if (tamanoCoincide(l, o, 32)) {
                        escribirByte(b, 0x8B);
                        escribirMemoria(l, e, b, d->reg, o);
                    }
                    break;
                case OP_REG8:
                    errorTamanos(l);
                    break;
                default:
                    reportarError(l, "operando fuente no valido en MOV", NULL);
                    break;
            }
            break;

        case OP_REG8:
            switch (o->tipo) {
                case OP_REG8:
                    escribirByte(b, 0x88);
                    escribirByte(b, (unsigned char)(0xC0 | (o->reg << 3) | d->reg));
                    break;
                case OP_INMEDIATO:
                case OP_ETIQUETA:
                    escribirByte(b, (unsigned char)(0xB0 + d->reg));
                    escribirInmediato(l, e, b, o, 1);
                    break;
                case OP_MEMORIA:
                    if (tamanoCoincide(l, o, 8)) {
                        escribirByte(b, 0x8A);
                        escribirMemoria(l, e, b, d->reg, o);
                    }
                    break;
                case OP_REG32:
                    errorTamanos(l);
                    break;
                default:
                    reportarError(l, "operando fuente no valido en MOV", NULL);
                    break;
            }
            break;

        case OP_MEMORIA:
            switch (o->tipo) {
                case OP_REG32:
                    if (tamanoCoincide(l, d, 32)) {
                        escribirByte(b, 0x89);
                        escribirMemoria(l, e, b, o->reg, d);
                    }
                    break;
                case OP_REG8:
                    if (tamanoCoincide(l, d, 8)) {
                        escribirByte(b, 0x88);
                        escribirMemoria(l, e, b, o->reg, d);
                    }
                    break;
                case OP_INMEDIATO:
                case OP_ETIQUETA:
                    if (d->tamano == 0) {
                        reportarError(l, "falta BYTE o DWORD para el tamano de la memoria", NULL);
                        break;
                    }
                    escribirByte(b, (unsigned char)(d->tamano == 8 ? 0xC6 : 0xC7));
                    escribirMemoria(l, e, b, 0, d);
                    escribirInmediato(l, e, b, o, d->tamano == 8 ? 1 : 4);
                    break;
                default:
                    reportarError(l, "operando fuente no valido en MOV", NULL);
                    break;
            }
            break;

        default:
            reportarError(l, "destino no valido en MOV", NULL);
            break;
    }
}

// ADD, SUB y CMP: solo con registro de 32 bits como destino
static void traducirAritmetica(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b,
                               unsigned char opRR, unsigned char opRM, unsigned char ext) {
    const struct Operando *d = &l->op1;
    const struct Operando *o = &l->op2;

    if (d->tipo != OP_REG32) {
        reportarError(l, "ADD, SUB y CMP solo admiten un registro de 32 bits como destino", NULL);
        return;
    }

    switch (o->tipo) {
        case OP_REG32:
            escribirByte(b, opRR);
            escribirByte(b, (unsigned char)(0xC0 | (o->reg << 3) | d->reg));
            break;
        case OP_INMEDIATO:
        case OP_ETIQUETA:
            escribirByte(b, 0x81);
            escribirByte(b, (unsigned char)(0xC0 | (ext << 3) | d->reg));
            escribirInmediato(l, e, b, o, 4);
            break;
        case OP_MEMORIA:
            if (tamanoCoincide(l, o, 32)) {
                escribirByte(b, opRM);
                escribirMemoria(l, e, b, d->reg, o);
            }
            break;
        default:
            reportarError(l, "operando fuente no valido", NULL);
            break;
    }
}

// JMP rel32: el desplazamiento es relativo a la instruccion siguiente (5 bytes)
static void traducirJmp(struct LineaClasif *l, struct Entorno *e, struct BufferCodigo *b) {
    escribirByte(b, 0xE9);
    escribirEtiqueta(l, e, b, l->op1.nombre, 4, REF_RELATIVA);
}

static void traducirDatos(struct LineaClasif *l, struct BufferCodigo *b) {
    int tam = (l->mnemonico == M_DB) ? 1 : (l->mnemonico == M_DW) ? 2 : 4;
    int i;

    for (i = 0; i < l->numDatos; i++) {
        if (!rangoValido(l->datos[i], tam)) {
            reportarError(l, "valor fuera de rango para el tipo de dato", NULL);
            return;
        }
        escribirValor(b, l->datos[i], tam);
    }
}

void traducirLinea(struct LineaClasif *linea, struct Programa *prog,
                   struct BufferCodigo *b, int direccion) {
    struct Entorno e;

    memset(b, 0, sizeof(*b));
    e.prog = prog;
    e.direccion = direccion;

    if (linea->error) {
        return;
    }

    switch (linea->tipo) {
        case INSTRUCCION:
            switch (linea->mnemonico) {
                case M_NOP:
                    escribirByte(b, 0x90);
                    break;
                case M_MOV:
                    traducirMov(linea, &e, b);
                    break;
                case M_ADD:
                    traducirAritmetica(linea, &e, b, 0x01, 0x03, 0);
                    break;
                case M_SUB:
                    traducirAritmetica(linea, &e, b, 0x29, 0x2B, 5);
                    break;
                case M_CMP:
                    traducirAritmetica(linea, &e, b, 0x39, 0x3B, 7);
                    break;
                case M_JMP:
                    traducirJmp(linea, &e, b);
                    break;
                default:
                    reportarError(linea, "instruccion no implementada", linea->operacion);
                    break;
            }
            break;

        case DATO:
            traducirDatos(linea, b);
            break;

        default:
            break;  // etiquetas, directivas y secciones no generan codigo
    }
}

// Completa las referencias pendientes ya conocidas todas las etiquetas
int resolverPendientes(struct Programa *prog) {
    int i;
    int k;

    for (i = 0; i < prog->totalPendientes; i++) {
        const struct RefPendiente *rp = &prog->pendientes[i];
        const struct Simbolo *s = buscarSimbolo(prog, rp->etiqueta);
        struct BufferCodigo *b = &prog->lineas[rp->indiceLinea].buf;
        long valor;

        if (s == NULL) {
            printf("ERROR DE ENSAMBLADOR en la linea %d: etiqueta no definida '%s'\n",
                   rp->numeroLinea, rp->etiqueta);
            return 0;
        }

        valor = s->direccion;
        if (rp->tipo == REF_RELATIVA) {
            valor -= rp->direccion + rp->posicion + rp->tamano;
        }
        if (rp->tamano == 1 && !rangoValido(valor, 1)) {
            printf("ERROR DE ENSAMBLADOR en la linea %d: valor fuera de rango para 8 bits\n",
                   rp->numeroLinea);
            return 0;
        }

        for (k = 0; k < rp->tamano; k++) {
            b->bytes[rp->posicion + k] = (unsigned char)((valor >> (8 * k)) & 0xFF);
        }
    }
    return 1;
}