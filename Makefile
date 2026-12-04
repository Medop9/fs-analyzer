# ============================================================================
# FSPA Makefile  (OWNER: Member 6)
# Layout: include/ = headers, src/ = sources, tests/ = tests, docs/ = docs
# ----------------------------------------------------------------------------
#   make        real app (module .c are stubs until teammates deliver)
#   make demo   interactive build: M2..M5 from src/stubs.c -> ./fspa-demo
#   make test   contract smoke test (no GTK needed)
#   make clean
# ============================================================================
CC       := gcc
CFLAGS   := -std=c11 -Wall -Wextra -Wno-unused-parameter -g -O1 -Iinclude \
            $(shell pkg-config --cflags gtk+-3.0)
LDFLAGS  := $(shell pkg-config --libs gtk+-3.0) -lm

M6_SRC   := src/main.c src/gui.c src/dataset.c src/persistence.c
MOD_SRC  := src/tree.c src/queue.c src/permissions.c src/operations.c \
            src/traversal.c src/audit.c

.PHONY: all demo test clean

all: fspa

fspa: $(M6_SRC) $(MOD_SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

fspa-demo: $(M6_SRC) src/tree.c src/queue.c src/stubs.c
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

demo: fspa-demo

test: tests/smoke_test
	./tests/smoke_test

tests/smoke_test: tests/smoke_test.c src/tree.c src/queue.c src/permissions.c \
                  src/operations.c src/traversal.c src/audit.c
	$(CC) -std=c11 -Wall -Wextra -g -O1 -Iinclude -fsanitize=address,undefined \
	      $^ -o $@

clean:
	rm -f fspa fspa-demo tests/smoke_test
