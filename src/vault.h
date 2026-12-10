/* Bóveda en memoria (contrato C2). */
#ifndef SV_VAULT_H
#define SV_VAULT_H

#include <stdint.h>

#include "sv_common.h"

typedef struct {
    char    site[SV_SITE_MAX];
    char    user[SV_USER_MAX];
    char    pass[SV_PASS_MAX];
    int64_t created_at;          /* epoch UTC, segundos */
} sv_entry;                       /* 264 bytes */

/* El formato .svlt (C3) serializa cada entrada en 264 bytes. */
_Static_assert(sizeof(sv_entry) == 264, "sv_entry debe medir 264 bytes (C3)");

typedef struct {
    uint32_t count;
    uint8_t  premium;            /* 0 = free, 1 = premium */
    sv_entry entries[SV_PREMIUM_MAX];
} sv_vault;

sv_vault       *sv_vault_new(void);                 /* sodium_malloc y en cero; NULL si falla */
void            sv_vault_free(sv_vault *v);         /* sodium_memzero + sodium_free; acepta NULL */
sv_status       sv_vault_add(sv_vault *v, const char *site, const char *user, const char *pass);
const sv_entry *sv_vault_find(const sv_vault *v, const char *site);   /* NULL si no existe */
sv_status       sv_vault_remove(sv_vault *v, const char *site);
uint32_t        sv_vault_capacity(const sv_vault *v); /* SV_FREE_MAX o SV_PREMIUM_MAX */

#endif /* SV_VAULT_H */
