# Bitácora de Requerimientos y Auditoría IA — Sesión 28
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Optimización Local: Plegado de Constantes (Constant Folding)  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Plegar constantes y aplicar identidades sin cambiar el resultado  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Lo primero fue saber si un texto es número o variable. Pensé en usar `atoi`, pero `atoi("x")` da 0 y `atoi("3x")` da 3, o sea que no te avisa si el texto trae basura. Mejor hice mi propia función `es_entero()`, que revisa letra por letra que todo sean dígitos (con un `-` opcional al principio). Ya que sé que es número, ahí sí uso `strtol` para convertirlo.
>
> Me atoré con el orden de las reglas. Primero puse las identidades y luego el plegado, pero así `3 + 0` daba `_t0 = 3` por la identidad. Igual está bien, pero es más claro plegar primero cuando los dos son números y dejar las identidades para cuando hay una variable.
>
> Lo de la división entre cero lo puse dentro del mismo `if`: `strcmp(op, "/") == 0 && y != 0`. Si `y` es 0, cae en el `else ok = 0` y no se divide, así el programa no truena con "Floating point exception".
>
> Al final, si no se pudo hacer nada, la vuelvo a escribir tal cual: `res = a op b`.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Plegado si ambos operandos son enteros completos (sin dividir entre 0), identidades x+0, x*1, x*0, y si no, la instrucción original |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Laboratorio de compiladores en C (C11, GCC) sobre optimización local:
plegado de constantes e identidades en código de tres direcciones. Se compila con
gcc -std=c11 -Wall -Wextra -Werror, sin warnings. Solo librerías estándar y sin
main() porque el harness ya tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Respeta exactamente esta firma de api_sesion28.h:

void plegar(char *dst, int cap, const char *res, const char *op,
            const char *a, const char *b);

En este orden:
1. Si a y b son enteros COMPLETOS (solo dígitos, con '-' opcional al inicio),
   calcula + - * / y escribe "res = valor". "3x", "", "-" NO son enteros.
   No revises solo el primer carácter ni uses atoi.
   Si es división entre 0 NO pliegues ni dividas.
2. Identidades: x+0 y 0+x -> "res = x"; x*1 y 1*x -> "res = x";
   x*0 y 0*x -> "res = 0".
3. Si nada aplica: "res = a op b".
Usa snprintf con cap. dst NULL o cap <= 0: no hagas nada.
res, op, a o b NULL: deja dst vacío.

Ejemplos: 3+5 -> "_t0 = 8", 7-10 -> "_t0 = -3", x+0 -> "_t0 = x",
x+y -> "_t0 = x + y", 10/0 -> "_t0 = 10 / 0".

OUTPUT: Solo el código de ia_sesion28_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion28.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

// convierte s a entero solo si TODO el texto es un numero
static int a_entero(const char *s, long *v) {
    char *fin;
    if (*s == '\0') return 0;
    errno = 0;
    *v = strtol(s, &fin, 10);
    return *fin == '\0' && errno == 0 && fin != s && s[0] != ' ' && s[0] != '+';
}

void plegar(char *dst, int cap, const char *res, const char *op, const char *a, const char *b) {
    if (!dst || cap <= 0) return;
    if (!res || !op || !a || !b) { dst[0] = '\0'; return; }

    long x, y;
    int sum = strcmp(op, "+") == 0, mul = strcmp(op, "*") == 0;

    if (a_entero(a, &x) && a_entero(b, &y)) {
        if (sum)                        { snprintf(dst, (size_t)cap, "%s = %ld", res, x + y); return; }
        if (strcmp(op, "-") == 0)       { snprintf(dst, (size_t)cap, "%s = %ld", res, x - y); return; }
        if (mul)                        { snprintf(dst, (size_t)cap, "%s = %ld", res, x * y); return; }
        if (strcmp(op, "/") == 0 && y)  { snprintf(dst, (size_t)cap, "%s = %ld", res, x / y); return; }
        // division entre cero: se deja igual
    }

    // identidades: x+0, 0+x, x*1, 1*x -> x ; x*0, 0*x -> 0
    if (sum && !strcmp(b, "0")) { snprintf(dst, (size_t)cap, "%s = %s", res, a); return; }
    if (sum && !strcmp(a, "0")) { snprintf(dst, (size_t)cap, "%s = %s", res, b); return; }
    if (mul && (!strcmp(a, "0") || !strcmp(b, "0"))) { snprintf(dst, (size_t)cap, "%s = 0", res); return; }
    if (mul && !strcmp(b, "1")) { snprintf(dst, (size_t)cap, "%s = %s", res, a); return; }
    if (mul && !strcmp(a, "1")) { snprintf(dst, (size_t)cap, "%s = %s", res, b); return; }

    snprintf(dst, (size_t)cap, "%s = %s %s %s", res, a, op, b);
}

