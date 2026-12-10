# Makefile de HardenLab (contrato C5).
# Objetivos: L0, keygen, test, headers, doctor y clean. L1–L5 y dist llegan con #10–#13.

CC = gcc

# Flags comunes de C1: todos los objetivos los usan.
CFLAGS_C1 := -Wall -Wextra -Werror -std=c11 -D_POSIX_C_SOURCE=200809L
SODIUM_CFLAGS := $(shell pkg-config --cflags libsodium)
SODIUM_LIBS   := $(shell pkg-config --libs libsodium)

SRC     := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
DEPS    := $(HEADERS) src/strings.def

L0_FLAGS := -g -O0 -DSV_LEVEL=0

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
               binwalk:binwalk pandoc:pandoc

.PHONY: L0 keygen test headers doctor clean

L0: build/L0/secvault

build/L0/secvault: $(SRC) $(DEPS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS_C1) $(L0_FLAGS) $(SODIUM_CFLAGS) -Isrc $(SRC) -o $@ $(SODIUM_LIBS)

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
# cli_test.sh corre también sobre L0: el caso de SV_ERR_CRYPTO limita la memoria con ulimit -v,
# y la copia con ASan no arranca con ese límite.
test: headers build/L0/secvault $(TEST_DIR)/secvault $(TEST_DIR)/keygen $(TEST_BINS)
	@find $(TEST_DIR) -name '*.gcda' -delete
	@$(TEST_DIR)/keygen 100 > $(TEST_DIR)/keys.txt
	@set -e; for t in $(TEST_BINS); do $$t; done
	@test "$$($(TEST_DIR)/secvault --version)" = "secvault 1.0"
	@sh tests/cli_test.sh $(TEST_DIR)/secvault $(TEST_DIR)/keygen
	@sh tests/cli_test.sh build/L0/secvault $(TEST_DIR)/keygen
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

clean:
	rm -rf build
