/* Tipos y constantes comunes de SecVault (contrato C1). */
#ifndef SV_COMMON_H
#define SV_COMMON_H

#include <stddef.h>
#include <stdint.h>

#include <sodium.h>

/* Nivel de protección del build (C5). El Makefile lo fija con -DSV_LEVEL=<n>. */
#ifndef SV_LEVEL
#define SV_LEVEL 0
#endif

/* Todo módulo devuelve sv_status; main.c lo usa como código de salida del proceso. */
typedef enum {
    SV_OK           = 0,
    SV_ERR_ARG      = 1,   /* argumento inválido o fuera de rango; también error de uso del CLI */
    SV_ERR_IO       = 2,   /* error de lectura/escritura de archivo */
    SV_ERR_FORMAT   = 3,   /* archivo .svlt mal formado o versión desconocida */
    SV_ERR_AUTH     = 4,   /* contraseña maestra incorrecta o archivo alterado (falla el tag AEAD) */
    SV_ERR_CRYPTO   = 5,   /* fallo interno de libsodium (incluye sodium_init) */
    SV_ERR_FULL     = 6,   /* bóveda llena (límite free o premium) */
    SV_ERR_NOTFOUND = 7,   /* sitio no existe */
    SV_ERR_EXISTS   = 8,   /* sitio o archivo ya existe */
    SV_ERR_LICENSE  = 9,   /* clave de licencia inválida */
    SV_ERR_TAMPER   = 10   /* depurador o modificación detectados (solo L4+) */
} sv_status;

#define SV_SITE_MAX     64     /* bytes, incluye '\0' */
#define SV_USER_MAX     64
#define SV_PASS_MAX     128    /* también es el límite de la contraseña maestra */
#define SV_FREE_MAX     10     /* entradas sin licencia */
#define SV_PREMIUM_MAX  128    /* entradas con licencia */
#define SV_KEY_LEN      32     /* crypto_aead_xchacha20poly1305_ietf_KEYBYTES */
#define SV_SALT_LEN     16     /* crypto_pwhash_SALTBYTES */
#define SV_NONCE_LEN    24     /* crypto_aead_xchacha20poly1305_ietf_NPUBBYTES */

/* Parámetros de kdf_id = 1 (Argon2id). Valores fijos, no las macros de libsodium,
   para que un cambio de versión de la biblioteca no vuelva ilegibles los archivos. */
#define SV_KDF_OPSLIMIT 2ULL           /* = OPSLIMIT_INTERACTIVE */
#define SV_KDF_MEMLIMIT 67108864UL     /* 64 MiB = MEMLIMIT_INTERACTIVE */

/* Los tamaños de C1 deben coincidir con los de libsodium: si no, el formato .svlt (C3) se rompe. */
_Static_assert(SV_KEY_LEN == crypto_aead_xchacha20poly1305_ietf_KEYBYTES,
               "SV_KEY_LEN no coincide con la clave de XChaCha20-Poly1305");
_Static_assert(SV_SALT_LEN == crypto_pwhash_SALTBYTES,
               "SV_SALT_LEN no coincide con crypto_pwhash_SALTBYTES");
_Static_assert(SV_NONCE_LEN == crypto_aead_xchacha20poly1305_ietf_NPUBBYTES,
               "SV_NONCE_LEN no coincide con el nonce de XChaCha20-Poly1305");

#endif /* SV_COMMON_H */
