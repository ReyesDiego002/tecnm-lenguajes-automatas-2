# Demo Hito 4 · Backend x86-64 y binario ELF

Demo final de 5 minutos. Desde `proyecto_integrador/`:

```bash
make
sh docs/demo_hito4/demo.sh
```

El script se detiene entre pasos (Enter para seguir). También se puede hacer a mano:

```bash
./lenguajito docs/demo_hito4/01_anidado.lj --asm
./lenguajito docs/demo_hito4/01_anidado.lj --run
./lenguajito docs/demo_hito4/02_errores.lj --check
./lenguajito docs/demo_hito4/03_optimizacion.lj --tac
./lenguajito docs/demo_hito4/03_optimizacion.lj --asm
./lenguajito docs/demo_hito4/03_optimizacion.lj --run
```

---

## Guion (5 minutos)

| Tiempo | Programa | Qué se muestra | Qué decir |
| :--- | :--- | :--- | :--- |
| 0:00–0:30 | — | `make` y `make test` | El compilador se construye con `-Wall -Wextra -Werror` y pasa todas las pruebas doradas. |
| 0:30–2:30 | `01_anidado.lj` | `--asm`, `file`/`readelf`, `--run` | Prólogo y epílogo de `main`, variables en la pila, saltos de los `while` e `if`, ELF ejecutable. |
| 2:30–3:30 | `02_errores.lj` | `--check` | Tres errores distintos en una sola pasada, con línea y columna. |
| 3:30–5:00 | `03_optimizacion.lj` | `--tac`, `--asm`, `--run` | Plegado de constantes, rama muerta y `while (0)` eliminados. |

---

## Programa 1 · Anidamiento y shadowing (`01_anidado.lj`)

Dos `while` anidados con un `if/else` adentro. En la diagonal (`i == j`) se declara
otra `total` que oculta a la de afuera; en las demás casillas se suma a la de afuera.

Salida esperada:

```text
1
4
9
22
```

`22` es la suma de los productos fuera de la diagonal: 36 − (1 + 4 + 9).

Qué señalar en `--asm`:

- `.text`, `.globl main`, el prólogo (`pushq %rbp` / `movq %rsp, %rbp`) y el epílogo
  (`movq %rbp, %rsp` / `popq %rbp` / `ret`).
- Cada variable vive en su propia posición de la pila (`-4(%rbp)`, `-8(%rbp)`, …). La
  `total` de adentro tiene una posición distinta de la de afuera: así funciona el
  shadowing.
- `i <= 3` se traduce a `cmpl` + `jg`: se salta a la salida del ciclo cuando la
  condición **no** se cumple, sin calcular un 0/1 intermedio.
- `print` llama a `printf@PLT` con el formato `"%d\n"`.

Qué señalar en `file`/`readelf`: `ELF 64-bit LSB executable, x86-64` y
`Type: EXEC`. Se enlaza con `-no-pie`; con el PIE por defecto `readelf` mostraría
`DYN`.

## Programa 2 · Errores (`02_errores.lj`)

```c
int x = 1;
int x = 2;      // E02: redeclaración en el mismo ámbito
print(y);       // E01: variable no declarada
print(x / 0);   // E04: división entre cero constante
```

Salida esperada de `--check` (código de salida 1):

```text
docs/demo_hito4/02_errores.lj:2:5: error E02: ...
docs/demo_hito4/02_errores.lj:3:7: error E01: ...
docs/demo_hito4/02_errores.lj:4:9: error E04: ...
```

Qué decir: el análisis no se detiene en el primer error; reporta todos (hasta 20) y
no genera código si hubo alguno.

## Programa 3 · Optimización visible (`03_optimizacion.lj`)

```c
int base = 2 * 3 + 4;   // plegado: se guarda 10 directamente
if (10 > 20) {          // condición constante falsa: solo queda el else
    print(1);
} else {
    print(base);
}
while (0) {             // nunca entra: se elimina completo
    print(99);
}
print(base + 1);        // base es variable: aquí sí se suma en tiempo de ejecución
```

Salida esperada:

```text
10
11
```

Qué señalar:

- En `--tac` y en `--asm` no aparece ninguna multiplicación: `2 * 3 + 4` ya es `10`
  (`movl $10, ...` y ningún `imull`).
- No queda código de `print(1)` ni de `print(99)`; en el `--asm` solo hay comentarios
  que dicen que esas partes se eliminaron.
- `base + 1` sí genera un `addl`, porque `base` es una variable: el plegado solo
  aplica cuando todo se conoce al compilar.

---

## Preguntas que pueden hacer

- **¿Por qué el backend sale del AST y no del TAC?** El TAC optimizado pierde el
  shadowing (las dos `total` se llaman igual). Desde el AST, cada declaración recibe
  su propia posición en la pila.
- **¿Qué hace `--run`?** Genera el `.s`, lo ensambla con `as`, lo enlaza con
  `gcc -no-pie` y ejecuta ese binario (`enlace.c`). Ya no usa el intérprete.
- **¿Qué pasa con una división entre cero que no es constante?** La especificación no
  lo exige; `idivl` termina el programa con `SIGFPE`.
