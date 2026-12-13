# Bitácora de Requerimientos y Auditoría IA — Sesión 38
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Enlace (Linking) y Creación de Binarios Ejecutables ELF  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Predecir el `$?` que ve el shell y contar los símbolos que el enlazador todavía tiene que resolver  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> `codigo_salida` era solo `& 0xFF`, pero me quedó la duda con los negativos: ¿`-1 & 0xFF` da 255 en C? Sí da, pero para no depender de cómo guarda la máquina los negativos, lo convertí primero a `unsigned`. Así siempre son los 8 bits de abajo. Lo comprobé con programas reales: `return 256` da `$? = 0` y `return -1` da `$? = 255`.
>
> En `simbolos_sin_resolver` no pude usar `strtok` porque la tabla es `const char *` y `strtok` modifica la cadena. Entonces lo hice a mano con dos punteros: me salto los espacios, marco donde empieza el token (`ini`), avanzo hasta el siguiente espacio o el final, y con eso saco el largo.
>
> Para saber si termina en `:U` reviso los dos últimos caracteres del token: `ini[largo-2] == ':'` y `ini[largo-1] == 'U'`. Primero reviso `largo >= 2` para no leer antes del inicio.
>
> Los espacios dobles o al inicio no truenan porque el primer `while` se los come todos antes de buscar el token.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | `$? = retorno & 0xFF` (vía `unsigned`); contar tokens separados por espacios que **terminan** en `:U`; vacío/NULL → 0 |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Laboratorio de compiladores en C (C11, GCC) sobre enlace y binarios ELF.
En nm, los símbolos indefinidos salen con U; el shell ve en $? solo 8 bits del
return de main. Se compila con gcc -std=c11 -Wall -Wextra -Werror, sin warnings.
Solo librerías estándar y sin main() porque el harness ya tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Respeta exactamente estas firmas de api_sesion38.h:

int codigo_salida(int retorno_main);
int simbolos_sin_resolver(const char *tabla);

Reglas:
- codigo_salida: retorno & 0xFF (convierte a unsigned primero).
  256 -> 0, -1 -> 255, 300 -> 44.
- simbolos_sin_resolver: tokens separados por espacios; cuenta los que
  TERMINAN EXACTAMENTE en ":U". NO busques ":U" en cualquier parte:
  "a:U:T" no cuenta, "foo:UT" no cuenta, "printf:u" no cuenta.
  Aguanta espacios de más. Cadena vacía o NULL -> 0.

Ejemplos: "printf:U malloc:U main:T" -> 2, "" -> 0, "main:T" -> 0.

OUTPUT: Solo el código de ia_sesion38_c.c, corto, y una línea con la complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
#include "api_sesion38.h"
#include <stddef.h>

int codigo_salida(int retorno_main) {
    return (int)((unsigned)retorno_main & 0xFFu);   // el kernel guarda solo 8 bits
}

int simbolos_sin_resolver(const char *tabla) {
    if (!tabla) return 0;
    int n = 0;
    size_t len = 0;                    // largo del token actual
    for (const char *p = tabla; ; p++) {
        if (*p == ' ' || *p == '\0') {
            // fin de token: revisar si termina exactamente en ":U"
            if (len >= 2 && p[-2] == ':' && p[-1] == 'U') n++;
            len = 0;
            if (*p == '\0') break;
        } else {
            len++;
        }
    }
    return n;
}

// Complejidad: codigo_salida O(1); simbolos_sin_resolver O(L), L = largo de la tabla
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Código de salida normal, mayor que 255 y negativo; tabla con dos indefinidos, tabla vacía y tabla solo con definidos

