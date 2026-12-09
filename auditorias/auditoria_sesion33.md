# Bitácora de Requerimientos y Auditoría IA — Sesión 33
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Derramamiento a Memoria (Register Spilling)  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Calcular las ranuras de derrame y elegir la víctima por próximo uso más lejano  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> `ranuras_derrame` es una resta, pero al principio la puse sin el `if` y en `(3, 8)` me daba -5, como si se pudieran reservar ranuras negativas. Le agregué el `if (vivas <= registros) return 0;`. También le puse un `if` para negativos, porque no tiene sentido tener -3 valores vivos.
>
> En `victima_desalojo` es buscar el máximo de un arreglo. Me atoré con el empate: si uso `>=`, en `{2, 2, 2}` me regresa el índice 2 (el último), y el contrato dice que gana el **menor**. Con `>` solo cambio cuando encuentro uno estrictamente más grande, así se queda el primero.
>
> Lo de por qué sacar el que se usa más tarde lo entendí así: si saco uno que voy a necesitar en la siguiente instrucción, lo tengo que volver a cargar luego luego, y eso es más lento. Si saco el que se usa al final, ese viaje a la pila pasa una sola vez.
>
> Para el NULL revisé `proximos == NULL || n <= 0`, las dos condiciones por separado, porque alguien podría mandar NULL con un `n` mayor que 0.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Ranuras = `max(vivas − registros, 0)`; víctima = índice del próximo uso máximo, empate al menor; NULL o vacío → -1 |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Laboratorio de compiladores en C (C11, GCC) sobre derrame de registros a
la pila. Se compila con gcc -std=c11 -Wall -Wextra -Werror, sin warnings. Solo
librerías estándar y sin main() porque el harness ya tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Respeta exactamente estas firmas de api_sesion33.h:

int ranuras_derrame(int vivas, int registros);
int victima_desalojo(const int *proximos, int n);

Reglas:
- ranuras_derrame: si vivas <= registros -> 0; si no, vivas - registros.
  Negativos -> 0.
- victima_desalojo: índice del valor con el próximo uso MÁS LEJANO (mayor
  número). Empate -> gana el índice MENOR (compara con >, no >=).
- Si proximos es NULL O n <= 0 -> -1. Revisa NULL aunque n sea mayor que 0.

Ejemplos: (12,8)=4, (10,8)=2, (3,8)=0, {1,9,4}=1, {2,2,2}=0, (NULL,0)=-1.

OUTPUT: Solo el código de ia_sesion33_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion33.h"
#include <stddef.h>

int ranuras_derrame(int vivas, int registros) {
    if (vivas < 0 || registros < 0) return 0;     // entrada sin sentido
    int sobran = vivas - registros;
    return sobran > 0 ? sobran : 0;               // solo los que no caben
}

int victima_desalojo(const int *proximos, int n) {
    if (proximos == NULL || n <= 0) return -1;    // NULL o vacio: no hay victima
    int mejor = 0;
    for (int i = 1; i < n; i++) {
        if (proximos[i] > proximos[mejor])        // estrictamente mayor: empate -> indice menor
            mejor = i;
    }
    return mejor;
}

// Complejidad: ranuras_derrame O(1); victima_desalojo O(n)
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Ranuras con 12, 10 y 3 valores vivos contra 8 registros; víctima con máximo único, con empate total y con arreglo NULL

### Salida del harness — versión Artesano (`artesano_sesion33_c.c`)
```text
=== AUDITORIA SESION 33 - Manejo de pila ante agotamiento de registros ===
Caso                               esperado:              obtenido:              resultado
[ 1] ranuras_derrame(12, 8)             esperado: 4            obtenido: 4            OK
[ 2] ranuras_derrame(10, 8)             esperado: 2            obtenido: 2            OK
[ 3] ranuras_derrame(3, 8)              esperado: 0            obtenido: 0            OK
[ 4] victima_desalojo({1,9,4}, 3)       esperado: 1            obtenido: 1            OK
[ 5] victima_desalojo({2,2,2}, 3)       esperado: 0            obtenido: 0            OK
[ 6] victima_desalojo(NULL, 0)          esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion33.md
```

### Salida del harness — versión IA (`ia_sesion33_c.c`)
```text
=== AUDITORIA SESION 33 - Manejo de pila ante agotamiento de registros ===
Caso                               esperado:              obtenido:              resultado
[ 1] ranuras_derrame(12, 8)             esperado: 4            obtenido: 4            OK
[ 2] ranuras_derrame(10, 8)             esperado: 2            obtenido: 2            OK
[ 3] ranuras_derrame(3, 8)              esperado: 0            obtenido: 0            OK
[ 4] victima_desalojo({1,9,4}, 3)       esperado: 1            obtenido: 1            OK
[ 5] victima_desalojo({2,2,2}, 3)       esperado: 0            obtenido: 0            OK
[ 6] victima_desalojo(NULL, 0)          esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion33.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
| Prueba | Esperado | Obtenido |
| :--- | :--- | :--- |
| `ranuras_derrame(8, 8)` (justo caben) | 0 | 0 |
| `ranuras_derrame(0, 8)` | 0 | 0 |
| `ranuras_derrame(9, 0)` (sin registros) | 9 | 9 |
| `ranuras_derrame(100, 16)` | 84 | 84 |
| `ranuras_derrame(-3, 8)` | 0 | 0 |
| `ranuras_derrame(5, -2)` | 0 | 0 |
| `victima_desalojo({5,3,9,9,1}, 5)` (empate en el máximo) | 2 | 2 |
| `victima_desalojo({7}, 1)` | 0 | 0 |
| `victima_desalojo({1,2,3,4}, 4)` (máximo al final) | 3 | 3 |
| `victima_desalojo({4,3,2,1}, 4)` (máximo al inicio) | 0 | 0 |
| `victima_desalojo({-5,-1,-3}, 3)` | 1 | 1 |
| `victima_desalojo(a, 0)` / `(a, -1)` | -1 | -1 |
| `victima_desalojo(NULL, 3)` | -1, sin tronar | -1 |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, la validación de `victima_desalojo` era solo `if (n <= 0) return -1;`. El harness prueba `victima_desalojo(NULL, 0)`, y como `n` es 0 entra a ese `if` y regresa -1, así que salía 6/6 **por casualidad**: nunca revisaba el NULL.
>
> El contrato dice "un arreglo vacío **o NULL** no tiene víctima". Probé `victima_desalojo(NULL, 3)`: la versión de la IA pasaba el `if`, hacía `proximos[0]` sobre un puntero NULL y el programa tronaba con `Segmentation fault`.
>
> Lo detecté porque en la Fase 1 revisé las dos condiciones por separado. Al leer el código de la IA vi que solo revisaba `n`, y lo confirmé corriendo esa prueba.
>
> Lo arreglé poniendo en el contrato "revisa NULL aunque n sea mayor que 0", con ese ejemplo. La segunda versión ya trae `proximos == NULL || n <= 0`.
>
> Conclusión: que un caso pase no quiere decir que se revisó lo que dice el nombre del caso. El harness pasa NULL **y** 0 juntos, así que no se sabe cuál de los dos atrapó el error.

---
**Firma digital:** ReyesDiego002
