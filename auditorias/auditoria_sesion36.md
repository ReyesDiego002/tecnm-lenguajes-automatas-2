# Bitácora de Requerimientos y Auditoría IA — Sesión 36
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Traducción de Comparaciones y Saltos a Ensamblador  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Elegir el salto condicional correcto (con y sin signo) y evaluar la comparación  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Lo que más me costó fue aprenderme cuál es cuál. Con signo es `l` de *less* y `g` de *greater* (`jl`, `jg`), y sin signo es `b` de *below* y `a` de *above* (`jb`, `ja`). La diferencia importa porque, por ejemplo, `-1` sin signo es un número gigante: `jb` diría que no es menor que 5, pero `jl` sí.
>
> Puse `==` y `!=` hasta arriba, porque son iguales con o sin signo, y así no los repito en los dos bloques.
>
> Para comparar el operador usé `strcmp` completo. Al principio pensé en revisar solo `operador[0]` y luego ver si el segundo carácter es `=`, pero me di cuenta de que un `"="` solo (asignación) se iba a confundir con `"=="`, y `"<>"` con `"<"`. Con `strcmp` tiene que ser exactamente igual.
>
> En `evaluar_salto` aproveché que en C una comparación como `a < b` ya regresa 1 o 0, así que la regreso directo.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Tabla de 6 operadores → `jl/jle/jg/jge` (con signo), `jb/jbe/ja/jae` (sin signo), `je/jne`; comparación exacta del operador; desconocido → `nop` / 0 |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Laboratorio de compiladores en C (C11, GCC) sobre traducir comparaciones
a saltos condicionales de x86-64. Se compila con gcc -std=c11 -Wall -Wextra
-Werror, sin warnings. Solo librerías estándar y sin main() porque el harness ya
tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Respeta exactamente estas firmas de api_sesion36.h:

const char *salto_para(const char *operador, int con_signo);
int evaluar_salto(const char *operador, long a, long b);

Reglas:
- Operadores válidos EXACTOS: "<", "<=", ">", ">=", "==", "!=".
- Con signo: < jl, <= jle, > jg, >= jge. Sin signo: < jb, <= jbe, > ja, >= jae.
  == je y != jne en los dos casos.
- Compara el operador COMPLETO con strcmp: "=" no es "==", "<>" no es "<".
  Desconocido, "" o NULL -> "nop".
- evaluar_salto: 1 si a op b es verdadero (con signo), 0 si no.
  Desconocido o NULL -> 0.

Ejemplos: ("<",1)=jl, ("<",0)=jb, ("==",0)=je, ("<",3,5)=1, (">=",5,5)=1,
("!=",7,7)=0.

OUTPUT: Solo el código de ia_sesion36_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion36.h"
#include <string.h>
#include <stddef.h>

typedef struct {
    const char *op;
    const char *con_signo;   // jl/jle/jg/jge
    const char *sin_signo;   // jb/jbe/ja/jae
} Fila;

static const Fila TABLA[] = {
    { "<",  "jl",  "jb"  },
    { "<=", "jle", "jbe" },
    { ">",  "jg",  "ja"  },
    { ">=", "jge", "jae" },
    { "==", "je",  "je"  },
    { "!=", "jne", "jne" },
};

const char *salto_para(const char *operador, int con_signo) {
    if (!operador) return "nop";
    for (size_t i = 0; i < sizeof TABLA / sizeof TABLA[0]; i++) {
        if (strcmp(operador, TABLA[i].op) == 0)        // comparacion exacta
            return con_signo ? TABLA[i].con_signo : TABLA[i].sin_signo;
    }
    return "nop";
}

int evaluar_salto(const char *operador, long a, long b) {
    if (!operador) return 0;
    if (!strcmp(operador, "<"))  return a <  b;
    if (!strcmp(operador, "<=")) return a <= b;
    if (!strcmp(operador, ">"))  return a >  b;
    if (!strcmp(operador, ">=")) return a >= b;
    if (!strcmp(operador, "==")) return a == b;
    if (!strcmp(operador, "!=")) return a != b;
    return 0;
}

// Complejidad: O(1) en las dos (tabla fija de 6 operadores)
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Salto de `<` con y sin signo, salto de `==`, y evaluación de `<`, `>=` (con iguales) y `!=` (con iguales)

