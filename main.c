#include <stdio.h>
#include <string.h>
#include "estructuras.h"
#include "abrir_archivo.h"
#include "preparar_herramientas.h"
#include "analizador.h"
#include "simbolos.h"
#include "traductor.h"
#include "saltos.h"
#include "salida.h"
#include "cierre.h"

int main(void) {
    struct ContextoEns ctx;
    struct Simbolo tabla[100];
    struct RefPendiente pendientes[100];
    int totalSimbolos = 0;
    int totalPendientes = 0;
    char linea[128];
    FILE *archivoSalida = NULL;

    printf("=== Ensamblador IA-32 ===\n");

    // Módulo 2 
    printf("Preparando herramientas y direcciones base...\n");
    prepararHerramientas(&ctx, 0x0000, 0x1000);

    // Módulo 1 
    printf("Abriendo archivo 'programa.asm'...\n");
    if (!abrirArchivo("programa.asm", &ctx)) {
        printf("Error al abrir el archivo de entrada.\n");
        return 1;
    }
    printf("Archivo abierto correctamente.\n");

    // Preparar archivo de salida 
    printf("Creando archivo de salida 'salida.hex'...\n");
    archivoSalida = fopen("salida.hex", "w");
    if (archivoSalida == NULL) {
        printf("Error al crear el archivo de salida.\n");
        if (ctx.archivo_entrada != NULL) {
            fclose(ctx.archivo_entrada);
        }
        return 1;
    }
    printf("Archivo de salida creado correctamente.\n");

    // Ciclo principal: 3.1 -> 3.2 -> 3.3 -> 3.4 -> Módulo 4 
    printf("Iniciando analisis y traduccion...\n");
    while (fgets(linea, sizeof(linea), ctx.archivo_entrada) != NULL) {
        struct LineaClasif clasif = analizarLinea(linea, &ctx);

        if (clasif.tipo == COMENTARIO) {
            continue;
        }

        if (clasif.tipo == CAMBIO_SECCION) {
            if (strstr(clasif.operacion, "data") != NULL || strstr(clasif.operandos, "data") != NULL) {
                ctx.seccion_actual = DATOS;
                printf("Cambiando a seccion de datos...\n");
            } else {
                ctx.seccion_actual = CODIGO;
                printf("Cambiando a seccion de codigo...\n");
            }
            continue;
        }

        if (clasif.etiqueta[0] != '\0') {
            int dirActual = (ctx.seccion_actual == DATOS) ? ctx.dir_datos : ctx.dir_codigo;
            if (registrarEtiqueta(tabla, totalSimbolos, &clasif, dirActual, ctx.seccion_actual)) {
                printf("Etiqueta '%s' registrada.\n", clasif.etiqueta);
                totalSimbolos++;
            } else {
                printf("Etiqueta duplicada o no registrada: '%s'.\n", clasif.etiqueta);
            }
        } else {
            registrarEtiqueta(tabla, totalSimbolos, &clasif, ctx.dir_codigo, ctx.seccion_actual);
        }

        if (clasif.tipo == INSTRUCCION || clasif.tipo == DATO) {
            struct BufferCodigo buf;
            printf("Traduciendo '%s %s'...\n", clasif.operacion, clasif.operandos);
            buf = traducirHexadecimal(clasif);

            if (totalPendientes > 0) {
                printf("Resolviendo saltos pendientes...\n");
                buf = resolverSaltos(tabla, totalSimbolos, pendientes, totalPendientes, buf);
            }

            generarSalida(buf, archivoSalida);
            generarSalida(buf, stdout);
        }
    }

    printf("Traduccion completada.\n");

    if (ctx.archivo_entrada != NULL) {
        fclose(ctx.archivo_entrada);
        ctx.archivo_entrada = NULL;
    }

    // Módulo 5 
    printf("Cerrando archivos y liberando recursos...\n");
    if (!liberarRecursos(archivoSalida, tabla, 0)) {
        printf("Advertencia al cerrar recursos.\n");
        return 1;
    }
    printf("Recursos liberados y programa finalizado.\n");

    return 0;
}