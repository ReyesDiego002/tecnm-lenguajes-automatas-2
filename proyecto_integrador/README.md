# Proyecto Integrador · Lenguajito

Compilador de **Lenguajito** (variables `int`, `if/else`, `while` y `print`) escrito en
C11. Lee un programa `.lj`, lo analiza, genera código de tres direcciones optimizado,
lo traduce a ensamblador x86-64 (AT&T), lo enlaza con `as` y `gcc` y ejecuta el
binario ELF resultante.

**Equipo:** Juan Pablo Alvarado Martinez, Leslie Tamara Canul Llanes, Pablo Uriel
Desiderio Lopez, Diego Reyes Martinez y Ricardo Hernandez Naranjo.
**Repositorio del equipo:** https://github.com/Juanp-Alvarado/tecnm-lenguajes-automatas-2
**Versión entregada:** tag `v1.0-hito4` (Hito 4, sesión 40)

- Guía del proyecto: [`docs/guia-proyecto.md`](docs/guia-proyecto.md)
- Reglas y rúbrica: [`../PROYECTO.md`](../PROYECTO.md)
- Lenguaje, AST, diagnósticos y TAC: [`docs/gramatica.md`](docs/gramatica.md)
- Avances: [`docs/avances.md`](docs/avances.md)
- Entregas: [Hito 1](docs/entrega_hito1.md) · [Hito 2](docs/entrega_hito2.md) ·
  [Hito 3](docs/entrega_hito3.md) · [Hito 4](docs/entrega_hito4.md)
- Demo final: [`docs/demo_hito4/`](docs/demo_hito4/README.md)

---

## Cómo compilar y probar

Requisitos: Linux x86-64 (o WSL), `gcc`, `as` (binutils), `make` y `python3`.

```bash
cd proyecto_integrador
make clean && make                      # construye ./lenguajito (-std=c11 -Wall -Wextra -Werror -O2)
make test                               # pruebas del curso      -> todos: 20/20 pruebas superadas
make test-hito4                         # pruebas del Hito 4      -> Hito 4: 16/16 pruebas superadas
python3 tests/propias/run_propias.py    # pruebas propias         -> Pruebas propias: 26/26 superadas
sh docs/demo_hito4/demo.sh              # demo final de 5 minutos
```

## Modos de la línea de comandos

```bash
./lenguajito programa.lj --tokens   # un token por línea: LINEA:COLUMNA TIPO lexema
./lenguajito programa.lj --ast      # AST en una línea, formato de docs/gramatica.md
./lenguajito programa.lj --check    # solo análisis: sale con 0 si no hay errores, 1 si hay
./lenguajito programa.lj --tac      # código de tres direcciones ya optimizado
./lenguajito programa.lj --asm      # ensamblador x86-64 en sintaxis AT&T
./lenguajito programa.lj --run      # genera .s, ensambla (as), enlaza (gcc -no-pie) y ejecuta el binario
```

Sin modo se asume `--check`. Los diagnósticos van a `stdout` con el formato
`archivo:línea:columna: error EXX: mensaje`.

---

## Qué funciona

| Etapa | Archivos | Qué hace | Cómo verlo |
| :--- | :--- | :--- | :--- |
| Léxico | `lexer.c/.h` | Tokens `KW`, `ID`, `NUM`, `OP`, `DELIM` y `EOF` con línea y columna; comentarios `//`; carácter inválido → `S01` | `./lenguajito tests/validos/01_suma.lj --tokens` |
| Sintaxis | `parser.c/.h`, `ast.c/.h` | Parser descendente recursivo escrito a mano (LL(1)), precedencia y asociatividad a la izquierda, AST | `./lenguajito tests/validos/08_anidado.lj --ast` |
| Semántica | `semantica.c/.h` | Ámbitos anidados con shadowing; `E01` (no declarada o leída sin valor), `E02` (redeclaración en el mismo ámbito), `E04` (división entre cero constante, también `x / (2 - 2)`); reporta todos los errores en una pasada | `./lenguajito docs/demo_hito4/02_errores.lj --check` |
| Código intermedio | `tac.c/.h` | TAC con temporales `_t0…` y etiquetas `L1…`; plegado de constantes, ramas con condición constante y `while (0)` eliminados, sin temporales sin uso | `./lenguajito docs/demo_hito3/01_plegado.lj --tac` |
| Backend | `codegen.c/.h` | Ensamblador AT&T desde el AST: `.text`, `.globl main`, prólogo, variables en la pila (una posición por declaración, así funciona el shadowing), saltos directos `cmpl` + `jcc`, `printf` para `print`, epílogo; con el mismo plegado y eliminación de código muerto | `./lenguajito docs/demo_hito4/03_optimizacion.lj --asm` |
| Enlace y ejecución | `enlace.c/.h` | `as` + `gcc -no-pie` → ELF ejecutable (`Type: EXEC`) y lo ejecuta; ya no usa el intérprete | `./lenguajito docs/demo_hito4/01_anidado.lj --run` |
| Punto de entrada | `main.c`, `compilador.c/.h` | Lee el archivo, elige el modo y devuelve `0` (bien), `1` (errores de compilación) o `2` (uso incorrecto) | `./lenguajito`, sin argumentos |

