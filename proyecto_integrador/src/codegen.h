#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>

#include "ast.h"

/*
 * Recorre el AST y escribe en `salida` el ensamblador x86-64 (sintaxis AT&T,
 * convencion System V) del programa. El programa completo es el cuerpo de
 * `main`, y `print` se resuelve con una llamada a printf de la libc.
 *
 * Genera desde el AST y no desde el TAC porque el TAC conserva el nombre de
 * las variables y pierde el shadowing; aqui cada declaracion recibe su propia
 * posicion en el marco de pila.
 *
 * Optimizaciones: plegado de constantes, eliminacion de ramas con condicion
 * constante y saltos directos desde las comparaciones (sin materializar 0/1).
 *
 * Supone que el programa ya paso el analisis semantico.
 * Devuelve 0 si todo salio bien y 1 si hubo un error interno.
 */
int codegen_generar(const AstNodo *raiz, FILE *salida);

#endif
