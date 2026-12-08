#include "preparar_herramientas.h"

void prepararHerramientas(struct ContextoEns *contexto, int baseCodigo, int baseDatos) {
    if (contexto == NULL) {
        return;
    }
    contexto->archivo_entrada = NULL;
    contexto->dir_codigo = baseCodigo;
    contexto->dir_datos = baseDatos;
    contexto->seccion_actual = CODIGO;
}
