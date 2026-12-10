/* Pruebas de SV_STR en modo plano (issue #2, contrato C4). */
#include <string.h>

#include "sv_strings.h"
#include "sv_test.h"

static void test_devuelve_el_literal(void)
{
    SV_CHECK(strcmp(SV_STR(MSG_VERSION), "secvault 1.0") == 0);
    SV_CHECK(strcmp(SV_STR(MSG_AUTH_FAIL), "Contraseña incorrecta o archivo dañado") == 0);
    SV_CHECK(strcmp(SV_STR(ARG_VERSION), "--version") == 0);
}

static void test_todas_las_cadenas_existen(void)
{
    for (int id = 0; id < SV_STR_COUNT; id++) {
        const char *s = SV_STR((sv_str_id)id);
        SV_CHECK(s != NULL && s[0] != '\0');
    }
}

static void test_id_fuera_de_rango_devuelve_vacio(void)
{
    SV_CHECK(strcmp(SV_STR(SV_STR_COUNT), "") == 0);
    SV_CHECK(strcmp(SV_STR((sv_str_id)-1), "") == 0);
}

int main(void)
{
    test_devuelve_el_literal();
    test_todas_las_cadenas_existen();
    test_id_fuera_de_rango_devuelve_vacio();
    return sv_test_result("strings");
}