### Salida del harness — versión Artesano (`artesano_sesion38_c.c`)
```text
=== AUDITORIA SESION 38 - Llamada a ensamblador as y enlazador gcc ===
Caso                               esperado:              obtenido:              resultado
[ 1] codigo_salida(42)                  esperado: 42           obtenido: 42           OK
[ 2] codigo_salida(256)                 esperado: 0            obtenido: 0            OK
[ 3] codigo_salida(-1)                  esperado: 255          obtenido: 255          OK
[ 4] simbolos_sin_resolver("printf:U malloc:U main:T") esperado: 2            obtenido: 2            OK
[ 5] simbolos_sin_resolver("")          esperado: 0            obtenido: 0            OK
[ 6] simbolos_sin_resolver("main:T")    esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion38.md
```

### Salida del harness — versión IA (`ia_sesion38_c.c`)
```text
=== AUDITORIA SESION 38 - Llamada a ensamblador as y enlazador gcc ===
Caso                               esperado:              obtenido:              resultado
[ 1] codigo_salida(42)                  esperado: 42           obtenido: 42           OK
[ 2] codigo_salida(256)                 esperado: 0            obtenido: 0            OK
[ 3] codigo_salida(-1)                  esperado: 255          obtenido: 255          OK
[ 4] simbolos_sin_resolver("printf:U malloc:U main:T") esperado: 2            obtenido: 2            OK
[ 5] simbolos_sin_resolver("")          esperado: 0            obtenido: 0            OK
[ 6] simbolos_sin_resolver("main:T")    esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion38.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
**Contra Linux de verdad.** Compilé programas con distintos `return` y revisé `$?`:

| `return` en `main` | `$?` real | `codigo_salida()` |
| :-: | :-: | :-: |
| 42 | 42 | 42 |
| 256 | 0 | 0 |
| -1 | 255 | 255 |
| 300 | 44 | 44 |

Compilé un `usa.c` que llama a `malloc` y `printf` con `gcc -c`. `nm usa.o` dio:
```text
0000000000000000 T main
                 U malloc
                 U printf
```
Armé la tabla `"main:T malloc:U printf:U"` y `simbolos_sin_resolver` dio **2**, igual que `nm`.

**Otras pruebas:**
| Prueba | Esperado | Obtenido |
| :--- | :--- | :--- |
| `codigo_salida(-2)` | 254 | 254 |
| `codigo_salida(1000)` | 232 | 232 |
| `codigo_salida(-256)` | 0 | 0 |
| `"  printf:U   malloc:U  "` (espacios de más) | 2 | 2 |
| `"a:U:T"` (termina en `:T`) | 0 | 0 |
| `"aux:Uaux:T"` | 0 | 0 |
| `"foo:UT"` | 0 | 0 |
| `"printf:u"` (minúscula) | 0 | 0 |
| `"free:U puts:U exit:U main:T"` | 3 | 3 |
| `"U"` (sin dos puntos) | 0 | 0 |
| `"   "` (solo espacios) | 0 | 0 |
| NULL | 0 | 0 |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, `simbolos_sin_resolver` contaba con `strstr`: buscaba `":U"` en toda la cadena, sumaba uno y seguía buscando después de ese punto. Con la tabla del harness (`"printf:U malloc:U main:T"`) da 2, que es correcto, y salía 6/6.
>
> Pero el contrato dice "cada símbolo **termina** en :U o :T". Con `strstr`, el token `"a:U:T"` (que termina en `:T`, o sea definido) contaba como indefinido, y lo mismo `"foo:UT"` y `"aux:Uaux:T"`. Así el compilador diría "te faltan símbolos por resolver" cuando en realidad están todos definidos.
>
> Lo detecté porque en la Fase 1 revisé el **final** de cada token. Probé esos tres casos en las dos versiones y la de la IA me daba 1 en cada uno, cuando debía ser 0.
>
> Lo arreglé poniendo en el contrato "TERMINAN EXACTAMENTE en :U" y "no busques :U en cualquier parte", con esos ejemplos. La segunda versión separa los tokens por espacio y revisa los dos últimos caracteres de cada uno.
>
> Conclusión: "contiene" no es lo mismo que "termina en". El harness solo usa tokens limpios, donde las dos cosas dan igual.

---
**Firma digital:** ReyesDiego002
