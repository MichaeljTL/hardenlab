/* Pruebas del generador de contraseñas (issue #6, contrato C2). */
#include <string.h>

#include "pwgen.h"
#include "sv_test.h"

/* Repeticiones de las pruebas aleatorias: con len = 8 y 4 clases, un error que omita una clase
   en el 1 % de los casos aparece casi seguro en 1000 intentos. */
#define RUNS 1000

static const char *const LOWER = "abcdefghijklmnopqrstuvwxyz";
static const char *const UPPER = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static const char *const DIGIT = "0123456789";

/* Clase de un carácter según los bits de SV_PW_*, o 0 si no pertenece a ninguna. */
static unsigned class_of(char c)
{
    if (c != '\0' && strchr(LOWER, c) != NULL) {
        return SV_PW_LOWER;
    }
    if (c != '\0' && strchr(UPPER, c) != NULL) {
        return SV_PW_UPPER;
    }
    if (c != '\0' && strchr(DIGIT, c) != NULL) {
        return SV_PW_DIGIT;
    }
    if (c != '\0' && strchr(SV_PW_SYMBOLS, c) != NULL) {
        return SV_PW_SYMBOL;
    }
    return 0;
}

/* Clases presentes en s; *foreign = 1 si hay algún carácter fuera de las clases pedidas. */
static unsigned classes_in(const char *s, unsigned flags, int *foreign)
{
    unsigned seen = 0;
    *foreign = 0;
    for (; *s != '\0'; s++) {
        const unsigned c = class_of(*s);
        if ((c & flags) == 0) {
            *foreign = 1;
        }
        seen |= c;
    }
    return seen;
}

static void test_longitudes(void)
{
    char out[SV_PASS_MAX + 1];
    SV_CHECK(sv_pwgen(out, 7, SV_PW_ALL) == SV_ERR_ARG);
    SV_CHECK(sv_pwgen(out, SV_PASS_MAX, SV_PW_ALL) == SV_ERR_ARG);   /* 128 */
    SV_CHECK(sv_pwgen(out, 0, SV_PW_ALL) == SV_ERR_ARG);
    SV_CHECK(sv_pwgen(out, 8, SV_PW_ALL) == SV_OK && strlen(out) == 8);
    SV_CHECK(sv_pwgen(out, SV_PASS_MAX - 1, SV_PW_ALL) == SV_OK && strlen(out) == 127);
    SV_CHECK(sv_pwgen(out, 20, SV_PW_ALL) == SV_OK && strlen(out) == 20);
}

static void test_flags_invalidos(void)
{
    char out[32];
    SV_CHECK(sv_pwgen(out, 20, 0) == SV_ERR_ARG);
    SV_CHECK(sv_pwgen(out, 20, 0x10) == SV_ERR_ARG);
    SV_CHECK(sv_pwgen(out, 20, SV_PW_ALL | 0x10) == SV_ERR_ARG);
    SV_CHECK(sv_pwgen(out, 20, 0x80000000u) == SV_ERR_ARG);
    SV_CHECK(sv_pwgen(NULL, 20, SV_PW_ALL) == SV_ERR_ARG);
}

/* Cada combinación de clases (1..15): todas las pedidas aparecen y ninguna otra, incluso con
   len = 8 (con las 4 clases quedan solo 4 caracteres libres). */
static void test_cada_clase_pedida_aparece(void)
{
    char out[16];
    for (unsigned flags = 1; flags <= SV_PW_ALL; flags++) {
        int ok = 1;
        for (int r = 0; r < RUNS && ok; r++) {
            int foreign = 0;
            ok = sv_pwgen(out, 8, flags) == SV_OK && strlen(out) == 8 &&
                 classes_in(out, flags, &foreign) == flags && !foreign;
        }
        SV_CHECK(ok);
    }
}

static void test_simbolos(void)
{
    char out[SV_PASS_MAX];
    int foreign = 0;
    int symbol_seen = 0;
    for (int r = 0; r < RUNS; r++) {
        /* Sin SV_PW_SYMBOL no aparece ningún símbolo, ni siquiera fuera del alfabeto. */
        SV_CHECK(sv_pwgen(out, 127, SV_PW_ALL & ~SV_PW_SYMBOL) == SV_OK);
        SV_CHECK(classes_in(out, SV_PW_ALL & ~SV_PW_SYMBOL, &foreign) != 0 && !foreign);
        /* Con él, solo los de SV_PW_SYMBOLS. */
        SV_CHECK(sv_pwgen(out, 127, SV_PW_SYMBOL) == SV_OK);
        classes_in(out, SV_PW_SYMBOL, &foreign);
        SV_CHECK(!foreign);
        symbol_seen |= strchr(out, '~') != NULL;
    }
    SV_CHECK(symbol_seen);   /* el último símbolo del alfabeto también sale */
}

/* El generador usa todo el alfabeto y mezcla: los obligatorios no quedan siempre al principio. */
static void test_distribucion_y_mezcla(void)
{
    char out[SV_PASS_MAX];
    size_t counts[10] = {0};
    for (int r = 0; r < RUNS; r++) {
        SV_CHECK(sv_pwgen(out, 127, SV_PW_DIGIT) == SV_OK);
        for (size_t i = 0; i < 127; i++) {
            counts[out[i] - '0']++;
        }
    }
    /* Se esperan 12 700 por dígito (σ ≈ 107); ±10 % son unas 12 desviaciones estándar. */
    for (int d = 0; d < 10; d++) {
        SV_CHECK(counts[d] > 11430 && counts[d] < 13970);
    }

    unsigned first_class_seen = 0;
    for (int r = 0; r < RUNS; r++) {
        SV_CHECK(sv_pwgen(out, 8, SV_PW_ALL) == SV_OK);
        first_class_seen |= class_of(out[0]);
    }
    SV_CHECK(first_class_seen == SV_PW_ALL);   /* sin mezcla, out[0] sería siempre minúscula */

    char other[SV_PASS_MAX];
    SV_CHECK(sv_pwgen(out, 20, SV_PW_ALL) == SV_OK && sv_pwgen(other, 20, SV_PW_ALL) == SV_OK);
    SV_CHECK(strcmp(out, other) != 0);
}

int main(void)
{
    if (sodium_init() < 0) {
        return 1;
    }
    test_longitudes();
    test_flags_invalidos();
    test_cada_clase_pedida_aparece();
    test_simbolos();
    test_distribucion_y_mezcla();
    return sv_test_result("pwgen");
}
