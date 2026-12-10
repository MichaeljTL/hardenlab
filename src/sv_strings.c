/* Cadenas de usuario en modo plano (L0–L2, contrato C4). */
#include "sv_strings.h"

#include "sv_common.h"

#if SV_LEVEL >= 3
/* Evita un L3 que parezca ofuscado pero lleve las cadenas en claro. */
#error "La ofuscación de cadenas de L3 llega con el issue #11 (tools/obfuscate.py)"
#endif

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
