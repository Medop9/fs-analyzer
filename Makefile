# ============================================================================
# FSPA Makefile  (OWNER: Member 6)
# Layout matches the team plan: flat sources, one .c + .h per module.
# ----------------------------------------------------------------------------
#   make        real app (module .c files; M2..M5 are stubs until delivered)
#   make demo   interactive build: M2..M5 from stubs.c -> run ./fspa-demo
#   make test   contract smoke test (no GTK needed)
#   make clean
# ============================================================================
CC       := gcc
CFLAGS   := -std=c11 -Wall -Wextra -Wno-unused-parameter -g -O1 \
            $(shell pkg-config --cflags gtk+-3.0)
LDFLAGS  := $(shell pkg-config --libs gtk+-3.0) -lm

M6_SRC   := main.c gui.c dataset.c persistence.c
MOD_SRC  := tree.c queue.c permissions.c operations.c traversal.c audit.c

.PHONY: all demo test clean

all: fspa

# real app
fspa: $(M6_SRC) $(MOD_SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# demo: working stand-ins so M6 is never blocked
fspa-demo: $(M6_SRC) tree.c queue.c stubs.c
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

demo: fspa-demo

# contract test — no GTK, ASan clean
test: tests/smoke_test
	./tests/smoke_test

tests/smoke_test: tests/smoke_test.c tree.c queue.c permissions.c operations.c \
                  traversal.c audit.c
	$(CC) -std=c11 -Wall -Wextra -g -O1 -Isrc -I. -fsanitize=address,undefined \
	      $^ -o $@

clean:
	rm -f fspa fspa-demo tests/smoke_test
