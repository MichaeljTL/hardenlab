/* CLI de SecVault (contrato C4). Versión mínima del issue #2: arranque y --version.
   Los 8 comandos llegan con el issue #8. */
#include <stdio.h>
#include <string.h>

#include "harden.h"
#include "sv_common.h"
#include "sv_strings.h"

int main(int argc, char **argv)
{
    /* Orden de arranque fijo (C4). */
    if (sodium_init() < 0) {
        return SV_ERR_CRYPTO;
    }
    sv_harden_init();
    if (sv_integrity_ok() == 0) {
        return SV_ERR_TAMPER;   /* sin mensaje explicativo (C2) */
    }

    if (argc == 2 && strcmp(argv[1], SV_STR(ARG_VERSION)) == 0) {
        printf("%s\n", SV_STR(MSG_VERSION));
        return SV_OK;
    }

    fprintf(stderr, "%s\n", SV_STR(MSG_USAGE));
    return SV_ERR_ARG;
}
