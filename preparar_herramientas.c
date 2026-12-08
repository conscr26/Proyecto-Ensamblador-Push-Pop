/*
 * preparar_herramientas.c
 * Implementa la inicializacion del contexto antes de leer el archivo fuente.
 */
#include "preparar_herramientas.h"   /* Declaracion de prepararHerramientas */

/*
 * prepararHerramientas
 * Deja el contexto en un estado conocido antes de comenzar el ensamblado.
 *   contexto   : apuntador a la estructura de estado a inicializar.
 *   baseCodigo : direccion inicial del segmento de codigo.
 *   baseDatos  : direccion inicial del segmento de datos.
 * No devuelve valor.
 */
void prepararHerramientas(struct ContextoEns *contexto, int baseCodigo, int baseDatos) {
    if (contexto == NULL) {          /* Protege contra un apuntador nulo */
        return;                      /* Sale sin hacer nada para evitar un fallo de acceso */
    }
    contexto->archivo_entrada = NULL;        /* Aun no hay archivo abierto */
    contexto->dir_codigo = baseCodigo;       /* El contador de codigo empieza en su base */
    contexto->dir_datos = baseDatos;         /* El contador de datos empieza en su base */
    contexto->seccion_actual = CODIGO;       /* Por defecto las instrucciones van a .text */
}