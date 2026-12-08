#include <stdio.h>
#include <string.h>
#include "estructuras.h"
#include "abrir_archivo.h"
#include "preparar_herramientas.h"
#include "analizador.h"
#include "simbolos.h"
#include "traductor.h"
#include "salida.h"
#include "cierre.h"

#define NOMBRE_ENTRADA "programa.asm"
#define NOMBRE_SALIDA  "salida.hex"

// Static porque es grande y no debe ir en la pila
static struct Programa programa;

static void mostrarError(const struct LineaClasif *linea) {
    printf("ERROR DE ENSAMBLADOR en la linea %d: %s\n", linea->numeroLinea, linea->mensajeError);
}

static void cancelar(void) {
    printf("Traduccion cancelada. No se genero salida.\n");
}

int main(void) {
    struct ContextoEns ctx;
    struct BufferCodigo buf;
    struct LineaClasif clasif;
    char linea[256];
    int numero = 0;
    int dirCodigo;
    int dirDatos;
    enum Seccion seccion = CODIGO;
    FILE *salida;
    int i;

    printf("=== Ensamblador ===\n");

    prepararHerramientas(&ctx, 0x0000, 0x1000);
    dirCodigo = ctx.dir_codigo;
    dirDatos = ctx.dir_datos;

    printf("Abriendo archivo '%s'...\n", NOMBRE_ENTRADA);
    if (!abrirArchivo(NOMBRE_ENTRADA, &ctx)) {
        printf("Error al abrir el archivo de entrada.\n");
        return 1;
    }

    // Una sola pasada: analizar, registrar etiquetas y traducir cada linea
    while (fgets(linea, sizeof(linea), ctx.archivo_entrada) != NULL) {
        int *dir;

        numero++;
        clasif = analizarLinea(linea, numero);
        if (clasif.error) {
            mostrarError(&clasif);
            cancelar();
            fclose(ctx.archivo_entrada);
            return 1;
        }

        dir = (seccion == DATOS) ? &dirDatos : &dirCodigo;

        if (clasif.etiqueta[0] != '\0') {
            if (!registrarEtiqueta(programa.simbolos, &programa.totalSimbolos, &clasif, *dir, seccion)) {
                mostrarError(&clasif);
                cancelar();
                fclose(ctx.archivo_entrada);
                return 1;
            }
        }

        if (clasif.tipo == CAMBIO_SECCION) {
            seccion = clasif.seccion;
            continue;
        }

        if (clasif.tipo == INSTRUCCION || clasif.tipo == DATO) {
            if (programa.totalLineas >= MAX_LINEAS_CODIGO) {
                printf("ERROR DE ENSAMBLADOR en la linea %d: el programa es demasiado largo\n", numero);
                cancelar();
                fclose(ctx.archivo_entrada);
                return 1;
            }

            traducirLinea(&clasif, &programa, &buf, *dir);
            if (clasif.error) {
                mostrarError(&clasif);
                cancelar();
                fclose(ctx.archivo_entrada);
                return 1;
            }

            programa.lineas[programa.totalLineas].buf = buf;
            programa.lineas[programa.totalLineas].direccion = *dir;
            programa.totalLineas++;
            *dir += buf.tamano;
        }
    }

    fclose(ctx.archivo_entrada);

    // Al final del archivo ya se conocen todas las etiquetas: completar los saltos pendientes
    if (!resolverPendientes(&programa)) {
        cancelar();
        return 1;
    }

    // Solo ahora se crea el archivo de salida
    salida = fopen(NOMBRE_SALIDA, "w");
    if (salida == NULL) {
        printf("Error al crear el archivo de salida.\n");
        return 1;
    }

    for (i = 0; i < programa.totalLineas; i++) {
        generarSalida(programa.lineas[i].buf, salida);
        generarSalida(programa.lineas[i].buf, stdout);
    }

    liberarRecursos(salida, NULL, 0);
    printf("Traduccion completada sin errores.\n");
    return 0;
}
