#ifndef ENLACE_H
#define ENLACE_H

#include "ast.h"

/*
 * Genera el ensamblador del programa, lo ensambla con `as`, lo enlaza con
 * `gcc` y ejecuta el binario resultante. La salida del programa sale por el
 * stdout del compilador.
 *
 * Devuelve el codigo de salida del programa ejecutado, o 1 si no se pudo
 * generar, ensamblar o enlazar. Los archivos temporales se borran siempre.
 */
int enlace_ejecutar(const AstNodo *raiz);

#endif
