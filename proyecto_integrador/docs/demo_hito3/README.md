# Demo Hito 3 · `--tac` de dos programas

Desde `proyecto_integrador/`:

```bash
make
./lenguajito docs/demo_hito3/01_plegado.lj --tac
./lenguajito docs/demo_hito3/02_control.lj --tac
```

Los `.tac` de esta carpeta son la salida real del compilador (se regeneran con
los comandos de arriba).

---

## Programa 1 · Plegado de constantes y asignaciones (`01_plegado.lj`)

```c
int base = 2 * 3 + 4;
int total = base * (10 - 8);
total = total + -(1 + 1);
print(total);
```

### Antes de optimizar (TAC "ingenuo", escrito a mano para comparar)

```text
_t0 = 2 * 3
_t1 = _t0 + 4
base = _t1
_t2 = 10 - 8
_t3 = base * _t2
total = _t3
_t4 = 1 + 1
_t5 = -_t4
_t6 = total + _t5
total = _t6
print total
```

11 instrucciones y 7 temporales.

### Después (`--tac`)

```text
1  base = 10
2  _t0 = base * 2
3  total = _t0
4  _t1 = total + -2
5  total = _t1
6  print total
```

6 instrucciones y 2 temporales. `--run` imprime `18`.

### Línea por línea

| Línea | Qué pasó |
| :--- | :--- |
| 1 | `2 * 3 + 4` son puras constantes: `generar_expresion` devuelve la constante `10` sin emitir nada, y la declaración solo copia `base = 10`. |
| 2 | `base` es variable, así que hay operación; pero el lado derecho `(10 - 8)` se plegó a `2`. Un solo temporal en lugar de dos. |
| 3 | La asignación copia el temporal a `total`. |
| 4 | `-(1 + 1)`: primero se pliega `1 + 1 = 2` y luego el unario sobre una constante da `-2`. No se emite `_t = -_t`. |
| 5 | Copia a `total`. |
| 6 | `print` recibe el nombre de la variable directamente. |

**Por qué no quedan temporales sin uso (código muerto):** un temporal solo se
crea cuando la operación de verdad se tiene que hacer en tiempo de ejecución; si
la operación se resolvió con el plegado, se devuelve la constante y no se
reserva `_tN`. Cada temporal que aparece se lee en la línea siguiente.

---

## Programa 2 · Control de flujo: `while`, `if/else` y `print` (`02_control.lj`)

```c
int i = 0;
int suma = 0;
while (i < 4) {
    if (i == 2) {
        print(100);
    } else {
        suma = suma + i;
    }
    i = i + 1;
}
print(suma);
```

### `--tac`

```text
 1  i = 0
 2  suma = 0
 3  L1:
 4  _t0 = i < 4
 5  ifFalso _t0 goto L2
 6  _t1 = i == 2
 7  ifFalso _t1 goto L3
 8  print 100
 9  goto L4
10  L3:
11  _t2 = suma + i
12  suma = _t2
13  L4:
14  _t3 = i + 1
15  i = _t3
16  goto L1
17  L2:
18  print suma
```

`--run` imprime `100` y luego `4` (0 + 1 + 3).

### Línea por línea

| Líneas | Qué pasó |
| :--- | :--- |
| 1–2 | Declaraciones con inicializador constante: copia directa. |
| 3 | `L1` marca el inicio del ciclo. Va **antes** de la condición porque la condición se vuelve a evaluar en cada vuelta. |
| 4–5 | Se calcula `i < 4` en `_t0`; si vale 0 se sale del ciclo a `L2`. |
| 6–7 | `if`: se calcula `i == 2`; si es falso salta a la rama `else` (`L3`). |
| 8–9 | Rama "entonces": `print 100` y `goto L4` para brincarse el `else`. |
| 10–12 | Rama `else`: `suma = suma + i`. |
| 13 | `L4` es donde se juntan las dos ramas del `if`. |
| 14–15 | `i = i + 1`. |
| 16 | Regresa al inicio del ciclo. |
| 17–18 | `L2`: salida del ciclo; `print suma`. |

Reglas del generador (`generar_if` / `generar_while` en `tac.c`):

- `if` sin `else`: una etiqueta (`ifFalso c goto Lx` … `Lx:`).
- `if` con `else`: dos etiquetas (`ifFalso c goto Lx` … `goto Ly` / `Lx:` … `Ly:`).
- `while`: dos etiquetas (`Linicio:` … `ifFalso c goto Lfin` … `goto Linicio` / `Lfin:`).
- Las etiquetas se numeran en orden y nunca se repiten; los temporales tampoco.

### Si preguntan por el código muerto en el control de flujo

Si la condición se pliega a una constante, la rama que nunca corre no se emite:

```c
if (1 < 2) { print(1); } else { print(2); }   // TAC: print 1
while (0) { print(7); }                         // TAC: (nada)
```

Caso de prueba: `tests/propias/17_tac_codigo_muerto.lj`.
