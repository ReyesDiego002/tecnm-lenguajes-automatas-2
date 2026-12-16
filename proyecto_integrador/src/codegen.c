/**
 * @file codegen.c
 * @brief Backend de Lenguajito: AST -> ensamblador x86-64 (AT&T, System V).
 * @curso Lenguajes y Automatas II (SCD-1016)
 *
 * Esquema de generacion:
 *   - Todas las variables son enteros de 32 bits y viven en el marco de pila,
 *     en [rbp - 4*k]. Cada declaracion recibe una posicion propia, asi que el
 *     shadowing funciona aunque dos variables se llamen igual.
 *   - Una expresion deja su valor en %eax. Para una operacion binaria el
 *     operando izquierdo queda en %eax y el derecho en %ecx; si el derecho es
 *     una constante o una variable se carga directo, y si no, el izquierdo se
 *     guarda en la pila mientras se evalua el derecho.
 *   - `print` llama a printf con el formato "%d\n".
 *   - `if` y `while` saltan directamente con la bandera de la comparacion.
 */
#include "codegen.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    char nombre[256];
    int desplazamiento;     /* respecto de %rbp, siempre negativo */
} Simbolo;

typedef struct {
    FILE *salida;
    Simbolo *simbolos;      /* variables vivas, la mas reciente al final */
    int cantidad;
    int espacios;           /* posiciones de pila ya asignadas */
    unsigned etiquetas;     /* ultima .LN usada */
    int error;
} Generador;

/* ---------- plegado de constantes ---------- */

/* Calcula `a op b`; `valido` dice si se pudo (division entre cero o desborde). */
static int plegar(TokenType operador, int a, int b, int *valido)
{
    unsigned ua = (unsigned)a;
    unsigned ub = (unsigned)b;
    *valido = 1;

    switch (operador) {
    case TOKEN_PLUS:  return (int)(ua + ub);
    case TOKEN_MINUS: return (int)(ua - ub);
    case TOKEN_MUL:   return (int)(ua * ub);
    case TOKEN_DIV:
        if (b == 0 || (a == -2147483647 - 1 && b == -1)) {
            *valido = 0;
            return 0;
        }
        return a / b;
    case TOKEN_LT:    return a <  b;
    case TOKEN_LTE:   return a <= b;
    case TOKEN_GT:    return a >  b;
    case TOKEN_GTE:   return a >= b;
    case TOKEN_EQ:    return a == b;
    case TOKEN_NEQ:   return a != b;
    default:
        *valido = 0;
        return 0;
    }
}

/* Dice si la expresion completa se conoce en compilacion y cuanto vale. */
static int valor_fijo(const AstNodo *nodo, int *valor)
{
    if (nodo == NULL) {
        return 0;
    }

    switch (nodo->tipo) {
    case AST_NUMERO:
        *valor = (int)strtol(nodo->token.lexeme, NULL, 10);
        return 1;

    case AST_UNARIA: {
        int v;
        if (!valor_fijo(nodo->hijo, &v)) {
            return 0;
        }
        *valor = (int)(0u - (unsigned)v);
        return 1;
    }

    case AST_BINARIA: {
        const AstNodo *izq = nodo->hijo;
        const AstNodo *der = izq != NULL ? izq->siguiente : NULL;
        int a, b, valido = 0;
        if (!valor_fijo(izq, &a) || !valor_fijo(der, &b)) {
            return 0;
        }
        *valor = plegar(nodo->token.type, a, b, &valido);
        return valido;
    }

    default:
        return 0;
    }
}

/* ---------- tabla de variables y marco de pila ---------- */

/* Cuenta las declaraciones del programa: define el tamano del marco. */
static int contar_declaraciones(const AstNodo *nodo)
{
    int total = 0;
    for (const AstNodo *n = nodo; n != NULL; n = n->siguiente) {
        if (n->tipo == AST_DECLARACION) {
            total++;
        }
        total += contar_declaraciones(n->hijo);
    }
    return total;
}

/* La declaracion mas reciente gana: asi funciona el shadowing. */
static int buscar(Generador *g, const char *nombre)
{
    for (int i = g->cantidad - 1; i >= 0; i--) {
        if (strcmp(g->simbolos[i].nombre, nombre) == 0) {
            return g->simbolos[i].desplazamiento;
        }
    }
    g->error = 1;   /* la semantica ya lo habria rechazado */
    return 0;
}

