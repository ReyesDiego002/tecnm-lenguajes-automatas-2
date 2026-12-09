# Bitácora de Requerimientos y Auditoría IA — Sesión 34
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Marco de Pila (Stack Frame) y Prólogo/Epílogo  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Calcular la N de `subq $N, %rsp` para dejar la pila alineada a 16 y devolver el epílogo  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Al principio pensé que era nada más redondear `locales` a múltiplo de 16, como en la sesión 12. Con eso pasaban los casos 1, 2 y 3, pero el 4 (`(8, 1)`) me daba 16 y el harness espera 8. Me tuve que sentar a dibujar la pila:
> - al entrar a la función, `%rsp` está "chueco" 8 bytes por la dirección de retorno;
> - `pushq %rbp` le quita otros 8, y ya queda en múltiplo de 16;
> - cada registro callee-saved que empujo le quita 8 más.
>
> Entonces con 1 registro guardado ya voy 8 bytes desalineado, y con `subq $8` vuelvo a quedar bien. Por eso la cuenta es: sumo `8 * callee_saved + locales`, lo redondeo a 16 y le quito otra vez lo que ya empujé.
>
> Hice la cuenta en `long` porque `8 * callee_saved` con un número grande se puede pasar del `int`.
>
> El epílogo fue lo fácil: `leave` deshace todo (regresa `%rsp` a `%rbp` y saca `%rbp`) y `ret` regresa a quien llamó.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Menor N ≥ locales con `(8·k + N) % 16 == 0` (los callee-saved cuentan aunque no haya locales); negativos → -1; epílogo `"leave; ret"` |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Laboratorio de compiladores en C (C11, GCC) sobre el marco de pila en
x86-64 (ABI System V). Al entrar a una función %rsp está 8 bytes desalineado;
pushq %rbp lo deja en múltiplo de 16; luego se empujan k registros callee-saved
(8 bytes c/u) y se hace subq $N, %rsp. %rsp debe quedar en múltiplo de 16.
Se compila con gcc -std=c11 -Wall -Wextra -Werror, sin warnings. Solo librerías
estándar y sin main() porque el harness ya tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Respeta exactamente estas firmas de api_sesion34.h:

int marco_alineado(int locales, int callee_saved);
const char *epilogo(void);

Reglas:
- marco_alineado: la N MÁS CHICA con N >= locales y (8*callee_saved + N)
  múltiplo de 16. Los callee-saved cuentan SIEMPRE, aunque locales sea 0:
  (0,1) = 8, no 0. Negativos -> -1. Cuenta en long; si no cabe en int -> -1.
- epilogo: exactamente "leave; ret".

Ejemplos: (0,0)=0, (8,0)=16, (24,0)=32, (8,1)=8, (-1,0)=-1.

OUTPUT: Solo el código de ia_sesion34_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion34.h"
#include <limits.h>

/* Al entrar a la funcion %rsp = 16k - 8 (por la direccion de retorno).
 * push %rbp lo deja en multiplo de 16; cada callee-saved suma 8.
 * Buscamos el menor N >= locales tal que (8*callee + N) % 16 == 0. */
int marco_alineado(int locales, int callee_saved) {
    if (locales < 0 || callee_saved < 0) return -1;
    long ya = 8L * callee_saved;
    long fin = ((ya + locales + 15) / 16) * 16;   // redondeo hacia arriba a 16
    long n = fin - ya;
    return n > INT_MAX ? -1 : (int)n;
}

const char *epilogo(void) {
    return "leave; ret";
}

// Complejidad: O(1) en las dos
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Marco sin locales, con 8 y 24 bytes de locales, con un registro callee-saved, locales negativas y epílogo

### Salida del harness — versión Artesano (`artesano_sesion34_c.c`)
```text
=== AUDITORIA SESION 34 - Configuracion de punteros RBP y RSP ===
Caso                               esperado:              obtenido:              resultado
[ 1] marco_alineado(0, 0)               esperado: 0            obtenido: 0            OK
[ 2] marco_alineado(8, 0)               esperado: 16           obtenido: 16           OK
[ 3] marco_alineado(24, 0)              esperado: 32           obtenido: 32           OK
[ 4] marco_alineado(8, 1)               esperado: 8            obtenido: 8            OK
[ 5] marco_alineado(-1, 0)              esperado: -1           obtenido: -1           OK
[ 6] epilogo()                          esperado: leave; ret   obtenido: leave; ret   OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion34.md
```

### Salida del harness — versión IA (`ia_sesion34_c.c`)
```text
=== AUDITORIA SESION 34 - Configuracion de punteros RBP y RSP ===
Caso                               esperado:              obtenido:              resultado
[ 1] marco_alineado(0, 0)               esperado: 0            obtenido: 0            OK
[ 2] marco_alineado(8, 0)               esperado: 16           obtenido: 16           OK
[ 3] marco_alineado(24, 0)              esperado: 32           obtenido: 32           OK
[ 4] marco_alineado(8, 1)               esperado: 8            obtenido: 8            OK
[ 5] marco_alineado(-1, 0)              esperado: -1           obtenido: -1           OK
[ 6] epilogo()                          esperado: leave; ret   obtenido: leave; ret   OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion34.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
En cada una revisé que `(8·k + N) % 16 == 0`, o sea que `%rsp` quede alineado.

| `(locales, callee_saved)` | N esperada | N obtenida | `(8k+N) % 16` |
| :--- | :--- | :--- | :--- |
| `(0, 1)` | 8 | 8 | 0 |
| `(0, 2)` | 0 | 0 | 0 |
| `(16, 0)` | 16 | 16 | 0 |
| `(16, 1)` | 24 | 24 | 0 |
| `(1, 0)` | 16 | 16 | 0 |
| `(12, 3)` | 24 | 24 | 0 |
| `(40, 2)` | 48 | 48 | 0 |
| `(8, -1)` | -1 | -1 | — |
| `(2147483647, 0)` (no cabe en int) | -1 | -1 | — |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA había un atajo al principio: `if (locales == 0) return 0;`, con el comentario "si no hay locales no hace falta reservar". En el harness el único caso con 0 locales es `(0, 0)`, que justo da 0, así que salía 6/6.
>
> Pero con `(0, 1)` (una función sin variables locales que guarda `%rbx`) la IA regresaba 0, y la pila quedaba en `16k + 8`, **desalineada**. En la vida real eso hace que `printf` truene con `Segmentation fault`, porque libc usa instrucciones SSE (`movaps`) que necesitan la pila alineada a 16. Es un error de los feos, porque truena en otra función y no en la tuya.
>
> Lo detecté porque en la Fase 1 dibujé la pila y vi que los callee-saved mueven la alineación aunque no haya locales. Probé `(0, 1)` en las dos versiones y revisé `(8k + N) % 16`: con la de la IA daba 8 en lugar de 0.
>
> Lo arreglé poniendo en el contrato que los callee-saved cuentan **siempre**, con el ejemplo `(0, 1) = 8, no 0`. La segunda versión ya no tiene el atajo y usa la fórmula completa para todos los casos.
>
> Conclusión: "no reservar nada" no siempre es lo más seguro. La alineación depende de todo lo que se empujó antes, no solo de las locales.

---
**Firma digital:** ReyesDiego002
