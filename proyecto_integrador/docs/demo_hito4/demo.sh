#!/bin/sh
# Demo final del Hito 4 (5 minutos).
# Uso, desde proyecto_integrador/:   sh docs/demo_hito4/demo.sh
# Entre paso y paso espera Enter, para poder explicar cada salida.

DEMO=docs/demo_hito4
BIN=./lenguajito
TMP=$(mktemp -d /tmp/demo-hito4-XXXXXX)
trap 'rm -rf "$TMP"' EXIT

pausa() {
    printf '\n[Enter para seguir] '
    read _ || true
    echo
}

titulo() {
    echo "=============================================================="
    echo " $1"
    echo "=============================================================="
}

if [ ! -x "$BIN" ]; then
    echo "Compilando el compilador (make)..."
    make || exit 1
fi

# ---------------------------------------------------------------------------
titulo "1/3 · Programa con anidamiento y shadowing (01_anidado.lj)"
cat "$DEMO/01_anidado.lj"
pausa

echo "\$ $BIN $DEMO/01_anidado.lj --asm"
"$BIN" "$DEMO/01_anidado.lj" --asm
pausa

echo "Ensamblamos y enlazamos a mano lo mismo que hace --run:"
echo "\$ as -o programa.o programa.s && gcc -no-pie -o programa programa.o"
"$BIN" "$DEMO/01_anidado.lj" --asm > "$TMP/programa.s" || exit 1
as -o "$TMP/programa.o" "$TMP/programa.s" || exit 1
gcc -no-pie -o "$TMP/programa" "$TMP/programa.o" || exit 1
echo
echo "\$ file programa"
file "$TMP/programa"
echo
echo "\$ readelf -h programa | grep -E 'Class|Type|Machine'"
readelf -h "$TMP/programa" | grep -E 'Class|Type|Machine'
pausa

echo "\$ $BIN $DEMO/01_anidado.lj --run      (esperado: 1 4 9 22)"
"$BIN" "$DEMO/01_anidado.lj" --run
pausa

# ---------------------------------------------------------------------------
titulo "2/3 · Programa con errores (02_errores.lj)"
cat -n "$DEMO/02_errores.lj"
pausa

echo "\$ $BIN $DEMO/02_errores.lj --check     (esperado: E02, E01 y E04 en una pasada)"
"$BIN" "$DEMO/02_errores.lj" --check
echo "codigo de salida: $?   (1 = hubo errores de compilacion)"
pausa

# ---------------------------------------------------------------------------
titulo "3/3 · Optimizacion visible (03_optimizacion.lj)"
cat "$DEMO/03_optimizacion.lj"
pausa

echo "\$ $BIN $DEMO/03_optimizacion.lj --tac"
"$BIN" "$DEMO/03_optimizacion.lj" --tac
pausa

echo "\$ $BIN $DEMO/03_optimizacion.lj --asm"
"$BIN" "$DEMO/03_optimizacion.lj" --asm
echo
if "$BIN" "$DEMO/03_optimizacion.lj" --asm | grep -q imull; then
    echo "OJO: aparecio imull (no se plego 2 * 3 + 4)"
else
    echo "Sin imull: 2 * 3 + 4 se convirtio en 10 al compilar."
fi
pausa

echo "\$ $BIN $DEMO/03_optimizacion.lj --run    (esperado: 10 11)"
"$BIN" "$DEMO/03_optimizacion.lj" --run

echo
titulo "Fin de la demo"
