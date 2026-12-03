# Bitácora de Requerimientos y Auditoría IA — Sesión 29
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Optimización: Eliminación de Código Muerto (Dead Code Elimination)  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Quitar las instrucciones inalcanzables después de GOTO o RETURN y compactar la lista  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Lo que más me costó fue cómo "borrar" de un arreglo en C, porque no se puede quitar un elemento así nada más. Al final usé dos índices: `i` para leer y `quedan` para escribir. Cuando una línea sirve, la copio a `lineas[quedan]` con `memcpy` y subo `quedan`. Las que no sirven simplemente no las copio. Como `quedan` siempre va igual o atrás de `i`, nunca piso algo que todavía no leí.
>
> También usé una bandera `muerto`. Se prende después de un `GOTO` o `RETURN` y se apaga cuando encuentro una etiqueta, porque a una etiqueta se puede llegar saltando.
>
> El orden dentro del `for` importa: primero reviso si es etiqueta (para revivir), luego si estoy muerto (para saltarla), luego la copio y **al final** reviso si es GOTO/RETURN. Así el GOTO se queda y lo que sigue se borra.
>
> Me di cuenta de algo con el GOTO: si busco "GOTO" en toda la línea, un `IFFALSE a < b GOTO L1` también lo tiene, y eso NO es un salto seguro. Por eso solo cuento las líneas que **empiezan** con `"GOTO "`.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Solo GOTO incondicional y RETURN inician zona muerta, una etiqueta la termina, compactación en el mismo arreglo conservando el orden |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Laboratorio de compiladores en C (C11, GCC) sobre eliminación de código
muerto en TAC. Se compila con gcc -std=c11 -Wall -Wextra -Werror, sin warnings.
Solo librerías estándar y sin main() porque el harness ya tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Respeta exactamente esta firma de api_sesion29.h:

int eliminar_muerto(char lineas[][64], int n);

Reglas:
- Solo saltos INCONDICIONALES matan el código de abajo: líneas que EMPIEZAN
  con "GOTO " o que son "RETURN" / empiezan con "RETURN ".
- "IFFALSE a < b GOTO L1" o "IFTRUE x GOTO L2" NO matan nada (son
  condicionales). No busques "GOTO" en cualquier parte de la línea.
- El GOTO/RETURN se conserva; se borra lo que sigue hasta la próxima etiqueta
  (línea que termina en ':'), que siempre se conserva.
- Compacta en el mismo arreglo sin cambiar el orden y regresa cuántas quedan.
- lineas NULL o n <= 0 regresa 0.

Ejemplo: "_t0 = 1","GOTO L1","_t1 = 2","L1:","_t2 = 3" -> quedan 4 y
lineas[2] = "L1:".

OUTPUT: Solo el código de ia_sesion29_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion29.h"
#include <string.h>

static int etiqueta(const char *s) {
    size_t k = strlen(s);
    return k > 1 && s[k - 1] == ':';
}

// salto INCONDICIONAL: la linea EMPIEZA con GOTO, o es RETURN
static int incondicional(const char *s) {
    return strncmp(s, "GOTO ", 5) == 0 ||
           strcmp(s, "RETURN") == 0 || strncmp(s, "RETURN ", 7) == 0;
}

int eliminar_muerto(char lineas[][64], int n) {
    if (!lineas || n <= 0) return 0;
    int w = 0, vivo = 1;
    for (int r = 0; r < n; r++) {
        if (etiqueta(lineas[r])) vivo = 1;
        if (!vivo) continue;
        if (w != r) memcpy(lineas[w], lineas[r], 64);
        if (incondicional(lineas[w])) vivo = 0;
        w++;
    }
    return w;
}

// Complejidad: O(n) en tiempo, O(1) en memoria extra (compacta en el mismo arreglo)
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Código muerto tras GOTO y tras RETURN (tamaño y etiqueta viva), lista sin código muerto y lista vacía

### Salida del harness
```text
=== AUDITORIA SESION 29 - Eliminacion de codigo inalcanzable ===
Caso                               esperado:              obtenido:              resultado
[ 1] tras GOTO: nuevo tamano            esperado: 4            obtenido: 4            OK
[ 2] tras GOTO: etiqueta viva           esperado: L1:          obtenido: L1:          OK
[ 3] tras RETURN: nuevo tamano          esperado: 4            obtenido: 4            OK
[ 4] tras RETURN: etiqueta viva         esperado: L5:          obtenido: L5:          OK
[ 5] sin codigo muerto                  esperado: 3            obtenido: 3            OK
[ 6] lista vacia                        esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion29.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
| Lista de entrada | Esperado | Obtenido |
| :--- | :--- | :--- |
| `IFFALSE a < b GOTO L1`, `_t0 = 1`, `L1:`, `_t1 = 2` | quedan las 4 (es condicional) | 4 |
| `while` completo: `L0:`, `IFTRUE x GOTO L2`, `x = x - 1`, `GOTO L0`, `y = 9`, `L2:` | se borra solo `y = 9` | quedan 5, sin `y = 9` |
| `RETURN _t0`, `_t1 = 2`, `_t2 = 3` (sin etiqueta) | queda solo `RETURN _t0` | 1 |
| `GOTO L1`, `GOTO L2`, `L1:`, `GOTO L3`, `z = 1`, `L3:` | se borran `GOTO L2` y `z = 1` | quedan 4 |
| `x = 1`, `GOTOX = 2`, `RETURNED = 3` | nada se borra | 3 |
| `lineas` NULL | 0 | 0 |
| `n` negativo | 0 | 0 |

Compilado con `-fsanitize=address`, sin errores de memoria.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, para saber si una línea era salto usaba `strstr(lineas[r], "GOTO") != NULL`, o sea que buscaba "GOTO" en **cualquier parte** de la línea. En el harness solo hay `GOTO L1` y `RETURN`, así que salía 6/6.
>
> Pero en las sesiones 24 y 25 generamos saltos condicionales como `IFFALSE a < b GOTO L1`, que también tienen la palabra GOTO. Con la versión de la IA, después de un `IFFALSE` se borraba el cuerpo del `if` o del `while`, que es justo el código que **sí** se ejecuta cuando la condición se cumple. O sea, la "optimización" borraba código vivo y cambiaba el programa.
>
> Lo detecté porque en la Fase 1 ya había pensado en eso. Probé la lista `IFFALSE a < b GOTO L1`, `_t0 = 1`, `L1:`, `_t1 = 2`, y la versión de la IA me borró `_t0 = 1` (quedaban 3 en vez de 4).
>
> Lo arreglé poniendo en el contrato que solo cuentan las líneas que **empiezan** con `"GOTO "`, con el ejemplo del IFFALSE. La segunda versión usa `strncmp(s, "GOTO ", 5)`. También revisé que `GOTOX = 2` no se confundiera, y no se confunde.
>
> Conclusión: en optimización es peor borrar de más que de menos. Si borras de menos el programa solo queda más largo, pero si borras de más hace otra cosa.

---
**Firma digital:** ReyesDiego002
