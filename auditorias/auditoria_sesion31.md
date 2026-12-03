# Bitácora de Requerimientos y Auditoría IA — Sesión 31
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Introducción a Ensamblador x86-64 y Arquitectura de CPU  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Nombrar la instrucción x86-64 de cada operador y ejecutar un cuádruplo con la semántica de la CPU  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> `mnemonico` fue fácil: tres `if` y un `"nop"` al final. La `q` es por "quad word" (64 bits), que es el tamaño de los registros como `%rax`.
>
> Me tardé más en leer el cuádruplo. Usé `sscanf` con el formato `" %*[^=]= %ld %c %ld %n"`. El `%*[^=]` se brinca todo lo que hay antes del `=` (el `t0`) sin guardarlo, y el `%n` me dice en qué posición terminó de leer. Si después de eso todavía queda texto (como `"4 + 5 xyz"`), lo tomo como mal formado y regreso 0.
>
> Me preocupó que `10 - 25` se leyera mal, como 10 y luego `-25`. Pero `%ld` lee el 10, luego `%c` agarra el `-` y el otro `%ld` lee 25. Con `10 - -25` también funciona: lee el `-` como operador y `-25` como número.
>
> Lo que no sabía era qué pasa si el resultado no cabe. La CPU con `addq` no truena, simplemente da la vuelta. Pero en C, si sumas dos `long` y se pasa, es comportamiento indefinido. Por eso convertí a `unsigned long`, hice la cuenta ahí (en unsigned sí está definido que da la vuelta) y al final lo regresé a `long`.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | `+ - *` → `addq/subq/imulq` (otro → `nop`); ejecutar `tN = A op B` con aritmética de 64 bits que da la vuelta; mal formado → 0 |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Laboratorio de compiladores en C (C11, GCC), primera sesión de
ensamblador x86-64. Se compila con gcc -std=c11 -Wall -Wextra -Werror, sin
warnings. Solo librerías estándar y sin main() porque el harness ya tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores que conoce
x86-64 (sintaxis AT&T).

ESPECIFICACIÓN: Respeta exactamente estas firmas de api_sesion31.h:

const char *mnemonico(char op);
long ejecutar_tac(const char *tac);

Reglas:
- mnemonico: '+' -> "addq", '-' -> "subq", '*' -> "imulq", otro -> "nop".
- ejecutar_tac recibe "tN = A op B" (A y B enteros decimales con signo).
  Ignora lo de antes del '=' y aplica la operación.
- El resultado debe ser IGUAL AL DE LA CPU en 64 bits: si se desborda, da la
  vuelta (9223372036854775807 + 1 = -9223372036854775808). Haz la cuenta en
  unsigned long y convierte a long al final; NO sumes long con signo directo
  porque el overflow es comportamiento indefinido.
- Mal formado (falta algo, texto de más, variables u operador que no sea
  + - *) -> 0. tac NULL -> 0.

Ejemplos: "t0 = 4 + 5" -> 9, "t1 = 10 - 25" -> -15, "t2 = 7 * 6" -> 42.

OUTPUT: Solo el código de ia_sesion31_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion31.h"
#include <stdio.h>
#include <stddef.h>

const char *mnemonico(char op) {
    switch (op) {
        case '+': return "addq";
        case '-': return "subq";
        case '*': return "imulq";
        default:  return "nop";
    }
}

long ejecutar_tac(const char *tac) {
    long a, b;
    char op;
    int fin = -1;
    if (!tac) return 0;
    // "tN = A op B": se ignora el destino, se leen A, op y B
    if (sscanf(tac, " %*[^=]= %ld %c %ld %n", &a, &op, &b, &fin) != 3 || tac[fin] != '\0')
        return 0;                                   // mal formado o con basura al final

    // aritmetica de 64 bits que da la vuelta, igual que addq/subq/imulq
    unsigned long x = (unsigned long)a, y = (unsigned long)b, r;
    switch (op) {
        case '+': r = x + y; break;
        case '-': r = x - y; break;
        case '*': r = x * y; break;
        default:  return 0;                         // operador no soportado
    }
    return (long)r;
}

