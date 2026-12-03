# Bitácora de Requerimientos y Auditoría IA — Sesión 30
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Hito 3: Generador de TAC y Optimizador End-to-End  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Traducir un AST a TAC plegando constantes e identidades en la misma pasada  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Este hito junta la sesión 22 (AST a TAC en postorden) con la 28 (plegado). La diferencia es que ahora cada nodo, además del "lugar" donde quedó su valor (`x`, `6`, `_t0`), tiene que avisar si es **constante** y cuánto vale. Por eso mi función `recorrer()` regresa 1 o 0 (constante o no) y deja el valor en `*v` y el nombre en `lugar`.
>
> Con eso el plegado funciona solo con subárboles: en `(2 + 3) * (4 + 5)` el `+` de la izquierda regresa "constante 5", el de la derecha "constante 9", y el `*` ve que los dos son constantes y calcula 45 sin escribir nada.
>
> Me atoré con un error de compilación que no esperaba: al principio hice los buffers de 32 caracteres, y GCC con `-Werror` me marcó `format-truncation`. En una línea de 64 metía 3 nombres de hasta 31 caracteres, y no caben. Lo arreglé bajando los buffers a 20 (19 × 3 + 6 = 63, sí cabe). El `valor` del nodo es de 16, así que 20 alcanza.
>
> La división entre cero la reviso con el valor `b` ya calculado (`b != 0`), no viendo si el hijo es la hoja `"0"`. Así también detecta `10 / (5 - 5)`.
>
> Para no usar globales metí el arreglo, `max`, el contador de líneas y el de temporales en un struct `Ctx` que le paso a la recursión.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Postorden que propaga "es constante + valor + lugar", plegado de subárboles, identidades, división entre 0 revisada con el valor calculado, y resultado = último temporal o literal |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Hito 3 de un laboratorio de compiladores en C (C11, GCC): traducir un AST
a TAC y plegar constantes en la misma pasada. Se compila con gcc -std=c11 -Wall
-Wextra -Werror, sin warnings (GCC avisa si un snprintf podría cortarse). Solo
librerías estándar, sin globales y sin main() porque el harness ya tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Respeta exactamente esto de api_sesion30.h:

typedef struct Nodo {
    char tipo;      // 'N' número, 'V' variable, 'B' binario
    char op;
    char valor[16];
    struct Nodo *izq;
    struct Nodo *der;
} Nodo;

int generar_tac_opt(const Nodo *raiz, char lineas[][64], int max,
                    char *resultado, int cap);

Reglas:
- Postorden. Cada nodo regresa: si es constante, su valor y su "lugar"
  (número, variable o _tK).
- Si los dos hijos son constantes (aunque sean subárboles ya plegados),
  calcula y NO generes línea. (2+3)*(4+5) -> "45" y 0 líneas.
- División entre cero: revisa el VALOR calculado del divisor, no si la hoja es
  "0". 10/(5-5) NO se pliega ni se divide; genera "_t0 = 10 / 0".
- Identidades sin línea: x+0, 0+x, x*1, 1*x -> x; x*0, 0*x -> 0.
- Si no se puede: siguiente temporal (_t0, _t1...) y "_tK = izq op der".
- Regresa cuántas líneas escribió (nunca más de max) y pon en resultado el
  lugar final con snprintf(cap).
- Usa buffers de 20 para los nombres (3 nombres + 6 caracteres caben en 64).
- raiz o lineas NULL: regresa 0 y resultado vacío.

Ejemplos: x + 2*3 -> "_t0 = x + 6", resultado "_t0";
x*y + 2*3 -> línea 1 "_t1 = _t0 + 6"; x + 0 -> resultado "x".

OUTPUT: Solo el código de ia_sesion30_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion30.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char (*out)[64];
    int max, n, t;
} Gen;

typedef struct {
    int cte;       // 1 si es constante conocida
    long val;      // su valor (si cte)
    char lugar[20];
} Res;

static Res constante(long v) {
    Res r; r.cte = 1; r.val = v;
    snprintf(r.lugar, sizeof r.lugar, "%ld", v);
    return r;
}

