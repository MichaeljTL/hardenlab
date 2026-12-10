/* Mini framework de pruebas unitarias. Lo amplía el issue #9.
   Uso: SV_CHECK(cond) dentro de funciones void, y return sv_test_result(...) en main. */
#ifndef SV_TEST_H
#define SV_TEST_H

#include <stdio.h>

static int sv_test_checks;
static int sv_test_failures;

#define SV_CHECK(cond)                                                          \
    do {                                                                        \
        sv_test_checks++;                                                       \
        if (!(cond)) {                                                          \
            sv_test_failures++;                                                 \
            fprintf(stderr, "%s:%d: falla: %s\n", __FILE__, __LINE__, #cond);   \
        }                                                                       \
    } while (0)

/* Imprime el resumen y devuelve el código de salida del binario de prueba. */
static inline int sv_test_result(const char *suite)
{
    printf("%s: %d comprobaciones, %d fallas\n", suite, sv_test_checks, sv_test_failures);
    return sv_test_failures == 0 ? 0 : 1;
}

#endif /* SV_TEST_H */
