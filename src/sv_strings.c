/* Cadenas de usuario: literal plano en L0–L2, descifrado en tiempo de ejecución en L3+ (C4). */
#include "sv_strings.h"

#include "sv_common.h"

#if SV_LEVEL >= 3
/* L3+: las cadenas van cifradas en strings_obf.h (tools/obfuscate.py) y no aparecen en claro en
   el binario. Cada una se descifra una sola vez y se guarda; el puntero vale hasta el fin del
   programa (C4). El esquema se describe solo en el ground truth de la etapa 4. */
#include <stdlib.h>

#include "strings_obf.h"

_Static_assert(sizeof(sv_obf_table) / sizeof(sv_obf_table[0]) == SV_STR_COUNT,
               "strings_obf.h está desincronizado con strings.def");

static const char *sv_cache[SV_STR_COUNT];

const char *SV_STR(sv_str_id id)
{
    if ((unsigned)id >= (unsigned)SV_STR_COUNT) {
        return "";
    }
    if (sv_cache[id] != NULL) {
        return sv_cache[id];
    }
    unsigned len = sv_obf_table[id].len;
    unsigned inicio = (unsigned)id * 17u % SV_OBF_KEYLEN;
    char *buf = malloc((size_t)len + 1u);
    if (buf == NULL) {
        return "";
    }
    for (unsigned j = 0; j < len; j++) {
        buf[j] = (char)(sv_obf_table[id].data[j] ^ sv_obf_key[(inicio + j) % SV_OBF_KEYLEN]);
    }
    buf[len] = '\0';
    sv_cache[id] = buf;
    return sv_cache[id];
}

#else /* L0–L2: literal plano. */

static const char *const sv_str_table[SV_STR_COUNT] = {
#define SV_S(id, s) [id] = s,
#include "strings.def"
#undef SV_S
};

const char *SV_STR(sv_str_id id)
{
    if ((unsigned)id >= (unsigned)SV_STR_COUNT) {
        return "";
    }
    return sv_str_table[id];
}

#endif
