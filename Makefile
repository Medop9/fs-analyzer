# ============================================================================
# FSPA Makefile  (OWNER: Member 6)
# Layout: include/ = headers, src/ = sources, tests/ = tests, docs/ = docs
# ----------------------------------------------------------------------------
#   make        build the GTK application                -> ./fspa
#   make test   build + run ALL test suites (ASan/UBSan)
#   make demo   optional Day-1 demo backed by src/stubs.c -> ./fspa-demo
#   make clean  remove build artifacts
# ============================================================================

CC        := gcc
CFLAGS    := -std=c11 -Wall -Wextra -Wno-unused-parameter -g -O1 -Iinclude \
             $(shell pkg-config --cflags gtk+-3.0)
LDFLAGS   := $(shell pkg-config --libs gtk+-3.0) -lm
TESTFLAGS := -std=c11 -Wall -Wextra -g -O1 -Iinclude \
             -fsanitize=address,undefined

M6_SRC    := src/main.c src/gui.c src/dataset.c src/persistence.c
MOD_SRC   := src/tree.c src/queue.c src/permissions.c src/operations.c \
             src/traversal.c src/audit.c

TEST_BINS := tests/smoke_test tests/test_permissions tests/test_operations \
             tests/traversal_test tests/test_audit
ifneq ($(wildcard tests/test_tree.c),)
TEST_BINS += tests/test_tree
endif

.PHONY: all demo test clean

all: fspa

fspa: $(M6_SRC) $(MOD_SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# Optional demo: same UI wired to src/stubs.c instead of M2-M5.
fspa-demo: $(M6_SRC) src/tree.c src/queue.c src/stubs.c
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

demo: fspa-demo

test: $(TEST_BINS)
	@set -e; for t in $(TEST_BINS); do \
	  echo "== $$t =="; \
	  ./$$t; \
	done

tests/smoke_test: tests/smoke_test.c src/tree.c src/queue.c src/permissions.c \
                  src/operations.c src/traversal.c src/audit.c \
                  src/dataset.c src/persistence.c
	$(CC) $(TESTFLAGS) $^ -o $@

tests/test_permissions: tests/test_permissions.c src/permissions.c src/tree.c
	$(CC) $(TESTFLAGS) $^ -o $@

tests/test_operations: tests/test_operations.c src/operations.c src/tree.c
	$(CC) $(TESTFLAGS) $^ -o $@

tests/traversal_test: tests/traversal_test.c src/traversal.c src/queue.c src/tree.c
	$(CC) $(TESTFLAGS) $^ -o $@

tests/test_audit: tests/test_audit.c src/audit.c src/tree.c src/permissions.c
	$(CC) $(TESTFLAGS) $^ -o $@

ifneq ($(wildcard tests/test_tree.c),)
tests/test_tree: tests/test_tree.c src/tree.c
	$(CC) $(TESTFLAGS) $^ -o $@
endif

clean:
	rm -f fspa fspa-demo $(TEST_BINS) tests/test_tree tests/*.exe \
	      smoke_save.fspa audit_test.md