/* Reserva una posicion nueva en la pila; todavia no la hace visible. */
static int reservar(Generador *g)
{
    g->espacios++;
    return -4 * g->espacios;
}

static void declarar(Generador *g, const char *nombre, int desplazamiento)
{
    Simbolo *s = &g->simbolos[g->cantidad++];
    snprintf(s->nombre, sizeof s->nombre, "%s", nombre);
    s->desplazamiento = desplazamiento;
}

static unsigned nueva_etiqueta(Generador *g)
{
    return ++g->etiquetas;
}

/* ---------- expresiones ---------- */

static void generar_expresion(Generador *g, const AstNodo *nodo);

/* Operando que se puede nombrar sin evaluar nada: constante o variable. */
static int operando_simple(Generador *g, const AstNodo *nodo, char *buf, size_t tam)
{
    int v;
    if (valor_fijo(nodo, &v)) {
        snprintf(buf, tam, "$%d", v);
        return 1;
    }
    if (nodo != NULL && nodo->tipo == AST_VARIABLE) {
        snprintf(buf, tam, "%d(%%rbp)", buscar(g, nodo->token.lexeme));
        return 1;
    }
    return 0;
}

/* Deja el operando izquierdo en %eax y el derecho en %ecx. */
static void generar_operandos(Generador *g, const AstNodo *izq, const AstNodo *der)
{
    char op[48];

    if (operando_simple(g, der, op, sizeof op)) {
        generar_expresion(g, izq);
        fprintf(g->salida, "    movl %s, %%ecx\n", op);
        return;
    }

    generar_expresion(g, izq);
    fprintf(g->salida, "    pushq %%rax\n");
    generar_expresion(g, der);
    fprintf(g->salida, "    movl %%eax, %%ecx\n");
    fprintf(g->salida, "    popq %%rax\n");
}

static int es_comparacion(TokenType tipo)
{
    return tipo == TOKEN_LT || tipo == TOKEN_LTE || tipo == TOKEN_GT
        || tipo == TOKEN_GTE || tipo == TOKEN_EQ || tipo == TOKEN_NEQ;
}

/* sufijo de setcc para la comparacion (verdadero cuando se cumple) */
static const char *condicion_si(TokenType tipo)
{
    switch (tipo) {
    case TOKEN_LT:  return "l";
    case TOKEN_LTE: return "le";
    case TOKEN_GT:  return "g";
    case TOKEN_GTE: return "ge";
    case TOKEN_EQ:  return "e";
    default:        return "ne";
    }
}

/* sufijo de jcc que salta cuando la comparacion NO se cumple */
static const char *condicion_no(TokenType tipo)
{
    switch (tipo) {
    case TOKEN_LT:  return "ge";
    case TOKEN_LTE: return "g";
    case TOKEN_GT:  return "le";
    case TOKEN_GTE: return "l";
    case TOKEN_EQ:  return "ne";
    default:        return "e";
    }
}

/* Evalua la expresion y deja su valor en %eax. */
static void generar_expresion(Generador *g, const AstNodo *nodo)
{
    int v;

    if (nodo == NULL) {
        fprintf(g->salida, "    movl $0, %%eax\n");
        return;
    }

    /* plegado: si todo se sabe en compilacion, no se emite ninguna operacion */
    if (valor_fijo(nodo, &v)) {
        fprintf(g->salida, "    movl $%d, %%eax\n", v);
        return;
    }

    switch (nodo->tipo) {
    case AST_VARIABLE:
        fprintf(g->salida, "    movl %d(%%rbp), %%eax\n",
                buscar(g, nodo->token.lexeme));
        break;

    case AST_UNARIA:
        generar_expresion(g, nodo->hijo);
        fprintf(g->salida, "    negl %%eax\n");
        break;

    case AST_BINARIA: {
        const AstNodo *izq = nodo->hijo;
        const AstNodo *der = izq != NULL ? izq->siguiente : NULL;
        TokenType op = nodo->token.type;

        generar_operandos(g, izq, der);

        switch (op) {
        case TOKEN_PLUS:
            fprintf(g->salida, "    addl %%ecx, %%eax\n");
            break;
        case TOKEN_MINUS:
            fprintf(g->salida, "    subl %%ecx, %%eax\n");
            break;
        case TOKEN_MUL:
            fprintf(g->salida, "    imull %%ecx, %%eax\n");
            break;
        case TOKEN_DIV:
            fprintf(g->salida, "    cltd\n");
            fprintf(g->salida, "    idivl %%ecx\n");
            break;
        default:
            if (es_comparacion(op)) {
                fprintf(g->salida, "    cmpl %%ecx, %%eax\n");
                fprintf(g->salida, "    set%s %%al\n", condicion_si(op));
                fprintf(g->salida, "    movzbl %%al, %%eax\n");
            }
            break;
        }
        break;
    }

    default:
        fprintf(g->salida, "    movl $0, %%eax\n");
        break;
    }
}

