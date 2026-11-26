#include "simbolos.h"
#include <string.h>

static int codigoRegistro(char txt[]) {
    if (strstr(txt, "EAX") || strstr(txt, "eax")) return 0;
    if (strstr(txt, "ECX") || strstr(txt, "ecx")) return 1;
    if (strstr(txt, "EDX") || strstr(txt, "edx")) return 2;
    if (strstr(txt, "EBX") || strstr(txt, "ebx")) return 3;
    if (strstr(txt, "ESP") || strstr(txt, "esp")) return 4;
    if (strstr(txt, "EBP") || strstr(txt, "ebp")) return 5;
    if (strstr(txt, "ESI") || strstr(txt, "esi")) return 6;
    if (strstr(txt, "EDI") || strstr(txt, "edi")) return 7;
    return -1;
}

int registrarEtiqueta(struct Simbolo tabla[], int totalSimbolos, struct LineaClasif *linea,
                     int direccion, enum Seccion seccion) {
    int i;
    int tieneCorchetes = 0;
    int tieneSigno = 0;
    int reg = -1;

    if (tabla == NULL || linea == NULL || totalSimbolos < 0) {
        return 0;
    }

    if (linea->tipo == COMENTARIO) {
        return 1;
    }

    // 1. Registrar etiqueta si existe y no está duplicada
    if (linea->etiqueta[0] != '\0') {
        for (i = 0; i < totalSimbolos; i++) {
            if (strcmp(tabla[i].nombre, linea->etiqueta) == 0) {
                return 0;
            }
        }
        strncpy(tabla[totalSimbolos].nombre, linea->etiqueta, MAX_NOMBRE - 1);
        tabla[totalSimbolos].nombre[MAX_NOMBRE - 1] = '\0';
        tabla[totalSimbolos].direccion = direccion;
        tabla[totalSimbolos].seccion = seccion;
    }

    // 2. Iniciar traducción identificando corchetes (memoria), signos (+/-) y registro 
    if (linea->tipo == INSTRUCCION) {
        tieneCorchetes = (strchr(linea->operandos, '[') != NULL &&
                          strchr(linea->operandos, ']') != NULL);
        tieneSigno = (strchr(linea->operandos, '+') != NULL ||
                      strchr(linea->operandos, '-') != NULL);
        reg = codigoRegistro(linea->operandos);

        if (strcmp(linea->operacion, "MOV") == 0 || strcmp(linea->operacion, "mov") == 0) {
            if (tieneCorchetes) {
                linea->opcode = tieneSigno ? 0x8B : 0x8A;
            } else if (reg != -1) {
                linea->opcode = (unsigned char)(0xB8 + reg);
            } else {
                linea->opcode = 0x90;
            }
        } else if (strcmp(linea->operacion, "ADD") == 0 || strcmp(linea->operacion, "add") == 0) {
            linea->opcode = tieneCorchetes ? 0x03 : 0x01;
        } else if (strcmp(linea->operacion, "SUB") == 0 || strcmp(linea->operacion, "sub") == 0) {
            linea->opcode = tieneCorchetes ? 0x2B : 0x29;
        }
    }

    return 1;
}