static Res visitar(const Nodo *nd, Gen *g) {
    Res r; r.cte = 0; r.val = 0; strcpy(r.lugar, "?");
    if (!nd) return r;
    if (nd->tipo == 'N') return constante(strtol(nd->valor, NULL, 10));
    if (nd->tipo == 'V') { snprintf(r.lugar, sizeof r.lugar, "%s", nd->valor); return r; }

    Res a = visitar(nd->izq, g);   // postorden
    Res b = visitar(nd->der, g);
    char op = nd->op;

    if (a.cte && b.cte) {
        if (op == '+') return constante(a.val + b.val);
        if (op == '-') return constante(a.val - b.val);
        if (op == '*') return constante(a.val * b.val);
        if (op == '/' && b.val != 0) return constante(a.val / b.val);  // /0 NO se pliega
    }
    // identidades
    if (op == '+' && b.cte && b.val == 0) return a;
    if (op == '+' && a.cte && a.val == 0) return b;
    if (op == '*' && ((a.cte && a.val == 0) || (b.cte && b.val == 0))) return constante(0);
    if (op == '*' && b.cte && b.val == 1) return a;
    if (op == '*' && a.cte && a.val == 1) return b;

    snprintf(r.lugar, sizeof r.lugar, "_t%d", g->t++);
    if (g->n < g->max) {
        snprintf(g->out[g->n], 64, "%s = %s %c %s", r.lugar, a.lugar, op, b.lugar);
        g->n++;
    }
    return r;
}

int generar_tac_opt(const Nodo *raiz, char lineas[][64], int max, char *resultado, int cap) {
    if (resultado && cap > 0) resultado[0] = '\0';
    if (!raiz || !lineas || max < 0) return 0;
    Gen g = { lineas, max, 0, 0 };
    Res r = visitar(raiz, &g);
    if (resultado && cap > 0) snprintf(resultado, (size_t)cap, "%s", r.lugar);
    return g.n;
}

// Complejidad: O(n) en tiempo, n = nodos; memoria O(h) por la recursion, h = altura
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Plegado parcial con variable, resultado en temporal, dos operaciones con temporal previo, árbol todo constante (líneas y resultado) e identidad x + 0

### Salida del harness
```text
=== AUDITORIA SESION 30 - AST a TAC optimizado de punta a punta ===
Caso                               esperado:              obtenido:              resultado
[ 1] x + 2 * 3 (linea)                  esperado: _t0 = x + 6  obtenido: _t0 = x + 6  OK
[ 2] x + 2 * 3 (resultado)              esperado: _t0          obtenido: _t0          OK
[ 3] x * y + 2 * 3
     esperado: _t1 = _t0 + 6
     obtenido: _t1 = _t0 + 6
     -> OK
[ 4] todo constante: sin lineas         esperado: 0            obtenido: 0            OK
[ 5] todo constante: resultado          esperado: 45           obtenido: 45           OK
[ 6] x + 0 (identidad)                  esperado: x            obtenido: x            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion30.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
| Árbol | Esperado | Obtenido |
| :--- | :--- | :--- |
| `10 / (5 - 5)` | no se pliega: `_t0 = 10 / 0` | `_t0 = 10 / 0`, sin tronar |
| `10 / 0` | `_t0 = 10 / 0` | igual |
| `x / 0` | `_t0 = x / 0` | igual |
| `x * 1 + 0` | resultado `x`, 0 líneas | `x`, 0 |
| `x * 0 + y` | resultado `y`, 0 líneas | `y`, 0 |
| `(2 + 3) * x` | `_t0 = 5 * x` | igual |
| `x * (3 - 3) + y` | resultado `y`, 0 líneas | `y`, 0 |
| `(x + y) * (x - y)` | `_t0 = x + y`, `_t1 = x - y`, `_t2 = _t0 * _t1` | igual |
| mismo árbol con `max = 1` | 1 línea, sin desbordar | 1 línea |
| raíz NULL | 0 y resultado vacío | 0, `""` |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, la división entre cero se revisaba viendo el **nodo**, no el valor: `if (op == '/' && nd->der->tipo == 'N' && strcmp(nd->der->valor, "0") == 0)` → no plegar. Con eso `10 / 0` sí se respetaba, pero `10 / (5 - 5)` no. El `(5 - 5)` se plegaba a 0, el nodo derecho no era la hoja `"0"`, la IA pensaba que se podía dividir y hacía `10 / 0` en C. El programa tronaba con `Floating point exception`.
>
> El harness no prueba ninguna división, así que salía 6/6. El contrato dice "no pliegues una división entre cero", y el caso de un cero que sale de otra operación es justo el que más importa en un optimizador que pliega de abajo hacia arriba.
>
> Lo detecté porque en la Fase 1 decidí revisar `b != 0` con el valor ya calculado. Probé `10 / (5 - 5)` en las dos versiones y la de la IA tronó.
>
> Lo arreglé poniendo en el contrato que revise el **valor calculado** del divisor y no si la hoja es "0", con el ejemplo de `10 / (5 - 5)`. La segunda versión usa `b.val != 0`.
>
> También me pasó en mi versión lo de los buffers de 32 que no cabían en la línea de 64. Lo dejé en el contrato para que la IA no cayera en lo mismo.
>
> Conclusión: en un optimizador que pliega de abajo hacia arriba, un hijo puede volverse constante aunque no sea una hoja. Toda revisión tiene que usar el valor calculado y no la forma del nodo.

---
**Firma digital:** ReyesDiego002