/* Salta a `.Letiqueta` cuando la condicion vale 0. */
static void saltar_si_falso(Generador *g, const AstNodo *condicion, unsigned etiqueta)
{
    if (condicion != NULL && condicion->tipo == AST_BINARIA
        && es_comparacion(condicion->token.type)) {
        const AstNodo *izq = condicion->hijo;
        const AstNodo *der = izq != NULL ? izq->siguiente : NULL;

        generar_operandos(g, izq, der);
        fprintf(g->salida, "    cmpl %%ecx, %%eax\n");
        fprintf(g->salida, "    j%s .L%u\n",
                condicion_no(condicion->token.type), etiqueta);
        return;
    }

    generar_expresion(g, condicion);
    fprintf(g->salida, "    testl %%eax, %%eax\n");
    fprintf(g->salida, "    je .L%u\n", etiqueta);
}

/* ---------- sentencias ---------- */

static void generar_sentencia(Generador *g, const AstNodo *nodo);

static void generar_lista(Generador *g, const AstNodo *primero)
{
    for (const AstNodo *h = primero; h != NULL; h = h->siguiente) {
        generar_sentencia(g, h);
    }
}

/* Guarda el valor de `valor` en la variable que vive en `desplazamiento`. */
static void guardar(Generador *g, const AstNodo *valor, int desplazamiento)
{
    if (valor == NULL) {
        fprintf(g->salida, "    movl $0, %d(%%rbp)\n", desplazamiento);
        return;
    }

    int v;
    if (valor_fijo(valor, &v)) {
        fprintf(g->salida, "    movl $%d, %d(%%rbp)\n", v, desplazamiento);
        return;
    }

    generar_expresion(g, valor);
    fprintf(g->salida, "    movl %%eax, %d(%%rbp)\n", desplazamiento);
}

static void generar_print(Generador *g, const AstNodo *nodo)
{
    char op[48];

    fprintf(g->salida, "    # print\n");
    if (operando_simple(g, nodo->hijo, op, sizeof op)) {
        fprintf(g->salida, "    movl %s, %%esi\n", op);
    } else {
        generar_expresion(g, nodo->hijo);
        fprintf(g->salida, "    movl %%eax, %%esi\n");
    }
    fprintf(g->salida, "    leaq .Lformato(%%rip), %%rdi\n");
    fprintf(g->salida, "    xorl %%eax, %%eax\n");
    fprintf(g->salida, "    call printf@PLT\n");
}

static void generar_if(Generador *g, const AstNodo *nodo)
{
    const AstNodo *condicion = nodo->hijo;
    const AstNodo *entonces = condicion != NULL ? condicion->siguiente : NULL;
    const AstNodo *si_no = entonces != NULL ? entonces->siguiente : NULL;
    int fijo;

    /* codigo muerto: con condicion constante solo se emite la rama que corre */
    if (valor_fijo(condicion, &fijo)) {
        fprintf(g->salida, "    # if con condicion constante (%d): una sola rama\n", fijo);
        generar_sentencia(g, fijo != 0 ? entonces : si_no);
        return;
    }

    fprintf(g->salida, "    # if\n");
    unsigned salida = nueva_etiqueta(g);
    saltar_si_falso(g, condicion, salida);
    generar_sentencia(g, entonces);

    if (si_no == NULL) {
        fprintf(g->salida, ".L%u:\n", salida);
        return;
    }

    unsigned fin = nueva_etiqueta(g);
    fprintf(g->salida, "    jmp .L%u\n", fin);
    fprintf(g->salida, ".L%u:\n", salida);
    generar_sentencia(g, si_no);
    fprintf(g->salida, ".L%u:\n", fin);
}

