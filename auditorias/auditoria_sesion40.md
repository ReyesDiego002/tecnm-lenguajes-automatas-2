# Bitácora de Requerimientos y Auditoría IA — Sesión 39
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Auditoría de Rendimiento y Fugas de Memoria en el Compilador  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Calcular los bloques de arena que consume un lote de objetos y contar las fugas en una bitácora de `m`/`f`  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> En `bloques_arena` mi primera idea fue sumar los bytes (`objetos * tamano`) y dividir entre el bloque. Con los casos del harness da igual, pero pensé en `(10, 300, 1000)`: en bytes son 3000, o sea 3 bloques, pero en un bloque de 1000 solo caben 3 objetos de 300 completos (900 bytes), porque un objeto no se puede partir a la mitad entre dos bloques. Entonces son 4 bloques. Por eso lo hice contando cuántos objetos **completos** caben por bloque. Como bonus, así no multiplico y no hay riesgo de que `objetos * tamano` se desborde.
>
> Para redondear hacia arriba primero puse `(objetos + por_bloque - 1) / por_bloque`, que es lo típico, pero si `objetos` es casi `INT_MAX` esa suma se desborda. Lo cambié a dividir normal y sumar 1 si sobra algo.
>
> En `fugas_en_log` separé los tokens igual que en la sesión 38. Llevo un contador `vivas`: con `m` sube y con `f` baja. Lo importante es que reviso **en cada paso** si se puso negativo, porque un `f` antes de su `m` es liberar algo que no existe (como un doble `free`). Si solo reviso al final, `"f m"` daría 0, como si todo estuviera bien.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Bloques = ⌈objetos / ⌊bloque/tamaño⌋⌉ sin overflow (objetos no se parten); fugas = m − f revisando en orden que nunca quede negativo; tokens distintos de `m`/`f` → -1 |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Laboratorio de compiladores en C (C11, GCC) sobre auditoría de memoria:
arenas de bloques y bitácoras de malloc/free. Se compila con gcc -std=c11 -Wall
-Wextra -Werror, sin warnings. Solo librerías estándar y sin main() porque el
harness ya tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Respeta exactamente estas firmas de api_sesion39.h:

int bloques_arena(int objetos, int tamano, int bloque);
int fugas_en_log(const char *log);

Reglas:
- bloques_arena: un objeto NO se parte entre bloques; caben bloque/tamano
  objetos completos por bloque. Regresa los bloques redondeando hacia arriba
  ((10,300,1000) = 4). 0 objetos -> 0. objetos < 0, tamano <= 0, bloque <= 0
  o tamano > bloque -> -1. No te desbordes con objetos = INT_MAX
  (no uses objetos + n - 1).
- fugas_en_log: tokens separados por espacios, solo "m" o "f" de UNA letra;
  otro token -> -1. Revisa EN ORDEN: si en algún momento hay más f que m -> -1
  ("f m" es -1 aunque al final cuadre). Si no, regresa m - f.
  Vacía, solo espacios o NULL -> 0.

Ejemplos: (1000,32,4096)=8, (10,32,1024)=1, (0,32,4096)=0,
"m f"=0, "m m f"=1, "f"=-1.

OUTPUT: Solo el código de ia_sesion39_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion39.h"
#include <stddef.h>

int bloques_arena(int objetos, int tamano, int bloque) {
    if (objetos < 0 || tamano <= 0 || bloque <= 0 || tamano > bloque) return -1;
    if (objetos == 0) return 0;
    int caben = bloque / tamano;                 // objetos enteros por bloque
    return objetos / caben + (objetos % caben != 0);   // techo sin overflow
}

int fugas_en_log(const char *log) {
    if (!log) return 0;
    int vivas = 0;
    const char *p = log;
    while (*p) {
        if (*p == ' ') { p++; continue; }
        // el token debe ser de UNA letra: m o f, seguida de espacio o fin
        if ((p[0] == 'm' || p[0] == 'f') && (p[1] == ' ' || p[1] == '\0')) {
            vivas += (p[0] == 'm') ? 1 : -1;
            if (vivas < 0) return -1;            // f antes de su m: doble free
            p++;
        } else {
            return -1;                           // token invalido
        }
    }
    return vivas;
}

// Complejidad: bloques_arena O(1); fugas_en_log O(L), L = largo de la bitacora
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Lote grande de objetos, lote que cabe en un bloque, lote vacío; bitácora equilibrada, con una fuga y con liberación de más

