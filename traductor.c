#include "traductor.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Compara dos cadenas sin distinguir mayúsculas 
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

// Código de registro de 32 bits (0 a 7) o -1 si no es un registro
static int obtenerRegistro(const char *txt) {
    static const char *nombres[8] = {
        "eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi"
    };
    int i;
    for (i = 0; i < 8; i++) {
        if (igual(txt, nombres[i])) {
            return i;
        }
    }
    return -1;
}

// Copia un tramo de texto quitando espacios al inicio y al final 
static void copiarSinEspacios(const char *ini, size_t len, char *dst, size_t tam) {
    while (len > 0 && isspace((unsigned char)*ini)) {
        ini++;
        len--;
    }
    while (len > 0 && isspace((unsigned char)ini[len - 1])) {
        len--;
    }
    if (len >= tam) {
        len = tam - 1;
    }
    memcpy(dst, ini, len);
    dst[len] = '\0';
}

// Separa "destino, origen" en dos cadenas. Devuelve 1 si hay coma. 
static int separarOperandos(const char *ops, char *dest, size_t tDest,
                            char *src, size_t tSrc) {
    const char *coma = strchr(ops, ',');
    if (coma == NULL) {
        copiarSinEspacios(ops, strlen(ops), dest, tDest);
        src[0] = '\0';
        return 0;
    }
    copiarSinEspacios(ops, (size_t)(coma - ops), dest, tDest);
    copiarSinEspacios(coma + 1, strlen(coma + 1), src, tSrc);
    return 1;
}

// Convierte texto a número (decimal o 0x hexadecimal). Devuelve 1 si es número.
static int esNumero(const char *s, long *valor) {
    char *fin;
    if (*s == '\0') {
        return 0;
    }
    *valor = strtol(s, &fin, 0);
    return *fin == '\0';
}

// Escribe un valor de 32 bits en little endian 
static void escribirValor32(struct BufferCodigo *buf, long valor) {
    int k;
    for (k = 0; k < 4; k++) {
        buf->bytes[buf->tamano++] = (unsigned char)((valor >> (8 * k)) & 0xFF);
    }
}

struct BufferCodigo traducirHexadecimal(struct LineaClasif linea) {
    struct BufferCodigo buf;
    char dest[50];
    char src[50];
    char interior[50];
    int rd;
    int rs;
    long valor;
    size_t len;

    buf.tamano = 0;
    memset(buf.bytes, 0, sizeof(buf.bytes));

    if (linea.tipo != INSTRUCCION) {
        return buf;
    }

    if (igual(linea.operacion, "nop")) {
        buf.bytes[buf.tamano++] = 0x90;
        return buf;
    }

    if (!igual(linea.operacion, "mov")) {
        return buf;  // instrucción no soportada 
    }

    separarOperandos(linea.operandos, dest, sizeof(dest), src, sizeof(src));

    rd = obtenerRegistro(dest);
    if (rd == -1 || src[0] == '\0') {
        return buf;
    }

    // mov reg, [reg]  o  mov reg, [dirección] 
    if (src[0] == '[') {
        len = strlen(src);
        if (len < 3 || src[len - 1] != ']') {
            return buf;
        }
        copiarSinEspacios(src + 1, len - 2, interior, sizeof(interior));

        rs = obtenerRegistro(interior);
        if (rs != -1) {
            if (rs == 4 || rs == 5) {
                return buf;  // esp y ebp necesitan SIB o desplazamiento: no soportado 
            }
            buf.bytes[buf.tamano++] = 0x8B;
            buf.bytes[buf.tamano++] = (unsigned char)((rd << 3) | rs);  // mod 00
            return buf;
        }

        if (esNumero(interior, &valor)) {
            buf.bytes[buf.tamano++] = 0x8B;
            buf.bytes[buf.tamano++] = (unsigned char)((rd << 3) | 0x05); // mod 00, rm 101 = disp32 
            escribirValor32(&buf, valor);
        }
        return buf;
    }

    // mov reg, reg 
    rs = obtenerRegistro(src);
    if (rs != -1) {
        buf.bytes[buf.tamano++] = 0x89;
        buf.bytes[buf.tamano++] = (unsigned char)(0xC0 | (rs << 3) | rd);
        return buf;
    }

    // mov reg, inmediato 
    if (esNumero(src, &valor)) {
        buf.bytes[buf.tamano++] = (unsigned char)(0xB8 + rd);
        escribirValor32(&buf, valor);
    }

    return buf;
}