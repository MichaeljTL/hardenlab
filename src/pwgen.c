/* Generador de contraseñas (contrato C2, issue #6). */
#include "pwgen.h"

#include <string.h>

#define PW_MIN_LEN 8
#define PW_MAX_LEN (SV_PASS_MAX - 1)

/* Clases de caracteres, en el orden de los bits de SV_PW_*. */
static const struct {
    unsigned    flag;
    const char *chars;
} PW_CLASSES[] = {
    {SV_PW_LOWER, "abcdefghijklmnopqrstuvwxyz"},
    {SV_PW_UPPER, "ABCDEFGHIJKLMNOPQRSTUVWXYZ"},
    {SV_PW_DIGIT, "0123456789"},
    {SV_PW_SYMBOL, SV_PW_SYMBOLS},
};
#define PW_CLASS_COUNT (sizeof PW_CLASSES / sizeof PW_CLASSES[0])

/* Lugar para la unión de todas las clases. */
#define PW_ALPHABET_MAX (26 + 26 + 10 + sizeof SV_PW_SYMBOLS)

/* Índice uniforme en [0, n), sin sesgo de módulo. */
static size_t uniform(size_t n)
{
    return (size_t)randombytes_uniform((uint32_t)n);
}

sv_status sv_pwgen(char *out, size_t len, unsigned flags)
{
    if (out == NULL || len < PW_MIN_LEN || len > PW_MAX_LEN || flags == 0 ||
        (flags & ~SV_PW_ALL) != 0) {
        return SV_ERR_ARG;
    }

    /* Un carácter de cada clase pedida, y el alfabeto unión para el resto. */
    char alphabet[PW_ALPHABET_MAX];
    size_t alphabet_len = 0;
    size_t pos = 0;
    for (size_t c = 0; c < PW_CLASS_COUNT; c++) {
        if ((flags & PW_CLASSES[c].flag) == 0) {
            continue;
        }
        const size_t n = strlen(PW_CLASSES[c].chars);
        out[pos++] = PW_CLASSES[c].chars[uniform(n)];
        memcpy(alphabet + alphabet_len, PW_CLASSES[c].chars, n);
        alphabet_len += n;
    }
    while (pos < len) {
        out[pos++] = alphabet[uniform(alphabet_len)];
    }

    /* Fisher-Yates: los caracteres obligatorios no quedan siempre al principio. */
    for (size_t i = len - 1; i > 0; i--) {
        const size_t j = uniform(i + 1);
        const char tmp = out[i];
        out[i] = out[j];
        out[j] = tmp;
    }
    out[len] = '\0';
    return SV_OK;
}