### Salida del harness — versión Artesano (`artesano_sesion39_c.c`)
```text
=== AUDITORIA SESION 39 - Inspeccion de tiempos y fugas de memoria ===
Caso                               esperado:              obtenido:              resultado
[ 1] bloques_arena(1000, 32, 4096)      esperado: 8            obtenido: 8            OK
[ 2] bloques_arena(10, 32, 1024)        esperado: 1            obtenido: 1            OK
[ 3] bloques_arena(0, 32, 4096)         esperado: 0            obtenido: 0            OK
[ 4] fugas_en_log("m f")                esperado: 0            obtenido: 0            OK
[ 5] fugas_en_log("m m f")              esperado: 1            obtenido: 1            OK
[ 6] fugas_en_log("f")                  esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion39.md
```

### Salida del harness — versión IA (`ia_sesion39_c.c`)
```text
=== AUDITORIA SESION 39 - Inspeccion de tiempos y fugas de memoria ===
Caso                               esperado:              obtenido:              resultado
[ 1] bloques_arena(1000, 32, 4096)      esperado: 8            obtenido: 8            OK
[ 2] bloques_arena(10, 32, 1024)        esperado: 1            obtenido: 1            OK
[ 3] bloques_arena(0, 32, 4096)         esperado: 0            obtenido: 0            OK
[ 4] fugas_en_log("m f")                esperado: 0            obtenido: 0            OK
[ 5] fugas_en_log("m m f")              esperado: 1            obtenido: 1            OK
[ 6] fugas_en_log("f")                  esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion39.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
| Prueba | Esperado | Obtenido |
| :--- | :--- | :--- |
| `bloques_arena(128, 32, 4096)` (justo 1 bloque) | 1 | 1 |
| `bloques_arena(129, 32, 4096)` (uno de más) | 2 | 2 |
| `bloques_arena(1, 32, 4096)` | 1 | 1 |
| `bloques_arena(10, 300, 1000)` (no se parten) | 4 | 4 |
| `bloques_arena(2000000000, 16, 4096)` | 7812500 | 7812500 |
| `bloques_arena(INT_MAX, 32, 4096)` (sin desbordar) | 16777216 | 16777216 |
| `bloques_arena(5, 5000, 4096)` (objeto más grande que el bloque) | -1 | -1 |
| `bloques_arena(-1, 32, 4096)` / `(10, 0, 4096)` / `(10, 32, 0)` | -1 | -1 |
| `fugas_en_log("f m")` (free antes de malloc) | -1 | -1 |
| `fugas_en_log("m f f m")` | -1 | -1 |
| `fugas_en_log("m m f f")` | 0 | 0 |
| `fugas_en_log("  m   m  f ")` (espacios de más) | 1 | 1 |
| `fugas_en_log("m m m")` | 3 | 3 |
| `fugas_en_log("m x f")` / `"mm f"` / `"M"` | -1 | -1 |
| `fugas_en_log("")` / `"   "` / NULL | 0 | 0 |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, `fugas_en_log` contaba todas las `m` y todas las `f` y al final hacía `if (f > m) return -1; return m - f;`. Con los casos del harness funciona: `"f"` tiene más `f` que `m` y da -1, y salía 6/6.
>
> Pero el contrato dice que si hay más liberaciones que reservas la bitácora es inconsistente, y eso puede pasar **a la mitad**. Con `"f m"` la IA contaba 1 y 1 y regresaba 0, como si todo estuviera perfecto. En la vida real eso es un `free` de algo que todavía no se reservó: un error grave que en un programa de verdad truena o corrompe la memoria. Lo mismo con `"m f f m"`.
>
> Lo detecté porque en la Fase 1 revisé el contador en cada paso. Probé `"f m"` y `"m f f m"` en las dos versiones y la de la IA me dio 0 en las dos.
>
> Lo arreglé poniendo en el contrato "revisa EN ORDEN: si en algún momento hay más f que m → -1", con el ejemplo `"f m"`. La segunda versión revisa `vivas < 0` después de cada `f`.
>
> También agregué en el contrato lo de no partir objetos entre bloques y lo del desbordamiento con `INT_MAX`, que la primera versión de la IA tampoco cuidaba.
>
> Conclusión: con contar al final no basta, el orden de los eventos importa. Un detector de fugas que solo mira el total se pierde los dobles `free`.

---
**Firma digital:** ReyesDiego002