// Complejidad: O(L), L = largo del cuadruplo
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Mnemónicos de `+`, `*` y operador desconocido; ejecución de suma, resta con resultado negativo y multiplicación

### Salida del harness — versión Artesano (`artesano_sesion31_c.c`)
```text
=== AUDITORIA SESION 31 - Mapeo de TAC a instrucciones mov/add/sub ===
Caso                               esperado:              obtenido:              resultado
[ 1] mnemonico('+')                     esperado: addq         obtenido: addq         OK
[ 2] mnemonico('*')                     esperado: imulq        obtenido: imulq        OK
[ 3] mnemonico('?')                     esperado: nop          obtenido: nop          OK
[ 4] ejecutar_tac("t0 = 4 + 5")         esperado: 9            obtenido: 9            OK
[ 5] ejecutar_tac("t1 = 10 - 25")       esperado: -15          obtenido: -15          OK
[ 6] ejecutar_tac("t2 = 7 * 6")         esperado: 42           obtenido: 42           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion31.md
```

### Salida del harness — versión IA (`ia_sesion31_c.c`)
```text
=== AUDITORIA SESION 31 - Mapeo de TAC a instrucciones mov/add/sub ===
Caso                               esperado:              obtenido:              resultado
[ 1] mnemonico('+')                     esperado: addq         obtenido: addq         OK
[ 2] mnemonico('*')                     esperado: imulq        obtenido: imulq        OK
[ 3] mnemonico('?')                     esperado: nop          obtenido: nop          OK
[ 4] ejecutar_tac("t0 = 4 + 5")         esperado: 9            obtenido: 9            OK
[ 5] ejecutar_tac("t1 = 10 - 25")       esperado: -15          obtenido: -15          OK
[ 6] ejecutar_tac("t2 = 7 * 6")         esperado: 42           obtenido: 42           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion31.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
| Prueba | Esperado | Obtenido |
| :--- | :--- | :--- |
| `mnemonico('-')` | `subq` | `subq` |
| `mnemonico('/')` | `nop` | `nop` |
| `t3 = -4 * -5` | 20 | 20 |
| `t4 = 9223372036854775807 + 1` | -9223372036854775808 (da la vuelta como `addq`) | -9223372036854775808 |
| `t5 = 3000000000 * 3` | 9000000000 | 9000000000 |
| `t10 = 10 - -25` | 35 | 35 |
| `t9=4+5` (sin espacios) | 9 | 9 |
| `t6 = 4 / 2` (operador no soportado) | 0 | 0 |
| `t7 = 4 +` (incompleto) | 0 | 0 |
| `t8 = 4 + 5 xyz` (texto de más) | 0 | 0 |
| `t11 = x + 1` (variable) | 0 | 0 |
| `= 4 + 5` (sin destino) | 0 | 0 |
| cadena vacía / NULL | 0 | 0 |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, la cuenta se hacía directo con `long`: `case '+': return a + b;`. Con los números del harness (4, 5, 10, 25, 7, 6) no hay problema y salía 6/6. Pero el criterio dice que tiene que regresar "el mismo valor que produciría la CPU". Con `t4 = 9223372036854775807 + 1` la CPU (`addq`) da la vuelta a `-9223372036854775808`, pero en C sumar dos `long` que se desbordan es **comportamiento indefinido**: el compilador puede hacer lo que quiera.
>
> Lo detecté compilando la versión de la IA con `-fsanitize=undefined`. Con ese caso salió `runtime error: signed integer overflow`. Sin el sanitizer a veces da el número "correcto" por casualidad, pero no está garantizado.
>
> Lo arreglé poniendo en el contrato que haga la cuenta en `unsigned long` y convierta a `long` al final, con el ejemplo de `LONG_MAX + 1`. En unsigned el desbordamiento sí está definido (da la vuelta), así que se comporta igual que el registro de 64 bits.
>
> Conclusión: C y la CPU no siempre hacen lo mismo. Si quieres imitar a la CPU tienes que usar el tipo que se comporta igual.

---
**Firma digital:** ReyesDiego002
