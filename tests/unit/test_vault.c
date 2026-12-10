/* Pruebas del módulo vault (issue #4, contrato C2). */
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "sv_test.h"
#include "vault.h"

static int is_zero(const void *p, size_t n)
{
    const unsigned char *b = p;
    for (size_t i = 0; i < n; i++) {
        if (b[i] != 0) {
            return 0;
        }
    }
    return 1;
}

/* Texto de len caracteres 'x' en buf (buf debe tener lugar para len + 1). */
static const char *repeat_x(char *buf, size_t len)
{
    memset(buf, 'x', len);
    buf[len] = '\0';
    return buf;
}

/* Llena v con sitios "s0", "s1", ... hasta n entradas. Devuelve el estado del último add. */
static sv_status fill(sv_vault *v, uint32_t n)
{
    sv_status st = SV_OK;
    char site[16];
    for (uint32_t i = 0; i < n && st == SV_OK; i++) {
        snprintf(site, sizeof site, "s%u", (unsigned)i);
        st = sv_vault_add(v, site, "usuario", "clave");
    }
    return st;
}

static void test_new_en_cero_y_free_null(void)
{
    sv_vault *v = sv_vault_new();
    SV_CHECK(v != NULL);
    if (v == NULL) {
        return;
    }
    SV_CHECK(is_zero(v, sizeof *v));
    sv_vault_free(v);
    sv_vault_free(NULL);   /* no debe fallar */
}

static void test_add_y_find(void)
{
    sv_vault *v = sv_vault_new();
    const time_t before = time(NULL);
    SV_CHECK(sv_vault_add(v, "github.com", "ana", "s3creta") == SV_OK);
    const time_t after = time(NULL);
    SV_CHECK(v->count == 1);

    const sv_entry *e = sv_vault_find(v, "github.com");
    SV_CHECK(e != NULL);
    if (e != NULL) {
        SV_CHECK(strcmp(e->user, "ana") == 0 && strcmp(e->pass, "s3creta") == 0);
        SV_CHECK(e->created_at >= (int64_t)before && e->created_at <= (int64_t)after);
        /* Los bytes que siguen al '\0' quedan en cero (C3). */
        SV_CHECK(is_zero(e->site + strlen("github.com"), SV_SITE_MAX - strlen("github.com")));
        SV_CHECK(is_zero(e->pass + strlen("s3creta"), SV_PASS_MAX - strlen("s3creta")));
    }
    SV_CHECK(sv_vault_find(v, "gitlab.com") == NULL);
    SV_CHECK(sv_vault_find(v, NULL) == NULL);
    SV_CHECK(sv_vault_find(NULL, "github.com") == NULL);
    sv_vault_free(v);
}

static void test_duplicados_y_mayusculas(void)
{
    sv_vault *v = sv_vault_new();
    SV_CHECK(sv_vault_add(v, "sitio", "u", "p") == SV_OK);
    SV_CHECK(sv_vault_add(v, "sitio", "otro", "otra") == SV_ERR_EXISTS);
    SV_CHECK(sv_vault_add(v, "Sitio", "u", "p") == SV_OK);   /* distingue mayúsculas */
    SV_CHECK(v->count == 2);
    sv_vault_free(v);
}

static void test_longitudes_en_el_limite(void)
{
    char buf[SV_PASS_MAX + 1];
    sv_vault *v = sv_vault_new();

    /* site y user: 63 bytes se aceptan, 64 no. */
    SV_CHECK(sv_vault_add(v, repeat_x(buf, SV_SITE_MAX - 1), "u", "p") == SV_OK);
    SV_CHECK(sv_vault_add(v, repeat_x(buf, SV_SITE_MAX), "u", "p") == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, "s1", repeat_x(buf, SV_USER_MAX - 1), "p") == SV_OK);
    SV_CHECK(sv_vault_add(v, "s2", repeat_x(buf, SV_USER_MAX), "p") == SV_ERR_ARG);

    /* pass: 127 bytes se aceptan, 128 no. */
    SV_CHECK(sv_vault_add(v, "s3", "u", repeat_x(buf, SV_PASS_MAX - 1)) == SV_OK);
    SV_CHECK(sv_vault_add(v, "s4", "u", repeat_x(buf, SV_PASS_MAX)) == SV_ERR_ARG);
    SV_CHECK(v->count == 3);
    sv_vault_free(v);
}