static void generar_while(Generador *g, const AstNodo *nodo)
{
    const AstNodo *condicion = nodo->hijo;
    const AstNodo *cuerpo = condicion != NULL ? condicion->siguiente : NULL;
    int fijo;

    if (valor_fijo(condicion, &fijo)) {
        /* while (0): nunca entra, no se emite nada */
        if (fijo == 0) {
            fprintf(g->salida, "    # while con condicion constante falsa: eliminado\n");
            return;
        }
        /* while (1): ciclo sin salida, sin prueba */
        unsigned inicio = nueva_etiqueta(g);
        fprintf(g->salida, "    # while con condicion constante verdadera\n");
        fprintf(g->salida, ".L%u:\n", inicio);
        generar_sentencia(g, cuerpo);
        fprintf(g->salida, "    jmp .L%u\n", inicio);
        return;
    }

    unsigned inicio = nueva_etiqueta(g);
    unsigned fin = nueva_etiqueta(g);

    fprintf(g->salida, "    # while\n");
    fprintf(g->salida, ".L%u:\n", inicio);
    saltar_si_falso(g, condicion, fin);
    generar_sentencia(g, cuerpo);
    fprintf(g->salida, "    jmp .L%u\n", inicio);
    fprintf(g->salida, ".L%u:\n", fin);
}

static void generar_sentencia(Generador *g, const AstNodo *nodo)
{
    if (nodo == NULL) {
        return;
    }

    switch (nodo->tipo) {
    case AST_DECLARACION: {
        /* el inicializador se evalua ANTES de que el nombre exista:
           en `int x = x + 1;` dentro de un bloque, la `x` de la derecha es
           la externa */
        int posicion = reservar(g);
        fprintf(g->salida, "    # int %s\n", nodo->token.lexeme);
        guardar(g, nodo->hijo, posicion);
        declarar(g, nodo->token.lexeme, posicion);
        break;
    }

    case AST_ASIGNACION:
        fprintf(g->salida, "    # %s = ...\n", nodo->token.lexeme);
        guardar(g, nodo->hijo, buscar(g, nodo->token.lexeme));
        break;

    case AST_PRINT:
        generar_print(g, nodo);
        break;

    case AST_IF:
        generar_if(g, nodo);
        break;

    case AST_WHILE:
        generar_while(g, nodo);
        break;

    case AST_BLOQUE: {
        /* al cerrar el bloque sus variables dejan de verse */
        int marca = g->cantidad;
        generar_lista(g, nodo->hijo);
        g->cantidad = marca;
        break;
    }

    case AST_PROGRAMA:
        generar_lista(g, nodo->hijo);
        break;

    default:
        break;
    }
}

/* ---------- programa completo ---------- */

int codegen_generar(const AstNodo *raiz, FILE *salida)
{
    Generador g;
    memset(&g, 0, sizeof g);
    g.salida = salida;

    int declaraciones = contar_declaraciones(raiz);
    g.simbolos = calloc((size_t)declaraciones + 1, sizeof *g.simbolos);
    if (g.simbolos == NULL) {
        return 1;
    }

    /* el marco se redondea a multiplo de 16 para mantener la pila alineada
       en la llamada a printf */
    int marco = ((4 * declaraciones) + 15) / 16 * 16;

    fprintf(salida, "    .text\n");
    fprintf(salida, "    .globl main\n");
    fprintf(salida, "    .type main, @function\n");
    fprintf(salida, "main:\n");
    fprintf(salida, "    pushq %%rbp\n");
    fprintf(salida, "    movq %%rsp, %%rbp\n");
    if (marco > 0) {
        fprintf(salida, "    subq $%d, %%rsp\n", marco);
    }

    generar_sentencia(&g, raiz);

    fprintf(salida, "    movl $0, %%eax\n");
    fprintf(salida, "    movq %%rbp, %%rsp\n");
    fprintf(salida, "    popq %%rbp\n");
    fprintf(salida, "    ret\n");
    fprintf(salida, "    .size main, .-main\n");
    fprintf(salida, "\n");
    fprintf(salida, "    .section .rodata\n");
    fprintf(salida, ".Lformato:\n");
    fprintf(salida, "    .string \"%%d\\n\"\n");
    fprintf(salida, "    .section .note.GNU-stack,\"\",@progbits\n");

    int error = g.error;
    free(g.simbolos);
    return error;
}
