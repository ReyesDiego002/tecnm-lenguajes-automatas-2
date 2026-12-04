# Avances del proyecto

**Equipo:** Alvarado Martinez Juan Pablo, Hernandez Naranjo Ricardo, Canul Llanes Leslie Tamara, Martinez Reyes Diego, Desiderio Lopez Pablo Uriel.
**Repositorio:** https://github.com/Juanp-Alvarado/tecnm-lenguajes-automatas-2.git  
**Tag actual:** v0.3-hito3

Completa una sección antes de cada clase de avance. Tres bullets y el commit.

---

## Avance 0 · Sesión 05 · Hito 0

1. **Qué compila hoy** (comando exacto):make (compilación de la estructura base del esqueleto del proyecto en WSL).
2. **Qué falla y por qué**:Aún no existe lógica de análisis léxico ni sintáctico; el programa principal solo inicializa directorios y archivos de cabecera vacíos.
3. **Qué sigue**:Diseñar las especificaciones del analizador léxico (lexer.c / lexer.h) y definir la estructura de control en compilar.c.
4. **Commit**:

---

## Avance 1 · Sesión 08

1. **Qué compila hoy** (comando exacto):
2. **Qué falla y por qué**:
3. **Qué sigue**:
4. **Commit**:

---

## Avance 2 · Sesión 15

1. **Qué compila hoy** (comando exacto):
2. **Qué falla y por qué**:
3. **Qué sigue**:
4. **Commit**:

---

## Avance 3 · Sesión 25

1. **Qué compila hoy** (comando exacto): `make && ./lenguajito tests/tac/01_folding.lj --tac` imprime `print 10` (el `2 * 3 + 4` ya llega plegado), y un `if (x < 3) { print(1); } else { print(0); }` genera `_t0 = x < 3`, `ifFalso _t0 goto L1`, `print 1`, `goto L2`, `L1:`, `print 0`, `L2:`. `make test-hito3` pasa 15/15.
2. **Qué falla y por qué**: `E04` solo detecta el literal `0`, así que `x / (2 - 2)` pasa la semántica y el TAC emite `_t0 = x / 0`. Con condición constante se emiten saltos inútiles (`ifFalso 1 goto L1`). Además, el shadowing se pierde en el TAC porque las variables conservan su nombre.
3. **Qué sigue**: hacer que `E04` revise el divisor ya plegado, quitar las ramas muertas cuando la condición es constante, agregar pruebas `.tac` propias (`if/else` anidado, `while` anidado) y preparar los dos programas de la demo del Hito 3.
4. **Commit**: `65cb1c7` — feat(tac): genera código de tres direcciones con plegado de constantes

---

## Avance 4 · Sesión 35

1. **Qué compila hoy** (comando exacto):
2. **Qué falla y por qué**:
3. **Qué sigue**:
4. **Commit**:
