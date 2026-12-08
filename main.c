/*
 * main.c
 * Programa principal del ensamblador de una pasada. Coordina todos los modulos:
 * lee programa.asm linea por linea, registra etiquetas, traduce cada linea,
 * completa los saltos hacia adelante y escribe salida.hex.
 */
#include <stdio.h>                /* printf, fgets, fopen, fclose */
#include <string.h>               /* (incluido en el proyecto original) */
#include "estructuras.h"          /* Tipos compartidos: Programa, ContextoEns, etc. */
#include "abrir_archivo.h"        /* abrirArchivo */
#include "preparar_herramientas.h"/* prepararHerramientas */
#include "analizador.h"           /* analizarLinea */
#include "simbolos.h"             /* registrarEtiqueta */
#include "traductor.h"            /* traducirLinea, resolverPendientes */
#include "salida.h"               /* generarSalida */
#include "cierre.h"               /* liberarRecursos */

#define NOMBRE_ENTRADA "programa.asm"   /* Archivo fuente que se ensambla */
#define NOMBRE_SALIDA  "salida.hex"     /* Archivo de salida con los bytes en hexadecimal */

/* Almacenamiento estatico porque la estructura es grande y no debe ir en la pila */
static struct Programa programa;

/*
 * mostrarError
 * Imprime el numero de linea y el mensaje de error de una linea con problemas.
 */
static void mostrarError(const struct LineaClasif *linea) {
    printf("ERROR DE ENSAMBLADOR en la linea %d: %s\n", linea->numeroLinea, linea->mensajeError);
}

/*
 * cancelar
 * Avisa al usuario que la traduccion se detuvo y que no se genero salida.
 */
static void cancelar(void) {
    printf("Traduccion cancelada. No se genero salida.\n");
}

/*
 * main
 * Ejecuta las etapas del ensamblado en orden y devuelve 0 si todo salio bien, 1 si hubo error.
 */
int main(void) {
    struct ContextoEns ctx;               /* Estado de lectura y contadores de direccion */
    struct BufferCodigo buf;              /* Bytes de la linea actual */
    struct LineaClasif clasif;            /* Resultado del analisis de la linea actual */
    char linea[256];                      /* Texto de la linea leida con fgets */
    int numero = 0;                       /* Numero de linea (empieza en 0 y se incrementa antes de usarse) */
    int dirCodigo;                        /* Copia local del contador de direcciones de codigo */
    int dirDatos;                         /* Copia local del contador de direcciones de datos */
    enum Seccion seccion = CODIGO;        /* Segmento activo; empieza en codigo */
    FILE *salida;                         /* Flujo de salida.hex */
    int i;                                /* Indice para recorrer las lineas traducidas */

    printf("=== Ensamblador ===\n");

    /* Etapa 1: inicializa el contexto con las direcciones base 0x0000 (codigo) y 0x1000 (datos) */
    prepararHerramientas(&ctx, 0x0000, 0x1000);
    dirCodigo = ctx.dir_codigo;           /* Toma el valor inicial del contador de codigo */
    dirDatos = ctx.dir_datos;             /* Toma el valor inicial del contador de datos */

    /* Etapa 2: abre y valida programa.asm */
    printf("Abriendo archivo '%s'...\n", NOMBRE_ENTRADA);
    if (!abrirArchivo(NOMBRE_ENTRADA, &ctx)) {  /* Si no se pudo abrir o esta vacio */
        printf("Error al abrir el archivo de entrada.\n");
        return 1;                         /* Termina con codigo de error */
    }

    /* Etapa 3: una sola pasada sobre el archivo */
    while (fgets(linea, sizeof(linea), ctx.archivo_entrada) != NULL) {  /* Lee una linea hasta el fin de archivo */
        int *dir;                         /* Apuntador al contador de la seccion activa */

        numero++;                         /* Avanza el numero de linea */
        clasif = analizarLinea(linea, numero);  /* Tokeniza y clasifica la linea */
        if (clasif.error) {               /* Error de sintaxis o lexico */
            mostrarError(&clasif);        /* Muestra la linea y el motivo */
            cancelar();                   /* Avisa que no hubo salida */
            fclose(ctx.archivo_entrada);  /* Cierra el archivo fuente */
            return 1;
        }

        /* Elige que contador de direcciones usar segun la seccion activa */
        dir = (seccion == DATOS) ? &dirDatos : &dirCodigo;

        if (clasif.etiqueta[0] != '\0') {  /* La linea define una etiqueta */
            /* La registra con la direccion actual y la seccion; detecta duplicados y tabla llena */
            if (!registrarEtiqueta(programa.simbolos, &programa.totalSimbolos, &clasif, *dir, seccion)) {
                mostrarError(&clasif);
                cancelar();
                fclose(ctx.archivo_entrada);
                return 1;
            }
        }

        if (clasif.tipo == CAMBIO_SECCION) {  /* Linea SECTION: cambia el segmento activo */
            seccion = clasif.seccion;         /* Actualiza la seccion */
            continue;                         /* No genera bytes; pasa a la siguiente linea */
        }

        if (clasif.tipo == INSTRUCCION || clasif.tipo == DATO) {  /* Solo estas generan codigo */
            if (programa.totalLineas >= MAX_LINEAS_CODIGO) {      /* No hay espacio para guardar otra linea */
                printf("ERROR DE ENSAMBLADOR en la linea %d: el programa es demasiado largo\n", numero);
                cancelar();
                fclose(ctx.archivo_entrada);
                return 1;
            }

            traducirLinea(&clasif, &programa, &buf, *dir);  /* Genera los bytes de la linea en buf */
            if (clasif.error) {                             /* La traduccion encontro un error */
                mostrarError(&clasif);
                cancelar();
                fclose(ctx.archivo_entrada);
                return 1;
            }

            /* Guarda los bytes y su direccion para poder escribirlos al final */
            programa.lineas[programa.totalLineas].buf = buf;
            programa.lineas[programa.totalLineas].direccion = *dir;
            programa.totalLineas++;           /* Cuenta una linea mas */
            *dir += buf.tamano;               /* Avanza el contador de direcciones por los bytes generados */
        }
    }

    fclose(ctx.archivo_entrada);          /* Ya se leyo todo el archivo fuente */

    /* Etapa 4: con todas las etiquetas conocidas, completa los saltos hacia adelante */
    if (!resolverPendientes(&programa)) { /* Alguna etiqueta no existe o un salto no cabe */
        cancelar();
        return 1;
    }

    /* Etapa 5: solo ahora se crea el archivo de salida y se escriben los bytes */
    salida = fopen(NOMBRE_SALIDA, "w");   /* Abre salida.hex para escritura */
    if (salida == NULL) {                 /* No se pudo crear el archivo */
        printf("Error al crear el archivo de salida.\n");
        return 1;
    }

    for (i = 0; i < programa.totalLineas; i++) {       /* Recorre cada linea traducida */
        generarSalida(programa.lineas[i].buf, salida); /* La escribe en salida.hex */
        generarSalida(programa.lineas[i].buf, stdout); /* Y la muestra en pantalla */
    }

    liberarRecursos(salida, NULL, 0);     /* Cierra salida.hex; la tabla es estatica, no se libera */
    printf("Traduccion completada sin errores.\n");
    return 0;                             /* Termina con exito */
}