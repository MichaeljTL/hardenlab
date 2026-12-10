/* Persistencia cifrada en archivos .svlt (contratos C2 y C3). */
#ifndef SV_STORAGE_H
#define SV_STORAGE_H

#include "sv_common.h"
#include "vault.h"

sv_status sv_storage_create(const char *path, const char *master); /* SV_ERR_EXISTS si ya existe */
sv_status sv_storage_load(const char *path, const char *master, sv_vault *out);
sv_status sv_storage_save(const char *path, const char *master, const sv_vault *v);

#endif /* SV_STORAGE_H */
