/* Bóveda en memoria (contrato C2, issue #4). */
#include "vault.h"

#include <string.h>
#include <time.h>

sv_vault *sv_vault_new(void)
{
    sv_vault *v = sodium_malloc(sizeof *v);
    if (v != NULL) {
        memset(v, 0, sizeof *v);   /* sodium_malloc rellena con 0xdb, no con ceros */
    }
    return v;
}

void sv_vault_free(sv_vault *v)
{
    if (v == NULL) {
        return;
    }
    sodium_memzero(v, sizeof *v);
    sodium_free(v);
}

uint32_t sv_vault_capacity(const sv_vault *v)
{
    if (v == NULL) {
        return 0;
    }
    return v->premium ? SV_PREMIUM_MAX : SV_FREE_MAX;
}

/* Un campo es válido si no está vacío, cabe en max bytes con su '\0' y no tiene caracteres de
   control (ASCII 0x01–0x1F y 0x7F). Los bytes >= 0x80 (UTF-8) se aceptan. */
static int valid_field(const char *s, size_t max)
{
    if (s == NULL) {
        return 0;
    }
    const size_t len = strnlen(s, max);
    if (len == 0 || len >= max) {
        return 0;
    }
    for (size_t i = 0; i < len; i++) {
        const unsigned char c = (unsigned char)s[i];
        if (c < 0x20 || c == 0x7f) {
            return 0;
        }
    }
    return 1;
}

/* Índice de site en entries[0..count), o -1 si no está. Distingue mayúsculas. */
static long find_index(const sv_vault *v, const char *site)
{
    for (uint32_t i = 0; i < v->count; i++) {
        if (strcmp(v->entries[i].site, site) == 0) {
            return (long)i;
        }
    }
    return -1;
}

sv_status sv_vault_add(sv_vault *v, const char *site, const char *user, const char *pass)
{
    if (v == NULL || !valid_field(site, SV_SITE_MAX) || !valid_field(user, SV_USER_MAX) ||
        !valid_field(pass, SV_PASS_MAX)) {
        return SV_ERR_ARG;
    }
    if (find_index(v, site) >= 0) {
        return SV_ERR_EXISTS;
    }
    if (v->count >= sv_vault_capacity(v)) {
        return SV_ERR_FULL;
    }

    /* La entrada se escribe sobre un lugar en cero: los bytes tras cada '\0' quedan en cero (C3). */
    sv_entry *e = &v->entries[v->count];
    memset(e, 0, sizeof *e);
    memcpy(e->site, site, strlen(site));
    memcpy(e->user, user, strlen(user));
    memcpy(e->pass, pass, strlen(pass));
    e->created_at = (int64_t)time(NULL);
    v->count++;
    return SV_OK;
}

const sv_entry *sv_vault_find(const sv_vault *v, const char *site)
{
    if (v == NULL || site == NULL) {
        return NULL;
    }
    const long i = find_index(v, site);
    return i < 0 ? NULL : &v->entries[i];
}

sv_status sv_vault_remove(sv_vault *v, const char *site)
{
    if (v == NULL || site == NULL) {
        return SV_ERR_ARG;
    }
    const long i = find_index(v, site);
    if (i < 0) {
        return SV_ERR_NOTFOUND;
    }
    /* Compacta manteniendo el orden de inserción y borra el último lugar, que queda libre. */
    const size_t after = (size_t)(v->count - 1 - (uint32_t)i);
    memmove(&v->entries[i], &v->entries[i + 1], after * sizeof v->entries[0]);
    v->count--;
    sodium_memzero(&v->entries[v->count], sizeof v->entries[0]);
    return SV_OK;
}
