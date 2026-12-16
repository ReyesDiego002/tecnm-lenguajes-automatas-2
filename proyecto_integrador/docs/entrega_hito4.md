# Entrega · Hito 4

**Equipo:**

- Juan Pablo Alvarado Martinez
- Diego Reyes Martinez
- Lesli Tamara Canul Llanes
- Pablo Uriel Desiderio Lopez
- Ricardo Hernandez Naranjo

**Repositorio:** https://github.com/Juanp-Alvarado/tecnm-lenguajes-automatas-2
**Tag:** `v1.0-hito4`
**Fecha:** 15/12/2026

---

## 1. Qué funciona

Hito 4: backend x86-64, enlace y binario ELF.

```bash
cd proyecto_integrador
make clean && make
make test
./lenguajito docs/demo_hito4/01_anidado.lj --asm
./lenguajito docs/demo_hito4/01_anidado.lj --run
sh docs/demo_hito4/demo.sh
```

- `make` compila sin warnings con `-std=c11 -Wall -Wextra -Werror -O2`. Se probó además
  con `-fsanitize=address,undefined` sobre todos los programas de `tests/`,
  `tests/propias/` y `docs/demo_hito4/` (modos `--asm`, `--tac` y `--check`): sin errores.
- `--asm` (`codegen.c`) genera ensamblador **AT&T** con `.text`, `.globl main`,
  prólogo (`pushq %rbp` / `movq %rsp, %rbp`), cuerpo y epílogo (`ret`). Para
  `print(1 + 2 * 3);`:

```asm
    .text
    .globl main
    .type main, @function
main:
    pushq %rbp
    movq %rsp, %rbp
    # print
    movl $7, %esi
    leaq .Lformato(%rip), %rdi
    xorl %eax, %eax
    call printf@PLT
    movl $0, %eax
    movq %rbp, %rsp
    popq %rbp
    ret
    .size main, .-main

    .section .rodata
.Lformato:
    .string "%d\n"
    .section .note.GNU-stack,"",@progbits
```

- `--run` (`enlace.c`) ejecuta el **binario generado**, no un intérprete: escribe el
  `.s` en un directorio temporal, lo ensambla con `as`, lo enlaza con `gcc`, ejecuta el
  resultado y borra los temporales. `compilador.c` ya no llama a `interprete_ejecutar`.
  Si faltan `as` o `gcc`, avisa y termina con código 1.
- El binario es un ELF ejecutable de x86-64:

```text
$ file /tmp/anidado
/tmp/anidado: ELF 64-bit LSB executable, x86-64, version 1 (SYSV), dynamically linked, ...
$ readelf -h /tmp/anidado | grep -E "Class|Type|Machine"
  Class:                             ELF64
  Type:                              EXEC (Executable file)
  Machine:                           Advanced Micro Devices X86-64
```

- **Decisión de diseño: el backend lee el AST, no el TAC.** El TAC conserva el nombre
  de las variables (así lo pide `gramatica.md` §8) y por eso pierde el shadowing:
  `int x = 1; { int x = 2; print(x); } print(x);` saldría `2` y `2`. Esto quedó
  pendiente en el Hito 3. `codegen.c` lleva su propia tabla de ámbitos y da a cada
  declaración una posición distinta en el marco de pila, así que el shadowing funciona
  (incluido `int x = x + 1;` dentro de un bloque, donde la `x` de la derecha es la externa).
- **Optimizaciones visibles en el ensamblador** (`docs/demo_hito4/03_optimizacion.lj`):
  - plegado de constantes: `2 * 3 + 4` se emite como `movl $10, ...`, sin `imull`;
  - ramas muertas: `if (1)` emite solo la rama que corre, y `while (0)` no emite nada;
  - saltos directos desde la comparación (`cmpl` + `jge`), sin materializar 0/1 con `setl`
    cuando la comparación es la condición de un `if`/`while`.
