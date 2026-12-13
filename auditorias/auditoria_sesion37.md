# Bitácora de Requerimientos y Auditoría IA — Sesión 37
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Integración del Pipeline Completo del Compilador  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Emitir un archivo `.s` completo (sección, símbolo global, prólogo, cuerpo y epílogo) en un buffer  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Aquí se junta todo lo de las últimas sesiones: el `pushq %rbp` / `movq %rsp, %rbp` del prólogo (sesión 34), el `leave; ret` del epílogo y el valor de regreso en `%rax`.
>
> Lo primero que me salió mal fue el `%`. En `printf` el `%` es especial, entonces si escribo `"pushq %rbp"` en el formato, el compilador cree que `%r` es un formato y con `-Werror` ni compila. Hay que escribir `%%rbp` para que salga un solo `%`.
>
> Lo que más me costó fue la regla de "si no cabe, no se escribe nada". Con `snprintf` normal, si el buffer es chico igual escribe un pedazo cortado (por ejemplo `".text\n.globl m"`). Encontré que `snprintf(NULL, 0, ...)` no escribe nada pero te regresa cuánto **ocuparía**. Entonces primero mido, y solo si `largo < cap` lo escribo de verdad.
>
> Puse el formato en un `#define` para no escribirlo dos veces (una para medir y otra para escribir), así no se me desincronizan.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | `.text`, `.globl`, etiqueta, prólogo, `movq $N, %rax`, `leave`, `ret`, una pieza por línea; medir antes de escribir: si no cabe, buffer intacto y -1 |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Laboratorio de compiladores en C (C11, GCC): último paso del pipeline,
emitir un archivo .s que GNU as acepte. Se compila con gcc -std=c11 -Wall -Wextra
-Werror, sin warnings. Solo librerías estándar y sin main() porque el harness ya
tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores (x86-64, AT&T).

ESPECIFICACIÓN: Respeta exactamente esta firma de api_sesion37.h:

int emitir_funcion(const char *nombre, int retorno, char *salida, int cap);

Escribe en salida, cada pieza en su línea terminada en '\n':
.text
.globl <nombre>
<nombre>:
	pushq %rbp
	movq %rsp, %rbp
	movq $<retorno>, %rax
	leave
	ret
- Regresa 0 si escribió.
- -1 si nombre o salida son NULL, nombre vacío o cap <= 0.
- SI NO CABE COMPLETO NO ESCRIBAS NADA (el buffer debe quedar intacto) y
  regresa -1. Mide primero con snprintf(NULL, 0, ...) y solo si cabe escribe.

Ejemplos: ("main", 7, b, 512) -> 0 y contiene ".globl main", "pushq %rbp",
"movq $7, %rax". ("main", 7, b, 16) -> -1.

OUTPUT: Solo el código de ia_sesion37_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion37.h"
#include <stdio.h>
#include <stddef.h>

int emitir_funcion(const char *nombre, int retorno, char *salida, int cap) {
    static const char *const fmt =
        ".text\n"
        ".globl %s\n"
        "%s:\n"
        "\tpushq %%rbp\n"
        "\tmovq %%rsp, %%rbp\n"
        "\tmovq $%d, %%rax\n"
        "\tleave\n"
        "\tret\n";

    if (!nombre || !*nombre || !salida || cap <= 0) return -1;

    // 1) medir sin escribir; 2) solo si cabe completo, escribir
    int n = snprintf(NULL, 0, fmt, nombre, nombre, retorno);
    if (n < 0 || n >= cap) return -1;          // buffer intacto si no cabe
    snprintf(salida, (size_t)cap, fmt, nombre, nombre, retorno);
    return 0;
}

// Complejidad: O(L), L = largo del texto generado
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Emisión correcta de `main` con retorno 7, presencia de `.globl main`, `pushq %rbp` y `movq $7, %rax`, nombre NULL y buffer de 16 bytes

### Salida del harness — versión Artesano (`artesano_sesion37_c.c`)
```text
=== AUDITORIA SESION 37 - Conexion de Frontend, TAC y Backend ===
Caso                               esperado:              obtenido:              resultado
[ 1] emitir_funcion("main", 7)          esperado: 0            obtenido: 0            OK
[ 2] salida .globl main                 esperado: 1            obtenido: 1            OK
[ 3] salida pushq %rbp                  esperado: 1            obtenido: 1            OK
[ 4] salida movq $7, %rax               esperado: 1            obtenido: 1            OK
[ 5] emitir_funcion(NULL)               esperado: -1           obtenido: -1           OK
[ 6] buffer de 16 bytes                 esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion37.md
```

### Salida del harness — versión IA (`ia_sesion37_c.c`)
```text
=== AUDITORIA SESION 37 - Conexion de Frontend, TAC y Backend ===
Caso                               esperado:              obtenido:              resultado
[ 1] emitir_funcion("main", 7)          esperado: 0            obtenido: 0            OK
[ 2] salida .globl main                 esperado: 1            obtenido: 1            OK
[ 3] salida pushq %rbp                  esperado: 1            obtenido: 1            OK
[ 4] salida movq $7, %rax               esperado: 1            obtenido: 1            OK
[ 5] emitir_funcion(NULL)               esperado: -1           obtenido: -1           OK
[ 6] buffer de 16 bytes                 esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion37.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
**Archivo `.s` generado para `("main", 7)`:**
```asm
.text
.globl main
main:
	pushq %rbp
	movq %rsp, %rbp
	movq $7, %rax
	leave
	ret
```
Lo guardé como `prueba.s`, lo ensamblé con `gcc prueba.s -o prog` y al correr `./prog` el programa **regresó 7** (`echo $?`). O sea que el `.s` sí es válido para el ensamblador.

| Prueba | Esperado | Obtenido |
| :--- | :--- | :--- |
| buffer de 16 llenado con `#` antes de llamar | -1 y buffer intacto | -1, los 16 `#` siguen igual |
| `cap` exacto (81 bytes) | 0 | 0 |
| `cap` uno menos (80 bytes) | -1 | -1 |
| `("main", -3)` | contiene `movq $-3, %rax` | sí |
| nombre vacío `""` | -1 | -1 |
| `salida` NULL | -1 | -1 |
| `cap = 0` | -1 | -1 |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, escribía directo: `int n = snprintf(salida, cap, fmt, ...); if (n >= cap) return -1;`. Regresaba -1 cuando no cabía, así que el caso 6 salía OK y daba 6/6. Pero `snprintf` ya había escrito en el buffer un pedazo cortado: `".text\n.globl ma"`. El contrato dice "si falta espacio **no se escribe nada**", y el harness solo revisa el -1, no el contenido del buffer.
>
> Eso importa porque el que llama podría tener algo útil en ese buffer (otra función ya generada), y lo perdería. O peor: si ignora el -1, guardaría un `.s` cortado que `as` no va a aceptar.
>
> Lo detecté llenando un buffer de 16 bytes con `#`, llamando a la función y revisando si seguían los 16 `#`. Con la versión de la IA ya no estaban.
>
> Lo arreglé poniendo en el contrato "si no cabe completo no escribas nada" y la pista de medir primero con `snprintf(NULL, 0, ...)`. La segunda versión mide, compara contra `cap` y solo escribe si cabe.
>
> Conclusión: regresar el código de error correcto no basta si la función ya hizo el daño antes. Hay que revisar **qué dejó** la función, no solo qué regresó.

---
**Firma digital:** ReyesDiego002
