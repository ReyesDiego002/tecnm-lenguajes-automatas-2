# Entrega · Hito 3

**Equipo:**
- Juan Pablo Alvarado Martinez
- Diego Reyes Martinez
- Leslie Tamara Canul Llanes
- Pablo Uriel Desiderio Lopez
- Ricardo Hernandez Naranjo

**Repositorio:** https://github.com/Juanp-Alvarado/tecnm-lenguajes-automatas-2
**Tag:** `v0.3-hito3`
**Fecha:** 03/12/2026

---

## 1. Qué funciona

Hito 3: código de tres direcciones (`--tac`) con plegado de constantes y
eliminación de código muerto.

```bash
cd proyecto_integrador
make clean && make
make test-hito3
python3 tests/propias/run_propias.py
./lenguajito docs/demo_hito3/01_plegado.lj --tac
./lenguajito docs/demo_hito3/02_control.lj --tac
```

- `--tac` (`tac.c`) genera TAC para expresiones, asignaciones, `if`, `if/else`,
  `while` y `print`, con el formato de `docs/gramatica.md` §8: temporales `_t0`,
  `_t1`, … que no se reutilizan y etiquetas `L1`, `L2`, … únicas.
- **Plegado de constantes:** si los dos operandos son constantes, la operación se
  calcula en compilación (`plegar`) y no se emite instrucción. También el unario:
  `-(1 + 1)` queda como `-2`. Ejemplo: `print(2 * 3 + 4);` → `print 10`.
- **Código muerto:**
  - nunca queda un temporal asignado que nadie lea (solo se crea `_tN` cuando la
    operación realmente se hace en ejecución);
  - si la condición de un `if` se pliega a una constante, solo se emite la rama
    que corre; un `while` con condición constante falsa no emite nada, y con
    condición constante verdadera no emite el `ifFalso` inútil.
- `semantica_revisar` ataja la división entre cero **antes** de llegar a
  `tac_generar`: `E04` detecta cualquier divisor que valga 0 en compilación
  (`0`, `-0`, `(0)`, `(2 - 2)`), no solo el literal `0`.
- `--tac` solo se ejecuta si la semántica no reportó errores.

Ejemplo de `if/else` (`int x = 2; if (x < 3) { print(1); } else { print(0); }`):

```text
x = 2
_t0 = x < 3
ifFalso _t0 goto L1
print 1
goto L2
L1:
print 0
L2:
```

## 2. Qué no funciona (y por qué)

- [ ] **Shadowing en el TAC:** la especificación pide que las variables
  conserven su nombre, así que en `int x = 1; { int x = 2; print(x); } print(x);`
  las dos `x` aparecen igual en el TAC. `--run` imprime bien (`2` y `1`) porque el
  intérprete trabaja sobre el AST, pero un backend que lea solo el TAC no podría
  distinguirlas. Se resolverá en el Hito 4 (por ejemplo, renombrando solo las
  variables sombreadas).
- [ ] `--asm` corresponde al Hito 4; por eso `make test` (todas las pruebas) da
  19/20, mientras que `make test-hito3` da 15/15.

## 3. Pruebas

Salida de `make test-hito3`:

```text
python3 tests/run.py --hito3

Hito 3: 15/15 pruebas superadas
```

Pruebas propias: `python3 tests/propias/run_propias.py` → **20/20 superadas**.
El runner acepta archivos `.tac`: compara el TAC línea por línea y además exige
que no quede ninguna operación entre constantes ni un temporal sin uso. La
carpeta `tests/` del curso no se modificó.

| Archivo | Qué cubre |
| :--- | :--- |
| `13_div_cero_expresion` | `E04` con divisor `(2 - 2)` |
| `14_div_cero_negativo` | `E04` con divisor `-0` |
| `15_tac_if_else` | `else` vacío, `if` sin `else` e `if/else` anidado: etiquetas y saltos exactos |
| `16_tac_while_anidado` | `while` dentro de `while`, temporales y etiquetas únicos |
| `17_tac_codigo_muerto` | plegado + ramas con condición constante eliminadas |

Los casos 15–17 tienen además `.out` para comprobar que el programa se comporta
igual con `--run`.

## 4. Reparto de trabajo

Responsabilidades del Hito 3 asignadas por el equipo. La columna de commits
muestra solo los commits que existen en el repositorio.

| Integrante | Responsabilidad en el Hito 3 | Commits |
| :--- | :--- | :--- |
| Juan Pablo Alvarado Martinez (`Juanp-Alvarado`) | Verificar que `if`/`while` (condición, bloques anidados, `else` vacío o presente) generen exactamente las etiquetas y saltos esperados (casos `15_tac_if_else`, `16_tac_while_anidado`) | |
| Diego Reyes Martinez (`ReyesDiego963`) | Confirmar que `semantica_revisar` ataje la división entre cero constante (`E04`) antes de `tac_generar` (casos `13_div_cero_expresion`, `14_div_cero_negativo`) | |
| Pablo Uriel Desiderio Lopez (`pablouriellopez68-sketch`) | Código intermedio en `tac.c` y revisión de código muerto: temporales sin uso y ramas con condición constante (caso `17_tac_codigo_muerto`, pruebas `.tac` en `run_propias.py`) | `65cb1c7`, `cac19bf` |
| Leslie Tamara Canul Llanes (`LeslieTamara14`) | Explicación de los dos programas con `--tac` para la demo (`docs/demo_hito3/`) | |
| Ricardo Hernandez Naranjo (`henari2806-ai`) | Cierre: tag `v0.3-hito3` y documentación de la entrega | |

## 5. Bitácora C-R-E-O (IA)

| Contexto | Rol | Especificación | Output | ¿Qué aceptaron, corrigieron o rechazaron? |
| :--- | :--- | :--- | :--- | :--- |
| Cierre del Hito 3: revisar casos borde de `tac.c` y `semantica.c` | Revisor de compiladores en C11 (Claude) | Probar `if`/`while` anidados y con `else` vacío, que `E04` se detecte antes del TAC y que no queden temporales sin uso; preparar dos programas para la demo | Encontró que `x / (2 - 2)` y `x / -0` pasaban la semántica y producían `_t0 = x / 0`, que con condiciones constantes salían `ifFalso 1`/`ifFalso 0`, y que el shadowing se pierde en el TAC | Se aceptó la detección de `E04` con divisores constantes, la eliminación de ramas con condición constante y las pruebas `.tac`; se verificó con `make test-hito3` (15/15) y pruebas propias (20/20). El shadowing se dejó documentado para el Hito 4 en lugar de cambiar el nombre de las variables, porque la especificación pide conservarlo. |

## 6. Demo

- [x] Preparada para 3 minutos: `--tac` de `docs/demo_hito3/01_plegado.lj`
  (antes/después del plegado) y de `docs/demo_hito3/02_control.lj` (`while` +
  `if/else` + `print`). Guion línea por línea en `docs/demo_hito3/README.md`.
- [ ] Cualquier integrante puede explicar cualquier parte.
