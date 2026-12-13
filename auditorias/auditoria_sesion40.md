# Bitácora de Requerimientos y Auditoría IA — Sesión 40
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Hito 4: Demostración Final del Compilador End-to-End  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Diego Reyes Martínez  
**Matrícula:** 24531376  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Interpretar un mini lenguaje de asignaciones y `return` de principio a fin, con tabla de variables  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Este hito junta casi todo el semestre: leer tokens (análisis léxico), saber qué tipo de sentencia es (sintáctico), guardar y buscar variables en una tabla (como en las sesiones 11, 14 y 20) y evaluar la expresión (como en la sesión 10). Como los ayudantes ya venían hechos, mi parte fue el ciclo que va sentencia por sentencia.
>
> Lo primero en que me atoré fue cómo reconocer el `return`. Con `strncmp(p, "return", 6)` solito, una variable que se llamara `returnado` también entraba. Por eso además reviso que el carácter siguiente **no** sea letra ni número (`!es_alnum(p[6])`).
>
> Lo más importante fue la tabla de variables. Mi primera versión siempre agregaba la variable al final, y con `x = 1; x = 2; return x` me daba **1**, porque `buscar` encuentra la primera `x`. Lo arreglé buscando primero si ya existe: si sí, le cambio el valor, y si no, la agrego.
>
> También me fijé en el orden con `x = x + 1`: primero evalúo la expresión (con el valor viejo de `x`) y **después** guardo. Si guardara antes, saldría mal.
>
> Y como el arreglo es de 16, antes de agregar reviso `n < 16`. Si ya está lleno, ignoro la variable nueva en lugar de escribir fuera del arreglo.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Recorrido de sentencias por `;`; `return` como palabra completa que termina el programa; asignación que **actualiza** si la variable existe y agrega si no (máx. 16, sin desbordar); variables sin asignar = 0; sin return / vacío / NULL = 0 |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Hito 4 (cierre) de un laboratorio de compiladores en C (C11, GCC): un
intérprete de un mini lenguaje con asignaciones y return separados por ';'. La
práctica ya trae los ayudantes saltar, es_letra, es_alnum, leer_nombre, buscar,
leer_atomo y evaluar (expresión de máximo un operador + - *); inclúyelos igual en
el archivo. Se compila con gcc -std=c11 -Wall -Wextra -Werror, sin warnings. Solo
librerías estándar y sin main() porque el harness ya tiene uno.

ROL: Actúa como ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Respeta exactamente esto de api_sesion40.h:

typedef struct { char nombre[16]; long valor; } Variable;
long ejecutar_programa(const char *fuente);

Reglas:
- Recorre sentencias en orden separadas por ';' (aguanta espacios, saltos de
  línea y ';' vacíos).
- "return expr": evalúa y regresa; termina el programa. Debe ser la palabra
  COMPLETA ("returnado" es una variable).
- "nombre = expr": evalúa con los valores actuales; si la variable YA EXISTE,
  ACTUALIZA su valor (no agregues otra copia); si no, agrégala si hay lugar
  (máximo 16); si ya hay 16, ignórala sin escribir fuera del arreglo.
  "x = 1; x = 2; return x" = 2 y "x = 5; x = x + 1; return x" = 6.
- Variable no asignada = 0. Sin return, vacío o NULL -> 0.

Ejemplos: "x = 5; return x + 3" = 8, "x = 2; y = x * 3; return y - 1" = 5,
"a = 4; b = a * a; return b" = 16, "return 7" = 7, "return z" = 0.

OUTPUT: Solo el código de ia_sesion40_c.c con los ayudantes, y una línea con la
complejidad.
```

---

## 3. Código Devuelto por el Modelo
> (Se omiten aquí los ayudantes `saltar`, `es_letra`, `es_alnum`, `leer_nombre`, `buscar`, `leer_atomo` y `evaluar`, que son idénticos a los de la práctica.)

```c
#define MAX_VARS 16

// regresa el indice de la variable; la crea si no existe (o -1 si no hay lugar)
static int slot(Variable *vars, int *n, const char *nombre) {
    for (int i = 0; i < *n; i++)
        if (strcmp(vars[i].nombre, nombre) == 0) return i;   // reasignacion
    if (*n >= MAX_VARS) return -1;
    snprintf(vars[*n].nombre, sizeof vars[*n].nombre, "%s", nombre);
    vars[*n].valor = 0;
    return (*n)++;
}

long ejecutar_programa(const char *fuente) {
    if (!fuente) return 0;
    Variable vars[MAX_VARS];
    int n = 0;
    const char *p = fuente;

    while (*(p = saltar(p))) {
        if (*p == ';') { p++; continue; }

        char palabra[16];
        const char *tras = leer_nombre(p, palabra, sizeof palabra);

        if (strcmp(palabra, "return") == 0) {            // palabra completa
            const char *fin;
            return evaluar(tras, vars, n, &fin);
        }
        if (palabra[0] && *saltar(tras) == '=') {          // nombre = expr
            const char *fin;
            long v = evaluar(saltar(tras) + 1, vars, n, &fin);
            int i = slot(vars, &n, palabra);
            if (i >= 0) vars[i].valor = v;
            p = fin;
        } else {
            p = tras;
        }
        while (*p && *p != ';') p++;                       // a la siguiente sentencia
    }
    return 0;
}

