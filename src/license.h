/* Licencia Premium (contrato C2). El algoritmo se documenta solo en el ground truth. */
#ifndef SV_LICENSE_H
#define SV_LICENSE_H

#include "sv_common.h"
#include "vault.h"

/* Formato: XXXX-XXXX-XXXX-XXXX, caracteres [A-Z0-9]. */
sv_status sv_license_check(const char *key);               /* SV_OK o SV_ERR_LICENSE */
sv_status sv_license_activate(sv_vault *v, const char *key); /* pone premium = 1 si la clave es válida */

#endif /* SV_LICENSE_H */
