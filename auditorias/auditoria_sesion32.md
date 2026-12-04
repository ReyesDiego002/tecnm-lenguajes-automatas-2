# Bitácora de Requerimientos y Auditoría IA — Sesión 32
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Asignación Ingenua de Registros (Naive Allocation)  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Mapear temporales a desplazamientos de pila y elegir registros de trabajo  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> La fórmula `-8 * (N + 1)` ya venía en el contrato. Lo que me tardé fue sacar la N del texto. Primero reviso que empiece con `t`, luego recorro lo que sigue y voy armando el número con `n = n * 10 + (letra - '0')`, como en la sesión 10. Si encuentro algo que no sea dígito (`t1x`), regreso 0.
>
> Al principio no revisé el caso `"t"` solito, y me regresaba -8, como si fuera `t0`, porque el `while` no entraba y `n` se quedaba en 0. Lo arreglé revisando que después de la `t` haya algo.
>
> También pensé qué pasa con un nombre como `t99999999999`: `n` se pasa del `int` y la cuenta truena. Le puse un límite de 8 dígitos; con eso lo más grande es 99,999,999 × 8, que sí cabe en un `int`.
>
> En `registro_de_trabajo` usé un arreglo de 4 strings. Lo importante es revisar **los dos lados** del índice: `indice < 0` y `indice >= 4`. Si solo reviso el `>= 4`, un -1 lee fuera del arreglo.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | `tN` → `-8*(N+1)` (otro nombre → 0); pool `%rax, %rbx, %r10, %r11` con índice validado en ambos extremos → `"ninguno"` |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Laboratorio de compiladores en C (C11, GCC), backend x86-64, asignación
ingenua de registros. Se compila con gcc -std=c11 -Wall -Wextra -Werror, sin
warnings. Solo librerías estándar y sin main() porque el harness ya tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Respeta exactamente estas firmas de api_sesion32.h:

int slot_temporal(const char *temporal);
const char *registro_de_trabajo(int indice);

Reglas:
- slot_temporal: si es 't' seguido SOLO de dígitos, regresa -8 * (N + 1)
  (t0 -> -8, t7 -> -64). Cualquier otro nombre -> 0: "x", "t", "t1x", "tt1",
  "T3", "t-1", "" o NULL. Si N es tan grande que la cuenta no cabe en int -> 0.
- registro_de_trabajo: 0 -> "%rax", 1 -> "%rbx", 2 -> "%r10", 3 -> "%r11".
  Índice 4 o más Y TAMBIÉN NEGATIVO -> "ninguno". Nunca leas fuera del arreglo.

OUTPUT: Solo el código de ia_sesion32_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion32.h"
#include <stddef.h>

int slot_temporal(const char *temporal) {
    if (!temporal || temporal[0] != 't' || temporal[1] == '\0') return 0;
    long n = 0;
    for (const char *p = temporal + 1; *p; p++) {
        if (*p < '0' || *p > '9') return 0;      // solo digitos despues de la t
        n = n * 10 + (*p - '0');
        if (n > 100000000L) return 0;            // evita overflow al multiplicar
    }
    return (int)(-8 * (n + 1));
}

static const char *const POOL[] = { "%rax", "%rbx", "%r10", "%r11" };
#define POOL_N ((int)(sizeof POOL / sizeof POOL[0]))

const char *registro_de_trabajo(int indice) {
    if (indice < 0 || indice >= POOL_N) return "ninguno";   // fuera del pool
    return POOL[indice];
}

// Complejidad: slot_temporal O(L), L = largo del nombre; registro_de_trabajo O(1)
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Desplazamiento de t0 y t7, nombre inválido, registros 0 y 3, e índice fuera del pool

### Salida del harness — versión Artesano (`artesano_sesion32_c.c`)
```text
=== AUDITORIA SESION 32 - Asignador directo de temporales a registros ===
Caso                               esperado:              obtenido:              resultado
[ 1] slot_temporal("t0")                esperado: -8           obtenido: -8           OK
[ 2] slot_temporal("t7")                esperado: -64          obtenido: -64          OK
[ 3] slot_temporal("x")                 esperado: 0            obtenido: 0            OK
[ 4] registro_de_trabajo(0)             esperado: %rax         obtenido: %rax         OK
[ 5] registro_de_trabajo(3)             esperado: %r11         obtenido: %r11         OK
[ 6] registro_de_trabajo(4)             esperado: ninguno      obtenido: ninguno      OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion32.md
```

### Salida del harness — versión IA (`ia_sesion32_c.c`)
```text
=== AUDITORIA SESION 32 - Asignador directo de temporales a registros ===
Caso                               esperado:              obtenido:              resultado
[ 1] slot_temporal("t0")                esperado: -8           obtenido: -8           OK
[ 2] slot_temporal("t7")                esperado: -64          obtenido: -64          OK
[ 3] slot_temporal("x")                 esperado: 0            obtenido: 0            OK
[ 4] registro_de_trabajo(0)             esperado: %rax         obtenido: %rax         OK
[ 5] registro_de_trabajo(3)             esperado: %r11         obtenido: %r11         OK
[ 6] registro_de_trabajo(4)             esperado: ninguno      obtenido: ninguno      OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion32.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
| Prueba | Esperado | Obtenido |
| :--- | :--- | :--- |
| `slot_temporal("t1")` | -16 | -16 |
| `slot_temporal("t10")` | -88 | -88 |
| `slot_temporal("t")` | 0 | 0 |
| `slot_temporal("t1x")` | 0 | 0 |
| `slot_temporal("tt1")` | 0 | 0 |
| `slot_temporal("T3")` (mayúscula) | 0 | 0 |
| `slot_temporal("t-1")` | 0 | 0 |
| `slot_temporal("t99999999999")` | 0 (no cabe) | 0 |
| `slot_temporal("")` / NULL | 0 | 0 |
| `registro_de_trabajo(1)` | `%rbx` | `%rbx` |
| `registro_de_trabajo(2)` | `%r10` | `%r10` |
| `registro_de_trabajo(-1)` | `ninguno` | `ninguno` |
| `registro_de_trabajo(-100)` | `ninguno` | `ninguno` |
| `registro_de_trabajo(1000)` | `ninguno` | `ninguno` |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, `registro_de_trabajo` revisaba solo un lado: `if (indice >= 4) return "ninguno"; return POOL[indice];`. El harness prueba los índices 0, 3 y 4, así que salía 6/6. Pero con `registro_de_trabajo(-1)` leía `POOL[-1]`, que está **fuera del arreglo**: puede regresar basura, otro string cualquiera o tronar.
>
> Lo detecté porque en la Fase 1 me acordé de revisar los dos lados. Compilé la versión de la IA con `-fsanitize=address`, llamé `registro_de_trabajo(-1)` y salió `global-buffer-overflow`.
>
> Lo arreglé poniendo en el contrato "4 o más **y también negativo**" y "nunca leas fuera del arreglo". La segunda versión ya tiene `indice < 0 || indice >= POOL_N`.
>
> También revisé que `slot_temporal("t")` diera 0 y no -8, porque la primera idea (la mía y la de la IA) era tratar "t" sin número como `t0`.
>
> Conclusión: con un índice `int` siempre hay que pensar en los negativos. El harness solo prueba el límite de arriba.

---
**Firma digital:** ReyesDiego002