### Salida del harness — versión Artesano (`artesano_sesion36_c.c`)
```text
=== AUDITORIA SESION 36 - Instrucciones cmp, jmp y saltos condicionales ===
Caso                               esperado:              obtenido:              resultado
[ 1] salto_para("<", 1)                 esperado: jl           obtenido: jl           OK
[ 2] salto_para("<", 0)                 esperado: jb           obtenido: jb           OK
[ 3] salto_para("==", 0)                esperado: je           obtenido: je           OK
[ 4] evaluar_salto("<", 3, 5)           esperado: 1            obtenido: 1            OK
[ 5] evaluar_salto(">=", 5, 5)          esperado: 1            obtenido: 1            OK
[ 6] evaluar_salto("!=", 7, 7)          esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion36.md
```

### Salida del harness — versión IA (`ia_sesion36_c.c`)
```text
=== AUDITORIA SESION 36 - Instrucciones cmp, jmp y saltos condicionales ===
Caso                               esperado:              obtenido:              resultado
[ 1] salto_para("<", 1)                 esperado: jl           obtenido: jl           OK
[ 2] salto_para("<", 0)                 esperado: jb           obtenido: jb           OK
[ 3] salto_para("==", 0)                esperado: je           obtenido: je           OK
[ 4] evaluar_salto("<", 3, 5)           esperado: 1            obtenido: 1            OK
[ 5] evaluar_salto(">=", 5, 5)          esperado: 1            obtenido: 1            OK
[ 6] evaluar_salto("!=", 7, 7)          esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion36.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
| Operador | Con signo | Sin signo |
| :-: | :-: | :-: |
| `<` | `jl` | `jb` |
| `<=` | `jle` | `jbe` |
| `>` | `jg` | `ja` |
| `>=` | `jge` | `jae` |
| `==` | `je` | `je` |
| `!=` | `jne` | `jne` |
| `=` (asignación) | `nop` | `nop` |
| `<>` | `nop` | `nop` |
| `=<` | `nop` | `nop` |
| `<<` | `nop` | `nop` |
| `""` (vacío) | `nop` | `nop` |
| NULL | `nop` | `nop` |

| Evaluación | Esperado | Obtenido |
| :--- | :--- | :--- |
| `evaluar_salto("<=", 5, 5)` | 1 | 1 |
| `evaluar_salto(">", 5, 5)` | 0 | 0 |
| `evaluar_salto("<", -3, 2)` | 1 | 1 |
| `evaluar_salto("==", -1, -1)` | 1 | 1 |
| `evaluar_salto("=", 4, 4)` | 0 (operador inválido) | 0 |
| `evaluar_salto("<>", 1, 2)` | 0 (operador inválido) | 0 |
| `evaluar_salto(NULL, 1, 2)` | 0 | 0 |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, el operador se revisaba carácter por carácter: `if (op[0] == '<') return op[1] == '=' ? "jle" : "jl";` y algo parecido para `>`, `=` y `!`. Con los operadores del harness (`<`, `==`, `>=`, `!=`) funciona, y salía 6/6.
>
> Pero el contrato dice que un operador desconocido responde `nop` y evalúa a falso. Con esa lógica, `"="` (que es una **asignación**, no una comparación) entraba al caso `op[0] == '='` y regresaba `je`, y `evaluar_salto("=", 4, 4)` daba 1. También `"<>"` daba `jl` y `"<<"` (corrimiento de bits) daba `jl`. O sea, un error de dedo en el código fuente terminaría convertido en un salto válido.
>
> Lo detecté porque en la Fase 1 pensé exactamente en ese problema y por eso usé `strcmp`. Probé `"="`, `"<>"` y `"<<"` en las dos versiones, y la de la IA no regresaba `nop`.
>
> Lo arreglé poniendo en el contrato "compara el operador COMPLETO con strcmp", con los ejemplos de `"="` y `"<>"`. La segunda versión usa una tabla con `strcmp`, y además le pedí que revisara NULL.
>
> Conclusión: revisar solo el primer carácter es más rápido, pero acepta cosas que no son operadores. El harness solo prueba operadores buenos, nunca uno malo.

---
**Firma digital:** ReyesDiego002
