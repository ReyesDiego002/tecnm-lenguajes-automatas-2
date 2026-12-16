# Avances del proyecto

**Equipo:** Alvarado Martinez Juan Pablo, Hernandez Naranjo Ricardo, Canul Llanes Leslie Tamara, Martinez Reyes Diego, Desiderio Lopez Pablo Uriel.
**Repositorio:** https://github.com/Juanp-Alvarado/tecnm-lenguajes-automatas-2.git  
**Tag actual:** v1.0-hito4

Completa una sección antes de cada clase de avance. Tres bullets y el commit.

---

## Avance 0 · Sesión 05 · Hito 0

1. **Qué compila hoy** (comando exacto):make (compilación de la estructura base del esqueleto del proyecto en WSL).
2. **Qué falla y por qué**:Aún no existe lógica de análisis léxico ni sintáctico; el programa principal solo inicializa directorios y archivos de cabecera vacíos.
3. **Qué sigue**:Diseñar las especificaciones del analizador léxico (lexer.c / lexer.h) y definir la estructura de control en compilar.c.
4. **Commit**:

---

## Avance 1 · Sesión 08

1. **Qué compila hoy** (comando exacto): `make && ./lenguajito programa.lj --tokens` lista los tokens con línea y columna, y `./lenguajito programa.lj --ast` imprime el árbol de un programa con el parser descendente recursivo (`parser.c`, `ast.c`).
2. **Qué falla y por qué**: el tipo de cada token sale con el nombre interno del lexer y no con `KW`/`ID`/`NUM`/`OP`/`DELIM` de la especificación, y no se imprime la línea `EOF`. Los caracteres inválidos se reportan en `stderr` sin el formato `archivo:línea:columna: error S01`. `--check` todavía no existe.
3. **Qué sigue**: ajustar `--tokens` al formato de la especificación, implementar `--check` con los diagnósticos en `stdout` y agregar las primeras pruebas propias (`tests/propias/`) para el Hito 1.
4. **Commit**: `28fdc09` — cuaderno de pruebas del analizador sintáctico (parser y AST en `da8846d`, `5f6439b`)

---

## Avance 2 · Sesión 15

1. **Qué compila hoy** (comando exacto): `make && ./lenguajito programa.lj --check` termina con 0 si no hay errores y con 1 si encuentra una variable no declarada o leída sin valor (`E01`); `--tokens` ya usa el formato de la especificación. `make test-hito1` pasa.
2. **Qué falla y por qué**: la tabla de símbolos es una sola lista, sin ámbitos: al cerrar un bloque sus variables siguen visibles, no se permite el shadowing y no se detecta la redeclaración en el mismo ámbito (`E02`). Tampoco existen `E04` ni `--run`.
3. **Qué sigue**: ámbitos anidados con entrada y salida de bloque (push/pop), error `E02`, pruebas propias de ámbitos y bloques, y un `--run` que interprete el AST para probar la semántica.
4. **Commit**: `ab91cfa` — Hito 1: `--tokens` con formato de la especificación, `--check` y semántica (`E01`)

---

## Avance 3 · Sesión 25

1. **Qué compila hoy** (comando exacto): `make && ./lenguajito tests/tac/01_folding.lj --tac` imprime `print 10` (el `2 * 3 + 4` ya llega plegado), y un `if (x < 3) { print(1); } else { print(0); }` genera `_t0 = x < 3`, `ifFalso _t0 goto L1`, `print 1`, `goto L2`, `L1:`, `print 0`, `L2:`. `make test-hito3` pasa 15/15.
2. **Qué falla y por qué**: `E04` solo detecta el literal `0`, así que `x / (2 - 2)` pasa la semántica y el TAC emite `_t0 = x / 0`. Con condición constante se emiten saltos inútiles (`ifFalso 1 goto L1`). Además, el shadowing se pierde en el TAC porque las variables conservan su nombre.
3. **Qué sigue**: hacer que `E04` revise el divisor ya plegado, quitar las ramas muertas cuando la condición es constante, agregar pruebas `.tac` propias (`if/else` anidado, `while` anidado) y preparar los dos programas de la demo del Hito 3.
4. **Commit**: `65cb1c7` — feat(tac): genera código de tres direcciones con plegado de constantes

---

## Avance 4 · Sesión 35

1. **Qué compila hoy** (comando exacto): `make && ./lenguajito programa.lj --tac` imprime el código de tres direcciones ya optimizado (plegado de constantes, ramas con condición constante y `while (0)` eliminados), y `--run` ejecuta el programa interpretando el AST. `make test-hito3` pasa 15/15 y las pruebas propias 20/20.
2. **Qué falla y por qué**: no existe `--asm` ni se genera un binario, y `make test` marca 19/20. `--run` usa el intérprete (`interprete.c`), y a partir del Hito 4 debe ejecutar el binario generado. Además, el TAC pierde el shadowing (las variables conservan su nombre), así que no sirve tal cual como entrada del backend.
3. **Qué sigue**: escribir `codegen.c` para generar ensamblador AT&T x86-64 (`.text`, `.globl main`, prólogo, cuerpo y epílogo, variables en la pila) desde el AST; escribir `enlace.c` para ensamblar con `as`, enlazar con `gcc` y ejecutar el binario; comprobar el ELF con `file`/`readelf`; preparar pruebas de ejecución y la demo final.
4. **Commit**: `a1da175` — Hito 3: completa documento de entrega (tag `v0.3-hito3` en `cac19bf`)