static void test_campos_vacios_nulos_o_con_control(void)
{
    sv_vault *v = sv_vault_new();
    SV_CHECK(sv_vault_add(NULL, "s", "u", "p") == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, NULL, "u", "p") == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, "s", NULL, "p") == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, "s", "u", NULL) == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, "", "u", "p") == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, "s", "", "p") == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, "s", "u", "") == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, "a\tb", "u", "p") == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, "s", "a\nb", "p") == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, "s", "u", "a\rb") == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, "s", "u", "a\x7f" "b") == SV_ERR_ARG);
    SV_CHECK(sv_vault_add(v, "s", "u", "\x1b[0m") == SV_ERR_ARG);
    SV_CHECK(v->count == 0);

    /* Los caracteres UTF-8 y los espacios no son de control. */
    SV_CHECK(sv_vault_add(v, "año nuevo", "josé", "contraseña con espacios") == SV_OK);
    sv_vault_free(v);
}

static void test_capacidad_segun_premium(void)
{
    sv_vault *v = sv_vault_new();
    SV_CHECK(sv_vault_capacity(v) == SV_FREE_MAX);
    SV_CHECK(fill(v, SV_FREE_MAX) == SV_OK);
    SV_CHECK(sv_vault_add(v, "uno-mas", "u", "p") == SV_ERR_FULL);
    SV_CHECK(v->count == SV_FREE_MAX);
    /* Un duplicado con la bóveda llena sigue siendo un duplicado. */
    SV_CHECK(sv_vault_add(v, "s0", "u", "p") == SV_ERR_EXISTS);

    v->premium = 1;
    SV_CHECK(sv_vault_capacity(v) == SV_PREMIUM_MAX);
    sv_vault_free(v);

    v = sv_vault_new();
    v->premium = 1;
    SV_CHECK(fill(v, SV_PREMIUM_MAX) == SV_OK);
    SV_CHECK(v->count == SV_PREMIUM_MAX);
    SV_CHECK(sv_vault_add(v, "uno-mas", "u", "p") == SV_ERR_FULL);
    SV_CHECK(sv_vault_capacity(NULL) == 0);
    sv_vault_free(v);
}

/* Quita `site` de una bóveda con s0..s4 y comprueba el orden que queda y el lugar liberado. */
static void check_remove(const char *site, const char *const expected[4])
{
    sv_vault *v = sv_vault_new();
    SV_CHECK(fill(v, 5) == SV_OK);
    SV_CHECK(sv_vault_remove(v, site) == SV_OK);
    SV_CHECK(v->count == 4);
    for (uint32_t i = 0; i < 4; i++) {
        SV_CHECK(strcmp(v->entries[i].site, expected[i]) == 0);
    }
    SV_CHECK(is_zero(&v->entries[4], sizeof v->entries[4]));
    SV_CHECK(sv_vault_find(v, site) == NULL);
    sv_vault_free(v);
}

static void test_remove_primera_medio_ultima(void)
{
    const char *const sin_primera[4] = {"s1", "s2", "s3", "s4"};
    const char *const sin_medio[4] = {"s0", "s1", "s3", "s4"};
    const char *const sin_ultima[4] = {"s0", "s1", "s2", "s3"};
    check_remove("s0", sin_primera);
    check_remove("s2", sin_medio);
    check_remove("s4", sin_ultima);
}

static void test_remove_errores_y_reuso(void)
{
    sv_vault *v = sv_vault_new();
    SV_CHECK(sv_vault_remove(v, "nada") == SV_ERR_NOTFOUND);
    SV_CHECK(sv_vault_remove(v, NULL) == SV_ERR_ARG);
    SV_CHECK(sv_vault_remove(NULL, "s0") == SV_ERR_ARG);

    /* Después de vaciarla, la bóveda vuelve a aceptar entradas hasta su capacidad. */
    SV_CHECK(fill(v, SV_FREE_MAX) == SV_OK);
    SV_CHECK(sv_vault_remove(v, "s3") == SV_OK);
    SV_CHECK(sv_vault_add(v, "nuevo", "u", "p") == SV_OK);
    SV_CHECK(strcmp(v->entries[SV_FREE_MAX - 1].site, "nuevo") == 0);
    SV_CHECK(sv_vault_add(v, "otro", "u", "p") == SV_ERR_FULL);
    sv_vault_free(v);
}

int main(void)
{
    if (sodium_init() < 0) {
        return 1;
    }
    test_new_en_cero_y_free_null();
    test_add_y_find();
    test_duplicados_y_mayusculas();
    test_longitudes_en_el_limite();
    test_campos_vacios_nulos_o_con_control();
    test_capacidad_segun_premium();
    test_remove_primera_medio_ultima();
    test_remove_errores_y_reuso();
    return sv_test_result("vault");
}