// Complejidad: O(L), L = largo de los operandos
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Suma, multiplicación y resta de constantes, identidad x + 0, operación sin plegar y división entre cero

### Salida del harness
```text
=== AUDITORIA SESION 28 - Plegado de constantes e identidades ===
Caso                               esperado:              obtenido:              resultado
[ 1] 3 + 5                              esperado: _t0 = 8      obtenido: _t0 = 8      OK
[ 2] 2 * 3                              esperado: _t0 = 6      obtenido: _t0 = 6      OK
[ 3] 7 - 10                             esperado: _t0 = -3     obtenido: _t0 = -3     OK
[ 4] x + 0                              esperado: _t0 = x      obtenido: _t0 = x      OK
[ 5] x + y (sin plegar)                 esperado: _t0 = x + y  obtenido: _t0 = x + y  OK
[ 6] 10 / 0 (no plegar)                 esperado: _t0 = 10 / 0 obtenido: _t0 = 10 / 0 OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion28.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
| Prueba | Esperado | Obtenido |
| :--- | :--- | :--- |
| `"3x" + "5"` (no es número completo) | `_t0 = 3x + 5` | `_t0 = 3x + 5` |
| `x * 1` | `_t0 = x` | `_t0 = x` |
| `1 * x` | `_t0 = x` | `_t0 = x` |
| `x * 0` | `_t0 = 0` | `_t0 = 0` |
| `0 * y` | `_t0 = 0` | `_t0 = 0` |
| `0 + y` | `_t0 = y` | `_t0 = y` |
| `9 / 2` | `_t0 = 4` | `_t0 = 4` |
| `-9 / 2` | `_t0 = -4` | `_t0 = -4` |
| `-3 - -4` | `_t0 = 1` | `_t0 = 1` |
| `x / 0` | `_t0 = x / 0` | `_t0 = x / 0` |
| `7 % 2` (operador que no pliego) | `_t0 = 7 % 2` | `_t0 = 7 % 2` |
| `"-" + "5"` | sin plegar | `_t0 = - + 5` |
| operando NULL | cadena vacía | `""` |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, para saber si un operando era número, revisaba solo el primer carácter: `isdigit(a[0])`, y luego lo convertía con `atoi`. Con los casos del harness eso funciona, porque son `"3"`, `"5"`, `"x"`, `"y"`, `"10"` y `"0"`, y salía 6/6.
>
> Pero el contrato dice "nada de prefijos ni texto sobrante". Con `"3x" + "5"` la IA veía que empieza con `3`, hacía `atoi("3x")` = 3 y escribía `_t0 = 8`. O sea, cambiaba el programa: `3x` puede ser un nombre de variable mal escrito o un token raro, y el optimizador se lo comía como si fuera el número 3.
>
> Lo detecté porque en la Fase 1 ya había descartado `atoi` por eso mismo. Probé `"3x" + "5"` en las dos versiones y la de la IA me dio 8.
>
> Lo arreglé poniendo en el contrato que tiene que ser un entero **completo**, que `"3x"` no cuenta, y que no use `atoi` ni revise solo el primer carácter. La segunda versión usa `strtol` con el puntero `fin` y revisa que `*fin == '\0'`, o sea que se haya leído todo el texto.
>
> Conclusión: una optimización que cambia el resultado es peor que no optimizar. Cuando no estés seguro, es mejor dejar la instrucción como estaba.

---
**Firma digital:** ReyesDiego002