// Complejidad: O(L * V), L = largo del fuente, V = variables (max 16)
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Asignación y return con suma, dos asignaciones encadenadas, variable usada dos veces en la misma expresión, return de constante, variable en cero y variable nunca asignada

### Salida del harness — versión Artesano (`artesano_sesion40_c.c`)
```text
=== AUDITORIA SESION 40 - Compilador Modular Funcional Completo ===
Caso                               esperado:              obtenido:              resultado
[ 1] x = 5; return x + 3                esperado: 8            obtenido: 8            OK
[ 2] x = 2; y = x * 3; return y - 1     esperado: 5            obtenido: 5            OK
[ 3] a = 4; b = a * a; return b         esperado: 16           obtenido: 16           OK
[ 4] return 7                           esperado: 7            obtenido: 7            OK
[ 5] x = 0; return x                    esperado: 0            obtenido: 0            OK
[ 6] return z                           esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion40.md
```

### Salida del harness — versión IA (`ia_sesion40_c.c`)
```text
=== AUDITORIA SESION 40 - Compilador Modular Funcional Completo ===
Caso                               esperado:              obtenido:              resultado
[ 1] x = 5; return x + 3                esperado: 8            obtenido: 8            OK
[ 2] x = 2; y = x * 3; return y - 1     esperado: 5            obtenido: 5            OK
[ 3] a = 4; b = a * a; return b         esperado: 16           obtenido: 16           OK
[ 4] return 7                           esperado: 7            obtenido: 7            OK
[ 5] x = 0; return x                    esperado: 0            obtenido: 0            OK
[ 6] return z                           esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion40.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Pruebas extra que hice yo
| Programa | Esperado | Obtenido |
| :--- | :--- | :--- |
| `x = 1; x = 2; return x` (reasignación) | 2 | 2 |
| `x = 5; x = x + 1; return x` | 6 | 6 |
| `i = 0; i = i + 1; i = i + 1; i = i + 1; return i` | 3 | 3 |
| `returnado = 4; return returnado` | 4 | 4 |
| `x = 3; return x; x = 99` (lo de después del return no corre) | 3 | 3 |
| `x = 3; y = 4` (sin return) | 0 | 0 |
| `""` (vacío) | 0 | 0 |
| `"  ;; ; "` (solo `;`) | 0 | 0 |
| `return -5` | -5 | -5 |
| `x = -2; return x * x` | 4 | 4 |
| 17 variables `a`…`q`, `return q` (la 17 no cabe) | 0 | 0 |
| 17 variables `a`…`q`, `return p` (la 16 sí cabe) | 16 | 16 |
| `x = 4;\n y = x - 10;\n return y` (con saltos de línea) | -6 | -6 |
| `valor_1 = 6; return valor_1 * 2` | 12 | 12 |
| NULL | 0 | 0 |

Compilado con `-fsanitize=address,undefined`, sin errores.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En la primera versión de la IA, cada asignación hacía `strcpy(vars[n].nombre, nombre); vars[n].valor = v; n++;`, o sea que **siempre agregaba** una variable nueva al final, aunque ya existiera. En el harness ninguna variable se asigna dos veces (`x`, `y`, `a`, `b` aparecen una sola vez del lado izquierdo), así que salía 6/6.
>
> Pero con `x = 1; x = 2; return x` la IA regresaba **1**, porque `buscar` recorre la tabla desde el principio y encuentra la primera `x`. Y `x = 5; x = x + 1; return x` daba 5 en vez de 6. Cualquier contador o ciclo (`i = i + 1`) salía mal. Además, como nunca revisaba si la tabla estaba llena, un programa con 17 asignaciones escribía fuera de `vars[16]`: `-fsanitize=address` marcó `stack-buffer-overflow`.
>
> Lo detecté porque a mí me pasó lo mismo en la Fase 1. Probé la reasignación y las 17 variables en las dos versiones.
>
> Lo arreglé poniendo en el contrato que si la variable **ya existe** se actualiza su valor, con los ejemplos `x = 1; x = 2` y `x = x + 1`, y que con 16 variables se ignore la nueva sin salirse del arreglo. La segunda versión tiene la función `slot()`, que busca primero y solo agrega si no existe y hay lugar.
>
> Conclusión del semestre: casi todos los errores que encontré en estas 40 sesiones fueron cosas que el harness no probaba, como reasignaciones, límites de arreglos, NULL u operadores raros. Tener el harness en verde es lo mínimo. La auditoría de verdad es pensar qué casos faltan y probarlos uno mismo.

---
**Firma digital:** ReyesDiego002
