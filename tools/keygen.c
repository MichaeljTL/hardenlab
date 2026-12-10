/* Generador de claves de licencia válidas (issue #7).
   Se compila aparte (make keygen), no forma parte de secvault, y sirve de oráculo en las
   pruebas: implementa el algoritmo por su cuenta, sin incluir src/license.c, para que la prueba
   compare dos implementaciones. El algoritmo se documenta solo en el ground truth.

   Uso: keygen [N]   imprime N claves (por defecto 1, máximo 10000), una por línea. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <sodium.h>

#define MAX_KEYS      10000
#define PAYLOAD_CHARS 12
#define KEY_CHARS     16
#define KEY_BUF       20         /* XXXX-XXXX-XXXX-XXXX + '\0' */
#define BASE          36u
#define CHECK_MOD     (BASE * BASE * BASE * BASE)

static const char ALPHABET[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

static void make_key(char out[KEY_BUF])
{
    unsigned payload[PAYLOAD_CHARS];
    uint32_t h = 0x5EC7A17Du;
    for (uint32_t i = 0; i < PAYLOAD_CHARS; i++) {
        payload[i] = randombytes_uniform(BASE);
        h = (h * 31u + payload[i] * (i + 7u)) ^ (h >> 5);
    }
    uint32_t check = h % CHECK_MOD;

    char chars[KEY_CHARS];
    for (int i = 0; i < PAYLOAD_CHARS; i++) {
        chars[i] = ALPHABET[payload[i]];
    }
    for (int i = KEY_CHARS - 1; i >= PAYLOAD_CHARS; i--) {
        chars[i] = ALPHABET[check % BASE];
        check /= BASE;
    }
    snprintf(out, KEY_BUF, "%.4s-%.4s-%.4s-%.4s", chars, chars + 4, chars + 8, chars + 12);
}

int main(int argc, char **argv)
{
    long n = 1;
    if (argc > 2) {
        fprintf(stderr, "uso: %s [N]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        char *end = NULL;
        n = strtol(argv[1], &end, 10);
        if (end == argv[1] || *end != '\0' || n < 1 || n > MAX_KEYS) {
            fprintf(stderr, "N debe estar entre 1 y %d\n", MAX_KEYS);
            return 1;
        }
    }
    if (sodium_init() < 0) {
        return 1;
    }
    char key[KEY_BUF];
    for (long i = 0; i < n; i++) {
        make_key(key);
        printf("%s\n", key);
    }
    return 0;
}
