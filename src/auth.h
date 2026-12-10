/* Contraseña maestra y derivación de clave (contrato C2). */
#ifndef SV_AUTH_H
#define SV_AUTH_H

#include <stddef.h>
#include <stdint.h>

#include "sv_common.h"

/* Argon2id (crypto_pwhash, ALG_ARGON2ID13) con SV_KDF_OPSLIMIT / SV_KDF_MEMLIMIT. */
sv_status sv_derive_key(const char *master, const uint8_t salt[SV_SALT_LEN],
                        uint8_t key_out[SV_KEY_LEN]);   /* key_out: memoria de sodium_malloc */

/* Lee un secreto. from_stdin == 0: del TTY sin eco, con el prompt en stderr, y restaura el eco
   al terminar. from_stdin != 0: una línea de stdin, sin prompt. Quita '\n' y '\r' finales.
   Línea vacía o de más de cap-1 bytes → SV_ERR_ARG; EOF antes de leer → SV_ERR_IO. */
sv_status sv_read_secret(const char *prompt, int from_stdin, char *out, size_t cap);

#endif /* SV_AUTH_H */
