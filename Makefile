# Makefile de HardenLab (contrato C5).
# Objetivos: L0–L5, all, dist, keygen, test, headers, doctor y clean.

CC = gcc

# Flags comunes de C1: todos los objetivos los usan.
CFLAGS_C1 := -Wall -Wextra -Werror -std=c11 -D_POSIX_C_SOURCE=200809L
SODIUM_CFLAGS := $(shell pkg-config --cflags libsodium)
SODIUM_LIBS   := $(shell pkg-config --libs libsodium)
SODIUM_STATIC := $(shell pkg-config --static --libs libsodium)

SRC     := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
DEPS    := $(HEADERS) src/strings.def

# Niveles de protección (C5). LEVELS es lo que construyen all y dist.
LEVELS   := L0 L1 L2 L3 L4 L5
L0_FLAGS := -g -O0 -DSV_LEVEL=0
L1_FLAGS := -O2 -DSV_LEVEL=1
L2_FLAGS := -O2 -DSV_LEVEL=2
L3_FLAGS := -O2 -DSV_LEVEL=3
L4_FLAGS := -O2 -DSV_LEVEL=4
L5_FLAGS := -O2 -DSV_LEVEL=5
# L5 se compila con un clang. Sin O-LLVM disponible se usa clang -O2, registrado como L5' (C5).
L5_CC    := clang
DIST_MAP := build/dist-map.txt

# Cadenas cifradas de L3 (#11). Las genera tools/obfuscate.py desde strings.def.
GEN_DIR    := build/gen
OBF_HEADER := $(GEN_DIR)/strings_obf.h

# Copia instrumentada de make test (C5): cobertura y sanitizers.
TEST_DIR     := build/test
TEST_FLAGS   := -g -O0 -DSV_LEVEL=0 --coverage -fsanitize=address,undefined \
                -fno-sanitize-recover=all -fno-omit-frame-pointer
TEST_OBJ     := $(patsubst src/%.c,$(TEST_DIR)/obj/%.o,$(SRC))
TEST_LIB_OBJ := $(filter-out $(TEST_DIR)/obj/main.o,$(TEST_OBJ))
TESTS        := $(wildcard tests/unit/test_*.c)
TEST_BINS    := $(patsubst tests/unit/%.c,$(TEST_DIR)/%,$(TESTS))
# harden.c no cuenta para la cobertura (#9). make test falla por debajo de COV_MIN.
COV_SRC      := $(filter-out src/harden.c,$(SRC))
COV_MIN      := 80

# Herramientas del issue #1, como paquete:comando ("-" si el paquete no trae un comando propio).
DOCTOR_PKGS := gcc:gcc clang:clang make:make pkg-config:pkg-config libsodium-dev:- \
               python3:python3 upx-ucl:upx checksec:checksec ghidra:ghidra radare2:r2 \
               gdb:gdb gef:gef strace:strace ltrace:ltrace binutils:readelf file:file \
               binwalk:binwalk pandoc:pandoc weasyprint:weasyprint

.PHONY: $(LEVELS) all dist keygen test headers doctor report viewer clean

# Si una etapa falla (por ejemplo strip), no queda un binario a medio procesar.
.DELETE_ON_ERROR:

all: $(LEVELS)

# Informe PDF (C8, #20). Las 9 secciones van en report/0N-*.md; pandoc (HTML) + weasyprint (PDF).
# Las figuras se toman de analysis/**/img/ (rutas relativas a la raíz del repo).
REPORT_SRC := $(sort $(wildcard report/0[0-9]-*.md))
report: report/HardenLab.pdf
report/HardenLab.pdf: report/meta.yaml $(REPORT_SRC) analysis/matrix.md
	@mkdir -p build
	pandoc report/meta.yaml $(REPORT_SRC) -t html5 --standalone --embed-resources \
	  --resource-path=.:report -o build/report.html
	weasyprint build/report.html $@

