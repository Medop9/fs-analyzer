# FSPA — File System Permission & Traversal Analyzer

A small C11 + GTK3 desktop application that simulates an in-memory file tree
and lets the user inspect it:

- add / delete / rename / move files and directories
- view and edit permissions (owner / group / other `rwx`), see octal and
  `ls -l`-style strings
- compute effective permissions for a user/group
- list the tree in BFS or DFS order (with node depth)
- run a read-only security audit (rules R1–R5) and export the report as
  CSV or Markdown
- generate deterministic datasets (shallow/wide, deep/narrow, random)
- save and load the simulated tree (`.fspa` text format)

Everything lives in memory in one shared `Node` tree; the program never
changes real files. Shared types and constants live in `include/common.h`;
each module declares its own public API in its module header (for example
`include/tree.h`, `include/permissions.h`, `include/traversal.h`).

## Build and run (Linux — Kali / Ubuntu)

Requirements: `gcc`, `make`, `pkg-config`, GTK3 development files.

```bash
sudo apt install build-essential pkg-config libgtk-3-dev

make            # build the real application -> ./fspa
./fspa          # start the GUI

make test       # build and run every test suite (ASan + UBSan)
make clean      # remove binaries
```

## Build and run (Windows)

**Option A — WSL2 (Ubuntu, recommended on Windows 11).** Same commands as
Linux above. Run in an Administrator PowerShell once:

```powershell
wsl --install -d Ubuntu
```

Then in the Ubuntu terminal:

```bash
sudo apt update && sudo apt install -y build-essential pkg-config libgtk-3-dev git
git clone https://github.com/Medop9/fs-analyzer.git
cd fs-analyzer
make clean && make test && make && ./fspa
```

On Windows 11 the window opens via WSLg. On Windows 10, `make test` works but
the GUI needs an X server; use Option B for the GUI.

**Option B — native MSYS2 (UCRT64, Windows 10 and 11).** Install MSYS2, open
the **MSYS2 UCRT64** terminal, and run:

```bash
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-gtk3
git clone https://github.com/Medop9/fs-analyzer.git
cd fs-analyzer
make clean
make test TESTFLAGS="-std=c11 -Wall -Wextra -g -O1 -Iinclude"
make
./fspa
```

MinGW gcc does not support AddressSanitizer/UBSan, so native Windows overrides
`TESTFLAGS` to run the same tests without sanitizers. `./fspa` opens a normal
Windows window.

## Modules and ownership

| Member | Files | Responsibility |
|---|---|---|
| M1 | `src/tree.c`, `include/tree.h` | `Node` tree storage: create/attach/detach, lookup by id/name/path, path building, count, depth |
| M2 | `src/operations.c`, `include/operations.h` | User operations: add, delete subtree, rename, move (cycle check), deep copy with fresh ids |
| M3 | `src/permissions.c`, `include/permissions.h` | Octal parsing, `rwx` formatting, effective permission resolution, set/toggle bits |
| M4 | `src/queue.c`, `src/traversal.c`, `include/queue.h`, `include/traversal.h` | Ring-buffer FIFO queue; BFS, DFS preorder/postorder; visit-list formatting |
| M5 | `src/audit.c`, `include/audit.h` | Security audit rules R1–R5, report counters, CSV/Markdown export |
| M6 | `src/main.c`, `src/gui.c`, `src/dataset.c`, `src/persistence.c`, `include/common.h`, `include/gui.h`, `include/dataset.h`, `include/persistence.h`, `Makefile` | Shared types, GTK interface, dataset generation, save/load, build/test integration |

Each member owns exactly the listed files; `include/common.h` is edited only
by M6. Every module header includes `common.h` and declares that module's
public functions and module-specific structs; `.c` files include their own
header plus the headers of modules they call. Documentation: `docs/AUDIT_RULES.md` (audit rules and fixture),
`docs/SAVE_FORMAT.md` (save and export formats), `docs/TASKS.md` (checklists).

## Audit rules (summary)

At most one finding per node, first matching rule wins:
`R5 -> R1 -> R2 -> R3 -> R4`.

| Rule | Condition | Severity |
|---|---|---|
| R5 | Sensitive name (`passwd`, `shadow`, `id_rsa`, `credentials`, `.ssh`, `*.key`) and group or other can read | CRITICAL |
| R1 | File writable by others | HIGH |
| R2 | Directory writable by others | HIGH |
| R3 | Directory without owner execute permission | MEDIUM |
| R4 | File without owner execute that others can read | LOW |

The audit is strictly read-only. Reports can be exported to
`report.csv` (7 columns: `severity,rule_id,rule,node_id,path,effective,message`)
or `report.md`. See `docs/AUDIT_RULES.md` for the full table and fixture.

## Tests

`make test` builds and runs every suite with AddressSanitizer and
UndefinedBehaviorSanitizer:

- `tests/smoke_test.c` — end-to-end contract test across all modules (M1–M6)
- `tests/test_permissions.c` — M3 unit tests (20 checks)
- `tests/test_operations.c` — M2 unit tests (37 checks)
- `tests/traversal_test.c` — M4 queue + BFS/DFS order and depth tests
- `tests/test_audit.c` — M5 rules + export tests (32 checks)
- `tests/test_tree.c` — M1 tree unit tests

`tools/bench_traversal.c` is an optional BFS vs DFS benchmark on
200 / 1000 / 5000-node trees.
