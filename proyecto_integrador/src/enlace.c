/**
 * @file enlace.c
 * @brief --run: AST -> .s -> (as) .o -> (gcc) ELF -> ejecucion.
 * @curso Lenguajes y Automatas II (SCD-1016)
 */
#define _POSIX_C_SOURCE 200809L

#include "enlace.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "codegen.h"

#define RUTA 128

int enlace_ejecutar(const AstNodo *raiz)
{
    char dir[] = "/tmp/lenguajito-XXXXXX";
    char asm_ruta[RUTA], obj_ruta[RUTA], bin_ruta[RUTA];
    char orden[8 * RUTA];
    int resultado = 1;

    if (mkdtemp(dir) == NULL) {
        fprintf(stderr, "error: no se pudo crear un directorio temporal\n");
        return 1;
    }
    snprintf(asm_ruta, sizeof asm_ruta, "%s/programa.s", dir);
    snprintf(obj_ruta, sizeof obj_ruta, "%s/programa.o", dir);
    snprintf(bin_ruta, sizeof bin_ruta, "%s/programa", dir);

    /* 1. generar el ensamblador */
    FILE *f = fopen(asm_ruta, "w");
    if (f == NULL) {
        fprintf(stderr, "error: no se pudo escribir %s\n", asm_ruta);
        goto limpiar;
    }
    int fallo = codegen_generar(raiz, f);
    if (fclose(f) != 0 || fallo) {
        fprintf(stderr, "error: fallo la generacion de codigo\n");
        goto limpiar;
    }

    /* 2. ensamblar con as y 3. enlazar con gcc (aporta libc y el arranque) */
    snprintf(orden, sizeof orden, "as -o '%s' '%s' && gcc -no-pie -o '%s' '%s'",
             obj_ruta, asm_ruta, bin_ruta, obj_ruta);
    if (system(orden) != 0) {
        fprintf(stderr, "error: no se pudo ensamblar o enlazar "
                        "(se necesitan `as` y `gcc` en el PATH)\n");
        goto limpiar;
    }

    /* 4. ejecutar el binario generado; vaciar stdout primero para que la
          salida salga en orden */
    fflush(stdout);
    int estado = system(bin_ruta);
    resultado = WIFEXITED(estado) ? WEXITSTATUS(estado) : 1;

limpiar:
    remove(asm_ruta);
    remove(obj_ruta);
    remove(bin_ruta);
    rmdir(dir);
    return resultado;
}
