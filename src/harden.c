/* Protecciones de L4+ (contrato C2). Hasta el issue #12 son funciones vacías. */
#include "harden.h"

#include "sv_common.h"

#if SV_LEVEL >= 4
/* Evita un L4 sin protecciones reales. */
#error "El anti-debug y el checksum de L4 llegan con el issue #12"
#endif

void sv_harden_init(void)
{
}

int sv_integrity_ok(void)
{
    return 1;
}