# Visor HTML autónomo de resultados (#20): matriz C7, fichas C6 y capturas en un solo archivo.
VIEWER_SRC := analysis/matrix.csv $(wildcard analysis/*/*.md) $(wildcard analysis/*/img/*.png) \
              docs/CONTRATOS.md $(REPORT_SRC) tools/build_viewer.py tools/viewer_template.html
viewer: build/viewer/index.html
build/viewer/index.html: $(VIEWER_SRC)
	python3 tools/build_viewer.py --out $@

L0: build/L0/secvault
L1: build/L1/secvault
L2: build/L2/secvault
L3: build/L3/secvault
L4: build/L4/secvault
L5: build/L5/secvault

# Cada nivel deja su BUILD-INFO.txt (C5).
BUILD_INFO = CC="$(CC)" sh tools/build_info.sh

# L0: con símbolos y debug.
build/L0/secvault: $(SRC) $(DEPS) tools/build_info.sh
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_C1) $(L0_FLAGS) $(SODIUM_CFLAGS) -Isrc $(SRC) -o $@ $(SODIUM_LIBS)
	@$(BUILD_INFO) $@ "$(CFLAGS_C1) $(L0_FLAGS)" "$(SODIUM_LIBS)" "ninguno"

# L1: optimizado y sin símbolos.
build/L1/secvault: $(SRC) $(DEPS) tools/build_info.sh
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_C1) $(L1_FLAGS) $(SODIUM_CFLAGS) -Isrc $(SRC) -o $@ $(SODIUM_LIBS)
	strip -s $@
	@$(BUILD_INFO) $@ "$(CFLAGS_C1) $(L1_FLAGS)" "$(SODIUM_LIBS)" "strip -s"

# L2: como L1, pero estático (libsodium y libc).
build/L2/secvault: $(SRC) $(DEPS) tools/build_info.sh
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_C1) $(L2_FLAGS) $(SODIUM_CFLAGS) -Isrc $(SRC) -static -o $@ $(SODIUM_STATIC)
	strip -s $@
	@$(BUILD_INFO) $@ "$(CFLAGS_C1) $(L2_FLAGS)" "-static $(SODIUM_STATIC)" "strip -s"

# El header de cadenas cifradas se regenera al cambiar strings.def o el generador (clave nueva).
$(OBF_HEADER): src/strings.def tools/obfuscate.py
	@mkdir -p $(@D)
	python3 tools/obfuscate.py src/strings.def $@

# L3: como L2 (estático, strip), con SV_LEVEL=3 y las cadenas cifradas de build/gen.
build/L3/secvault: $(SRC) $(DEPS) $(OBF_HEADER) tools/build_info.sh
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_C1) $(L3_FLAGS) $(SODIUM_CFLAGS) -Isrc -I$(GEN_DIR) $(SRC) -static -o $@ $(SODIUM_STATIC)
	strip -s $@
	@$(BUILD_INFO) $@ "$(CFLAGS_C1) $(L3_FLAGS)" "-static $(SODIUM_STATIC)" "strip -s + cadenas cifradas"

# L4: como L3, con SV_LEVEL=4 (anti-debug + checksum). Orden C5: compilar -> strip -> patch_checksum.
build/L4/secvault: $(SRC) $(DEPS) $(OBF_HEADER) tools/build_info.sh tools/patch_checksum.py
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_C1) $(L4_FLAGS) $(SODIUM_CFLAGS) -Isrc -I$(GEN_DIR) $(SRC) -static -o $@ $(SODIUM_STATIC)
	strip -s $@
	python3 tools/patch_checksum.py $@
	@$(BUILD_INFO) $@ "$(CFLAGS_C1) $(L4_FLAGS)" "-static $(SODIUM_STATIC)" "strip -s + cadenas cifradas + checksum"

# L5': clang -O2 (sin O-LLVM) + UPX. Orden C5: compilar -> strip -> patch_checksum -> upx.
# El checksum se calcula antes de empaquetar; UPX descomprime .text a su dirección original en
# memoria, así que la verificación en tiempo de ejecución sigue valiendo (C5).
build/L5/secvault: $(SRC) $(DEPS) $(OBF_HEADER) tools/build_info.sh tools/patch_checksum.py
	@mkdir -p $(@D)
	$(L5_CC) $(CFLAGS_C1) $(L5_FLAGS) $(SODIUM_CFLAGS) -Isrc -I$(GEN_DIR) $(SRC) -static -o $@ $(SODIUM_STATIC)
	strip -s $@
	python3 tools/patch_checksum.py $@
	upx --best -qq $@
	upx -t $@
	@CC="$(L5_CC)" sh tools/build_info.sh $@ "$(CFLAGS_C1) $(L5_FLAGS)" "-static $(SODIUM_STATIC)" "clang -O2 (L5', sin O-LLVM) + strip -s + checksum + upx --best"

# Copia cada nivel con su etiqueta aleatoria; la correspondencia queda en DIST_MAP (no versionado).
dist: $(LEVELS)
	@sh tools/dist.sh $(DIST_MAP) dist $(LEVELS)

# Generador de claves de licencia (#7): se compila aparte, no forma parte de secvault.
keygen: build/keygen

build/keygen: tools/keygen.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_C1) -O2 $(SODIUM_CFLAGS) $< -o $@ $(SODIUM_LIBS)

# Cada header debe compilar solo, incluido en un .c vacío (#2).
headers:
	@for h in $(notdir $(HEADERS)); do \
	    printf '#include "%s"\n' "$$h" | \
	    $(CC) $(CFLAGS_C1) -DSV_LEVEL=0 $(SODIUM_CFLAGS) -Isrc -fsyntax-only -x c - || exit 1; \
	done
	@echo "headers: los $(words $(HEADERS)) headers compilan solos"

$(TEST_DIR)/obj/%.o: src/%.c $(DEPS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_C1) $(TEST_FLAGS) $(SODIUM_CFLAGS) -Isrc -c $< -o $@

$(TEST_DIR)/secvault: $(TEST_OBJ)
	$(CC) $(TEST_FLAGS) $^ -o $@ $(SODIUM_LIBS)

$(TEST_DIR)/keygen: tools/keygen.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_C1) $(TEST_FLAGS) $(SODIUM_CFLAGS) $< -o $@ $(SODIUM_LIBS)

# -lutil: forkpty, para probar la lectura desde un TTY (#3).
# SV_TEST_KEYS: claves de keygen que usa la prueba de licencia (#7).
$(TEST_DIR)/test_%: tests/unit/test_%.c tests/sv_test.h $(TEST_LIB_OBJ)
	$(CC) $(CFLAGS_C1) $(TEST_FLAGS) $(SODIUM_CFLAGS) -Isrc -Itests \
	    -DSV_TEST_KEYS='"$(TEST_DIR)/keys.txt"' $< $(TEST_LIB_OBJ) -o $@ $(SODIUM_LIBS) -lutil

# Los sanitizers salen por defecto con 1, que es SV_ERR_ARG: un error suyo en un caso que espera 1
# pasaría por bueno. Con códigos propios, cualquier error de los sanitizers hace fallar la prueba.
test: export ASAN_OPTIONS = exitcode=86
test: export UBSAN_OPTIONS = exitcode=87:print_stacktrace=1
# cli_test.sh corre también sobre cada nivel ya construido (siempre al menos L0): el caso de
# SV_ERR_CRYPTO limita la memoria con ulimit -v, y la copia con ASan no arranca con ese límite.
# Para probar todos los niveles: make L0 L1 L2 test (lo que corre el CI).
test: headers build/L0/secvault $(TEST_DIR)/secvault $(TEST_DIR)/keygen $(TEST_BINS)
	@find $(TEST_DIR) -name '*.gcda' -delete
	@$(TEST_DIR)/keygen 100 > $(TEST_DIR)/keys.txt
	@set -e; for t in $(TEST_BINS); do $$t; done
	@test "$$($(TEST_DIR)/secvault --version)" = "secvault 1.0"
	@sh tests/cli_test.sh $(TEST_DIR)/secvault $(TEST_DIR)/keygen
	@for b in build/L*/secvault; do sh tests/cli_test.sh $$b $(TEST_DIR)/keygen || exit 1; done
	@echo "Cobertura de líneas (sin harden.c, mínimo $(COV_MIN) %):"
	@LC_ALL=C gcov -n -o $(TEST_DIR)/obj $(COV_SRC) 2>/dev/null | awk ' \
	    /^File / { f = $$2; gsub("\047", "", f) } \
	    /^Lines executed:/ && f ~ /^src\/.*\.c$$/ { \
	        split($$2, a, ":"); pct = a[2] + 0; n = $$4; \
	        printf "  %-18s %6.2f %% de %d líneas\n", f, pct, n; \
	        hit += pct * n / 100; tot += n; f = "" } \
	    END { if (tot == 0) { print "  sin datos de cobertura"; exit 1 } \
	          total = 100 * hit / tot; \
	          printf "  %-18s %6.2f %% de %d líneas\n", "total", total, tot; \
	          if (total < $(COV_MIN)) { printf "  cobertura por debajo de $(COV_MIN) %%\n"; exit 1 } }'

# Verifica las herramientas de #1 y muestra sus versiones; falla si alguna falta.
doctor:
	@grep -E '^PRETTY_NAME=' /etc/os-release | cut -d= -f2 | tr -d '"'
	@falta=0; for par in $(DOCTOR_PKGS); do \
	    pkg=$${par%%:*}; cmd=$${par#*:}; \
	    st=$$(dpkg-query -W -f='$${Status}|$${Version}' "$$pkg" 2>/dev/null || true); \
	    case "$$st" in "install ok installed|"*) ver=$${st#*|} ;; *) ver= ;; esac; \
	    if [ -z "$$ver" ] || { [ "$$cmd" != - ] && ! command -v "$$cmd" >/dev/null; }; then \
	        printf '  %-14s FALTA\n' "$$pkg"; falta=1; \
	    else \
	        printf '  %-14s %s\n' "$$pkg" "$$ver"; \
	    fi; \
	done; exit $$falta

# Conserva DIST_MAP: las letras de bin-v1 (A–D) no pueden cambiar cuando se agrega bin-v2.
clean:
	rm -rf dist $(filter-out $(DIST_MAP),$(wildcard build/*))
