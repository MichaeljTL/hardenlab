/* Licencia Premium (contrato C2, issue #7). El algoritmo se documenta solo en el ground truth. */
#include "license.h"

#include <string.h>

#define KEY_LEN        19        /* XXXX-XXXX-XXXX-XXXX */
#define KEY_GROUP      4
#define KEY_CHARS      16        /* sin guiones */
#define PAYLOAD_CHARS  12
#define KEY_BASE       36u       /* 0-9 y A-Z */
#define CHECK_MOD      (KEY_BASE * KEY_BASE * KEY_BASE * KEY_BASE)
#define CHECK_SEED     0x5EC7A17Du
#define CHECK_MUL      31u
#define CHECK_WEIGHT   7u
#define CHECK_SHIFT    5

/* Valor de un carácter en base 36, o -1 si no está en [0-9A-Z]. */
static int char_value(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'Z') {
        return c - 'A' + 10;
    }
    return -1;
}

/* Comprueba el formato y deja en v los 16 valores sin guiones. Devuelve 0 si no es válido. */
static int parse_key(const char *key, unsigned v[KEY_CHARS])
{
    if (key == NULL || strnlen(key, KEY_LEN + 1) != KEY_LEN) {
        return 0;
    }
    size_t n = 0;
    for (size_t i = 0; i < KEY_LEN; i++) {
        const int is_dash_pos = (i + 1) % (KEY_GROUP + 1) == 0;
        if (is_dash_pos) {
            if (key[i] != '-') {
                return 0;
            }
            continue;
        }
        const int value = char_value(key[i]);
        if (value < 0) {
            return 0;
        }
        v[n++] = (unsigned)value;
    }
    return 1;
}

static uint32_t checksum(const unsigned payload[PAYLOAD_CHARS])
{
    uint32_t h = CHECK_SEED;
    for (uint32_t i = 0; i < PAYLOAD_CHARS; i++) {
        h = (h * CHECK_MUL + payload[i] * (i + CHECK_WEIGHT)) ^ (h >> CHECK_SHIFT);
    }
    return h % CHECK_MOD;
}

sv_status sv_license_check(const char *key)
{
    unsigned v[KEY_CHARS];
    if (!parse_key(key, v)) {
        return SV_ERR_LICENSE;
    }
    uint32_t given = 0;
    for (size_t i = PAYLOAD_CHARS; i < KEY_CHARS; i++) {
        given = given * KEY_BASE + v[i];
    }
    return given == checksum(v) ? SV_OK : SV_ERR_LICENSE;
}

sv_status sv_license_activate(sv_vault *v, const char *key)
{
    if (v == NULL) {
        return SV_ERR_ARG;
    }
    const sv_status st = sv_license_check(key);
    if (st == SV_OK) {
        v->premium = 1;
    }
    return st;
}