- Los 9 programas de `tests/validos/` producen su salida con el binario generado.

## 2. Qué no funciona (y por qué)

- [ ] **La división entre cero en tiempo de ejecución no se maneja.** La especificación
  no lo exige: `E04` solo cubre divisores constantes. Un divisor que valga 0 al ejecutar
  (por ejemplo `x / y` con `y = 0`) hace que `idivl` termine el programa con `SIGFPE`.
  Lo mismo ocurre con `-2147483648 / -1` si no es constante.
- [ ] **El plegado está duplicado** en `tac.c` y `codegen.c`: el backend no consume el TAC
  optimizado porque este pierde el shadowing. Una mejora posible es que el TAC renombre
  las variables sombreadas y que el backend lea TAC.
- [ ] `--run` necesita `as` y `gcc` en el `PATH` y solo funciona en Linux x86-64. Se probó
  en Linux x86-64; el equipo trabaja en WSL (ver `docs/avances.md`) y conviene correr
  `make test` ahí antes de crear el tag.
- [ ] `interprete.c` sigue en el repositorio, pero ya no se usa desde la línea de comandos.
- [x] `docs/avances.md` tiene llenados los avances de las sesiones 08, 15 y 35.

## 3. Pruebas

Salida de `make test` (todas las doradas):

```text
python3 tests/run.py

todos: 20/20 pruebas superadas
```

Salida de `make test-hito4`:

```text
python3 tests/run.py --hito4

Hito 4: 16/16 pruebas superadas
```

Pruebas propias: `python3 tests/propias/run_propias.py` → **26/26** (la carpeta
`tests/` del curso no se modificó). Los casos con `.out` ahora ejecutan el binario
generado. El runner acepta archivos `.asm`: cada línea es un fragmento que debe aparecer
en el ensamblador, y si empieza con `!` no debe aparecer.

| Archivo | Qué cubre |
| :--- | :--- |
| `18_condiciones_constantes` | `if (1)`, `if (0)`, `if (2 - 2)`, `while (0)`, condición que es solo una variable |
| `19_aritmetica` | división entera con negativos, expresiones anidadas a la derecha, comparaciones como valor, `INT_MIN` |
| `20_anidado_profundo` | tres `while` anidados con `if/else` y tres niveles de shadowing |
| `21_declaracion_sin_init` | `int y;` seguido de asignación, también dentro de un `if/else` y de un bloque |
| `22_asm_optimizaciones` | `.out` y `.asm`: se ve el plegado (`movl $10`), el salto directo (`jge`) y que no queda `imull`, `setl`, `jmp` ni código del `while (0)` |

Comprobación adicional (no está en el repositorio): se generaron 707 programas
aleatorios válidos (declaraciones, shadowing, `if/else`, `while` anidados, aritmética) y
se compararon la salida del binario generado y la del intérprete del Hito 3: sin
diferencias.

## 4. Reparto de trabajo

Responsabilidades del Hito 4 asignadas por el equipo. La columna de commits
muestra solo los commits que existen en el repositorio.

| Integrante | Responsabilidad en el Hito 4 | Commits |
| :--- | :--- | :--- |
| Juan Pablo Alvarado Martinez (`Juanp-Alvarado`) | Backend: `codegen.c` (ensamblador AT&T con prólogo, cuerpo y epílogo) y `enlace.c` (`as` + `gcc -no-pie` + ejecución del binario); cambios en `compilador.c` para `--asm` y `--run`; documento de entrega | `0bfc0bc`, `eaf09b7` |
| Diego Reyes Martinez (`ReyesDiego963`) | Confirmar que los diagnósticos (`E01`, `E02`, `E04`) detengan la compilación antes de `codegen_generar`, y que se reporten todos en una sola pasada (programa `02_errores.lj` de la demo) | |
| Pablo Uriel Desiderio Lopez (`pablouriellopez68-sketch`) | Pruebas propias 18–22, soporte de archivos `.asm` en `run_propias.py`, carpeta `docs/demo_hito4/` (programas, `demo.sh` y guion) y tag `v1.0-hito4` | `4eb4692` |
| Leslie Tamara Canul Llanes (`LeslieTamara14`) | Explicación de los programas `01_anidado.lj` y `03_optimizacion.lj` en la demo: lectura del `--asm` (pila, saltos y plegado) | |
| Ricardo Hernandez Naranjo (`henari2806-ai`) | Cierre: avances de las sesiones 08, 15 y 35 en `docs/avances.md` y documentación de la entrega | |

