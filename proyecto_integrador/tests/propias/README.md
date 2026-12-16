# Pruebas propias

Aquí puedes agregar tus propios programas de prueba y sus salidas esperadas.
No se ejecutan con `make test`; se revisan en el criterio "Pruebas" de la rúbrica.

Sugerencia: un archivo `.lj` por caso y un `.out` con la salida esperada, igual que
en `../validos/`.

## Casos del Hito 4

Los casos con `.out` se ejecutan con `--run`, es decir, con el **binario generado**.
Un `.asm` tiene un fragmento por línea que debe aparecer en la salida de `--asm`; si la
línea empieza con `!`, ese fragmento **no** debe aparecer.

| Archivo | Qué cubre |
| :--- | :--- |
| `18_condiciones_constantes` | `if (1)`, `if (0)`, `if (2 - 2)`, `while (0)`, condición que es solo una variable |
| `19_aritmetica` | división entera con negativos, anidamiento a la derecha, comparaciones como valor, `INT_MIN` |
| `20_anidado_profundo` | tres `while` anidados con `if/else` y tres niveles de shadowing |
| `21_declaracion_sin_init` | `int y;` seguido de asignación, también dentro de un `if/else` y de un bloque |
| `22_asm_optimizaciones` | `.out` y `.asm`: plegado (`movl $10`), salto directo (`jge`), sin `imull`, `setl`, `jmp` ni código del `while (0)` |
