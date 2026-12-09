# Bitácora de Requerimientos y Auditoría IA — Sesión 35
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Paso de Parámetros por Registro y Convención ABI  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Asignar argumentos enteros y flotantes a sus registros System V y contar los que van a la pila  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Hice dos arreglos, uno con los 6 registros enteros y otro con los 8 `%xmm`, como en la sesión 32 con los registros de trabajo. Ya aprendí a revisar el índice negativo antes de usar el arreglo.
>
> Lo que me confundió al principio fue si el índice era la posición en toda la firma o dentro de su tipo. Por ejemplo, en `f(int a, double b, int c)`, `c` es el segundo entero y va en `%rsi`, aunque sea el tercer argumento. El contrato dice que son contadores independientes, entonces el índice es dentro de su propio tipo.
>
> En `en_pila` mi primera idea fue `total - 6`, pero con `(7, 3)` me daba 1 y el harness espera 0. Es que de esos 7, solo 4 son enteros (caben en los 6) y 3 son flotantes (caben en los 8). Tuve que separarlos: `enteros = total - flotantes`, y luego ver cuánto sobra de cada banco por su lado.
>
> Al final puse que si `flotantes > total` regrese -1, porque no puede haber más flotantes que argumentos en total.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Banco entero de 6 (`%rdi..%r9`) y banco SSE de 8 (`%xmm0..%xmm7`) con contadores independientes; a la pila van los que sobran de cada banco por separado |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Laboratorio de compiladores en C (C11, GCC) sobre paso de parámetros en
x86-64 (ABI System V). Enteros/punteros en 6 registros y float/double en 8
registros %xmm, con contadores SEPARADOS. Se compila con gcc -std=c11 -Wall
-Wextra -Werror, sin warnings. Solo librerías estándar y sin main() porque el
harness ya tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Respeta exactamente estas firmas de api_sesion35.h:

const char *registro_argumento(int indice, char tipo);
int en_pila(int total, int flotantes);

Reglas:
- registro_argumento: indice es la posición dentro de su propio tipo.
  'e': 0..5 -> %rdi, %rsi, %rdx, %rcx, %r8, %r9; 6 o más -> "pila".
  'f': 0..7 -> %xmm0..%xmm7; 8 o más -> "pila". El límite de flotantes es 8,
  NO 6: no uses el mismo límite para los dos.
  Índice negativo o tipo que no sea 'e'/'f' -> "ninguno".
- en_pila: enteros = total - flotantes; regresa (enteros que pasan de 6) +
  (flotantes que pasan de 8). Negativos o flotantes > total -> -1.

Ejemplos: (0,'e')=%rdi, (5,'e')=%r9, (3,'f')=%xmm3, (6,'e')=pila,
en_pila(8,0)=2, en_pila(7,3)=0.

OUTPUT: Solo el código de ia_sesion35_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion35.h"

static const char *const GPR[] = { "%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9" };
static const char *const XMM[] = { "%xmm0", "%xmm1", "%xmm2", "%xmm3",
                                   "%xmm4", "%xmm5", "%xmm6", "%xmm7" };

const char *registro_argumento(int indice, char tipo) {
    if (indice < 0) return "ninguno";
    if (tipo == 'e') return indice < 6 ? GPR[indice] : "pila";   // banco entero: 6
    if (tipo == 'f') return indice < 8 ? XMM[indice] : "pila";   // banco SSE: 8 (independiente)
    return "ninguno";
}

int en_pila(int total, int flotantes) {
    if (total < 0 || flotantes < 0 || flotantes > total) return -1;
    int enteros = total - flotantes;
    int sobra_e = enteros   > 6 ? enteros   - 6 : 0;
    int sobra_f = flotantes > 8 ? flotantes - 8 : 0;
    return sobra_e + sobra_f;
}

// Complejidad: O(1) en las dos
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Primer y sexto entero, cuarto flotante, séptimo entero (pila), firma de 8 enteros y firma mixta de 7 argumentos

### Salida del harness — versión Artesano (`artesano_sesion35_c.c`)
```text
=== AUDITORIA SESION 35 - Mapeo a registros RDI, RSI, RDX, RCX, R8, R9 ===
Caso                               esperado:              obtenido:              resultado
[ 1] registro_argumento(0, 'e')         esperado: %rdi         obtenido: %rdi         OK
[ 2] registro_argumento(5, 'e')         esperado: %r9          obtenido: %r9          OK
[ 3] registro_argumento(3, 'f')         esperado: %xmm3        obtenido: %xmm3        OK
[ 4] registro_argumento(6, 'e')         esperado: pila         obtenido: pila         OK
[ 5] en_pila(8, 0)                      esperado: 2            obtenido: 2            OK
[ 6] en_pila(7, 3)                      esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion35.md
```

### Salida del harness — versión IA (`ia_sesion35_c.c`)
```text
=== AUDITORIA SESION 35 - Mapeo a registros RDI, RSI, RDX, RCX, R8, R9 ===
Caso                               esperado:              obtenido:              resultado
[ 1] registro_argumento(0, 'e')         esperado: %rdi         obtenido: %rdi         OK
[ 2] registro_argumento(5, 'e')         esperado: %r9          obtenido: %r9          OK
[ 3] registro_argumento(3, 'f')         esperado: %xmm3        obtenido: %xmm3        OK
[ 4] registro_argumento(6, 'e')         esperado: pila         obtenido: pila         OK
[ 5] en_pila(8, 0)                      esperado: 2            obtenido: 2            OK
[ 6] en_pila(7, 3)                      esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion35.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
| Prueba | Esperado | Obtenido |
| :--- | :--- | :--- |
| `registro_argumento(0, 'f')` | `%xmm0` | `%xmm0` |
| `registro_argumento(6, 'f')` | `%xmm6` | `%xmm6` |
| `registro_argumento(7, 'f')` (octavo flotante) | `%xmm7` | `%xmm7` |
| `registro_argumento(8, 'f')` (noveno flotante) | `pila` | `pila` |
| `registro_argumento(1, 'e')` | `%rsi` | `%rsi` |
| `registro_argumento(4, 'e')` | `%r8` | `%r8` |
| `registro_argumento(-1, 'e')` | `ninguno` | `ninguno` |
| `registro_argumento(2, 'x')` (tipo raro) | `ninguno` | `ninguno` |
| `en_pila(6, 0)` | 0 | 0 |
| `en_pila(14, 8)` (6 enteros + 8 flotantes, todo cabe) | 0 | 0 |
| `en_pila(12, 10)` (2 enteros + 10 flotantes) | 2 | 2 |
| `en_pila(20, 10)` (10 enteros + 10 flotantes) | 6 | 6 |
| `en_pila(9, 9)` (9 flotantes) | 1 | 1 |
| `en_pila(0, 0)` | 0 | 0 |
| `en_pila(3, 5)` (más flotantes que total) | -1 | -1 |
| `en_pila(-1, 0)` | -1 | -1 |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, `registro_argumento` revisaba el límite **antes** de ver el tipo: `if (indice >= 6) return "pila";` y ya después escogía el arreglo según `tipo`. Para los enteros está bien, pero a los flotantes les quitaba `%xmm6` y `%xmm7`: con `registro_argumento(6, 'f')` regresaba `"pila"` cuando debía ser `%xmm6`.
>
> El harness no lo detecta, porque el único flotante que prueba es el índice 3 (`%xmm3`), que está abajo de 6 en los dos bancos, así que salía 6/6. Pero una función con 7 u 8 `double` mandaría a la pila argumentos que el que la llama dejó en `%xmm6` y `%xmm7`, y la función leería basura.
>
> Lo detecté porque el contrato dice que son contadores **independientes** y el banco de flotantes tiene 8. Probé `(6, 'f')` y `(7, 'f')` en las dos versiones, y la de la IA me dio `pila` en las dos.
>
> Lo arreglé poniendo en el contrato que el límite de flotantes es 8 y que "no uses el mismo límite para los dos". La segunda versión revisa el límite **dentro** de cada `if (tipo == ...)`, con 6 para `'e'` y 8 para `'f'`.
>
> Conclusión: cuando hay dos tablas de distinto tamaño, el límite tiene que ir con su tabla. Un `if` general antes de ver el tipo mezcla los dos.

---
**Firma digital:** ReyesDiego002
