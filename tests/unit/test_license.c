/* Pruebas de la licencia Premium (issue #7, contrato C2).
   tools/keygen es el oráculo: make test escribe 100 claves suyas en SV_TEST_KEYS. */
#include <stdio.h>
#include <string.h>

#include "license.h"
#include "sv_test.h"
#include "vault.h"

#ifndef SV_TEST_KEYS
#error "SV_TEST_KEYS debe indicar el archivo de claves de keygen (lo define el Makefile)"
#endif

#define N_KEYS        100
#define KEY_LEN       19
#define CHECK_START   15     /* el último grupo de 4 es el checksum */

static const char ALPHABET[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static char g_keys[N_KEYS][KEY_LEN + 1];
static int g_nkeys;

static int is_dash_pos(size_t i)
{
    return i == 4 || i == 9 || i == 14;
}

static void load_keys(void)
{
    FILE *f = fopen(SV_TEST_KEYS, "r");
    SV_CHECK(f != NULL);
    if (f == NULL) {
        return;
    }
    char line[64];
    while (g_nkeys < N_KEYS && fgets(line, sizeof line, f) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        SV_CHECK(strlen(line) == KEY_LEN);
        memcpy(g_keys[g_nkeys++], line, KEY_LEN + 1);
    }
    fclose(f);
}

static void test_claves_de_keygen_son_validas(void)
{
    SV_CHECK(g_nkeys == N_KEYS);
    int valid = 0;
    for (int k = 0; k < g_nkeys; k++) {
        valid += sv_license_check(g_keys[k]) == SV_OK;
    }
    SV_CHECK(valid == N_KEYS);
}

static void test_formato_invalido(void)
{
    char key[KEY_LEN + 2];
    const char *good = g_keys[0];

    SV_CHECK(sv_license_check(NULL) == SV_ERR_LICENSE);
    SV_CHECK(sv_license_check("") == SV_ERR_LICENSE);

    memcpy(key, good, KEY_LEN - 1);   /* 18 caracteres */
    key[KEY_LEN - 1] = '\0';
    SV_CHECK(sv_license_check(key) == SV_ERR_LICENSE);
    snprintf(key, sizeof key, "%sA", good);   /* 20 caracteres */
    SV_CHECK(sv_license_check(key) == SV_ERR_LICENSE);

    /* Guion corrido una posición, y guion reemplazado. */
    memcpy(key, good, KEY_LEN + 1);
    key[4] = key[5];
    key[5] = '-';
    SV_CHECK(sv_license_check(key) == SV_ERR_LICENSE);
    memcpy(key, good, KEY_LEN + 1);
    key[9] = '_';
    SV_CHECK(sv_license_check(key) == SV_ERR_LICENSE);

    /* Caracteres fuera de [A-Z0-9], incluidas minúsculas y bytes UTF-8, en cada posición. */
    const char bad[] = {'a', 'z', '_', ' ', '-', '*', (char)0xC3};
    int rejected = 0;
    int tried = 0;
    for (size_t pos = 0; pos < KEY_LEN; pos++) {
        if (is_dash_pos(pos)) {
            continue;
        }
        for (size_t b = 0; b < sizeof bad; b++) {
            memcpy(key, good, KEY_LEN + 1);
            key[pos] = bad[b];
            tried++;
            rejected += sv_license_check(key) == SV_ERR_LICENSE;
        }
    }
    SV_CHECK(rejected == tried);

    /* Una clave válida escrita en minúsculas se rechaza. */
    int lowered = 0;
    for (int k = 0; k < g_nkeys && !lowered; k++) {
        memcpy(key, g_keys[k], KEY_LEN + 1);
        for (size_t i = 0; i < KEY_LEN; i++) {
            if (key[i] >= 'A' && key[i] <= 'Z') {
                key[i] = (char)(key[i] - 'A' + 'a');
                lowered = 1;
            }
        }
    }
    SV_CHECK(lowered && sv_license_check(key) == SV_ERR_LICENSE);
}

/* Todas las variantes con un carácter cambiado. Cambiar el checksum nunca puede dar una clave
   válida; cambiar el resto solo si hay una colisión, que se informa para el ground truth. */
static void test_variantes_con_un_caracter_cambiado(void)
{
    char key[KEY_LEN + 1];
    int variants = 0;
    int check_accepted = 0;
    int collisions = 0;
    for (int k = 0; k < g_nkeys; k++) {
        for (size_t pos = 0; pos < KEY_LEN; pos++) {
            if (is_dash_pos(pos)) {
                continue;
            }
            for (const char *c = ALPHABET; *c != '\0'; c++) {
                if (*c == g_keys[k][pos]) {
                    continue;
                }
                memcpy(key, g_keys[k], KEY_LEN + 1);
                key[pos] = *c;
                variants++;
                if (sv_license_check(key) != SV_OK) {
                    continue;
                }
                if (pos >= CHECK_START) {
                    check_accepted++;
                } else {
                    collisions++;
                    printf("license: colisión %s -> %s\n", g_keys[k], key);
                }
            }
        }
    }
    SV_CHECK(variants == g_nkeys * 16 * 35);
    SV_CHECK(check_accepted == 0);
    printf("license: %d variantes con un carácter cambiado, %d colisiones\n", variants, collisions);
}

static void test_activate(void)
{
    sv_vault *v = sv_vault_new();
    char bad[KEY_LEN + 1];
    memcpy(bad, g_keys[0], KEY_LEN + 1);
    bad[KEY_LEN - 1] = bad[KEY_LEN - 1] == 'A' ? 'B' : 'A';   /* checksum alterado */

    SV_CHECK(sv_license_activate(v, bad) == SV_ERR_LICENSE && v->premium == 0);
    SV_CHECK(sv_license_activate(v, NULL) == SV_ERR_LICENSE && v->premium == 0);
    SV_CHECK(sv_license_activate(v, g_keys[0]) == SV_OK && v->premium == 1);
    /* Una clave inválida tampoco quita premium. */
    SV_CHECK(sv_license_activate(v, bad) == SV_ERR_LICENSE && v->premium == 1);
    SV_CHECK(sv_license_activate(v, g_keys[1]) == SV_OK && v->premium == 1);
    SV_CHECK(sv_license_activate(NULL, g_keys[0]) == SV_ERR_ARG);
    SV_CHECK(v->count == 0);   /* activate no toca las entradas */
    sv_vault_free(v);
}

int main(void)
{
    if (sodium_init() < 0) {
        return 1;
    }
    load_keys();
    test_claves_de_keygen_son_validas();
    test_formato_invalido();
    test_variantes_con_un_caracter_cambiado();
    test_activate();
    return sv_test_result("license");
}