Ejemplo completo:

```bash
./lenguajito docs/demo_hito4/01_anidado.lj --run      # imprime 1, 4, 9 y 22
./lenguajito docs/demo_hito4/01_anidado.lj --asm > programa.s
as -o programa.o programa.s && gcc -no-pie -o programa programa.o
file programa        # ELF 64-bit LSB executable, x86-64
readelf -h programa  # Type: EXEC (Executable file)
./programa
```

## Qué no funciona (y por qué)

- **División entre cero en tiempo de ejecución.** La especificación no la exige: `E04`
  solo cubre divisores constantes. Si un divisor vale 0 al ejecutar (`x / y` con
  `y = 0`), `idivl` termina el programa con `SIGFPE`. Lo mismo pasa con
  `-2147483648 / -1` cuando no es constante.
- **El plegado está duplicado** en `tac.c` y `codegen.c`. El backend genera desde el
  AST y no desde el TAC, porque el TAC conserva los nombres de las variables y pierde
  el shadowing. Una mejora posible es renombrar las variables sombreadas en el TAC y
  generar el ensamblador desde ahí.
- **`--run` solo funciona en Linux x86-64** y necesita `as` y `gcc` en el `PATH`.
- **`interprete.c`** sigue en el repositorio (era el `--run` de los hitos 2 y 3), pero
  ya no se usa desde la línea de comandos.

---

## Pruebas

| Carpeta | Qué contiene | Cómo se corre |
| :--- | :--- | :--- |
| `tests/validos/` | 9 programas válidos con su salida esperada (`.out`) | `make test` |
| `tests/invalidos/` | 5 programas con errores y su `LINEA CODIGO` esperado (`.err`) | `make test` |
| `tests/hito1/`, `tests/tac/` | Casos del curso para el AST (Hito 1) y para el TAC (Hito 3) | `make test` (o `make test-hito1`, `make test-hito3`) |
| `tests/propias/` | 22 casos propios (`.out`, `.ast`, `.err`, `.tac` y `.asm`): precedencia, ámbitos, shadowing, `E04`, TAC, condiciones constantes, aritmética con negativos e `INT_MIN`, anidamiento profundo y optimizaciones en el ensamblador | `python3 tests/propias/run_propias.py` |

Las pruebas del curso (`tests/validos`, `tests/invalidos`, `tests/tac`, `tests/hito1`)
no se modificaron. El detalle de cada caso propio está en
[`tests/propias/README.md`](tests/propias/README.md).

---

## Reparto de trabajo

El detalle por hito, con los commits, está en la sección 4 de cada `docs/entrega_hitoN.md`.

| Integrante | Archivos y responsabilidades | Commits principales |
| :--- | :--- | :--- |
| Juan Pablo Alvarado Martinez (`Juanp-Alvarado`) | Hito 1: lexer (`lexer.c`) y `compilador.c` para `--tokens`. Hito 3: verificación de etiquetas y saltos de `if`/`while` en el TAC. Hito 4: backend (`codegen.c`) y enlace (`enlace.c`), `--asm` y `--run`. Integración de cambios y documentos de entrega | `6b1e2c6`, `9cc52be`, `324c0df`, `8c30b1d`, `0bfc0bc`, `eaf09b7` |
| Leslie Tamara Canul Llanes (`LeslieTamara14`) | Hito 1: parser y AST (`parser.c/.h`, `ast.c/.h`), ajustes al lexer y cuaderno de pruebas del parser. Hitos 3 y 4: explicación de los programas de la demo | `61cf2ea`, `da8846d`, `28a838e`, `5f6439b`, `a278ed0`, `28fdc09` |
| Pablo Uriel Desiderio Lopez (`pablouriellopez68-sketch`) | Hito 1: modo `--check` y runner de pruebas propias. Hito 2: pruebas de ámbitos y bloques, `--run` con intérprete (`interprete.c`) y `E04`. Hito 3: código intermedio (`tac.c`), plegado y código muerto, pruebas `.tac` y demo. Hito 4: pruebas propias 18–22, soporte `.asm` en el runner y demo final | `da1c23e`, `fca69e6`, `5b44040`, `ecfa83c`, `65cb1c7`, `cac19bf`, `4eb4692` |
| Diego Reyes Martinez (`ReyesDiego963`) | Hito 1: `--tokens` con el formato de la especificación, `--check` y semántica (`semantica.c`, `E01`). Hito 2: ámbitos anidados y `E02`. Hitos 3 y 4: verificación de `E04` y de que los diagnósticos detengan la compilación | `ab91cfa`, `b9e398e` |
| Ricardo Hernandez Naranjo (`henari2806-ai`) | Auditorías, avances (`docs/avances.md`) y cierre de las entregas | `a31c74a` (plantilla de entrega) |

En la demo, cualquier integrante puede explicar cualquier archivo.