Todos deben poder explicar `codegen.c` y `enlace.c` en la demo.

## 5. Bitácora C-R-E-O (IA)

| Contexto | Rol | Especificación | Output | ¿Qué aceptaron, corrigieron o rechazaron? |
| :--- | :--- | :--- | :--- | :--- |
| Cierre del Hito 4: partir de `v0.3-hito3`, donde `--asm` y el `--run` con binario no existían y `make test` marcaba 19/20 | Ingeniero de compiladores en C11 y x86-64 (Claude) | Generar ensamblador AT&T con `.text`, `.globl main`, prólogo y epílogo; `--run` con `as` y `gcc` sin intérprete; sin warnings con `-Wall -Wextra -Werror`; no modificar `tests/`; no inventar resultados | `codegen.c`/`codegen.h` (backend desde el AST, con plegado, ramas muertas y saltos directos), `enlace.c`/`enlace.h` (`as` + `gcc` + ejecución), cambios en `compilador.c`, pruebas propias 18–22 y el runner `.asm`, la demo y este documento. Propuso generar desde el AST por el problema del shadowing en el TAC | Se aceptó generar el ensamblador desde el AST en lugar del TAC, porque el TAC pierde el shadowing. Se aceptó enlazar con `-no-pie`: con el PIE por defecto `readelf` muestra `DYN` y no `EXEC`. Se verificó con `make test` (20/20) y `make test-hito4` (16/16). Las pruebas 18–22 y la demo no quedaron en este commit; se subieron después (fila siguiente) |
| Al revisar la entrega, las pruebas propias 18–22 y la carpeta `docs/demo_hito4/` que menciona este documento no estaban en el repositorio, y `run_propias.py` no revisaba archivos `.asm` | Revisor de pruebas de compiladores (Claude) | Escribir los cinco casos según la tabla de la sección 3, sin modificar `tests/`; calcular los valores esperados sin usar nuestro compilador; agregar `.asm` al runner; preparar los tres programas de la demo con su guion | Casos `18`–`22` (`.lj`, `.out` y `22_asm_optimizaciones.asm`), función `revisar_asm` en `run_propias.py`, `docs/demo_hito4/` (`01_anidado.lj`, `02_errores.lj`, `03_optimizacion.lj`, `demo.sh`, `README.md`) | Se aceptaron. Los valores esperados se calcularon con un intérprete de referencia en Python, que primero se comprobó contra los 13 casos con `.out` que ya existían. Se verificó en el Codespace: pruebas propias 26/26, `make test` 20/20 y `make test-hito4` 16/16. Se subió en `4eb4692` y se movió el tag `v1.0-hito4` a ese commit |

## 6. Demo

Demo final de 5 minutos (`sh docs/demo_hito4/demo.sh`; guion en `docs/demo_hito4/README.md`):

- [ ] Programa con anidamiento y shadowing (`01_anidado.lj`): `--asm`, `file`/`readelf` y `--run`.
- [ ] Programa con errores (`02_errores.lj`): tres diagnósticos (`E02`, `E01`, `E04`) en una sola pasada.
- [ ] Programa con optimización visible (`03_optimizacion.lj`): `--tac` y `--asm` sin `imull` para `2 * 3 + 4`, con una rama eliminada y un `while (0)` eliminado.
- [ ] Cualquier integrante puede explicar cualquier parte.
