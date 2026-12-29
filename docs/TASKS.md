# FSPA — Who owns what (read this first)

Every file has **exactly one owner**. You only edit **your** files.
You may **read** anything. You may **never** edit `include/common.h` (Member 6 owns it).

---

## File ownership table

| Member | Branch | Files you own | Status today |
|---|---|---|---|
| **M1** | `member1-tree` | `src/tree.c`, `include/tree.h` | ✅ baseline works — review, harden, write `tests/test_tree.c` |
| **M2** | `member2-operations` | `src/operations.c`, `include/operations.h` | 🔲 stub — implement 5 functions |
| **M3** | `member3-permissions` | `src/permissions.c`, `include/permissions.h` | 🔲 stub — implement 10 functions |
| **M4** | `member4-traversal` | `src/traversal.c`, `src/queue.c`, `include/traversal.h`, `include/queue.h` | 🟡 queue works, BFS/DFS are stubs |
| **M5** | `member5-audit` | `src/audit.c`, `docs/AUDIT_RULES.md`, `include/audit.h` | 🔲 stub — implement 4 rules + export |
| **M6** | `member6-interface` | `src/main.c`, `src/gui.c`, `src/dataset.c`, `src/persistence.c`, `include/gui.h`, `include/dataset.h`, `include/persistence.h`, `Makefile`, `include/common.h` | ✅ UI + save/load done |

**Nobody edits another member's `.c`.** If you find a bug in someone else's file, message them.

---

## The one rule that matters

`include/common.h` contains the **shared types and constants** (`Node`,
`FSError`, limits, permission bits). Each module's public functions are
declared in **that module's own header**:

- `include/tree.h` — M1 tree functions + `fs_error_string`
- `include/operations.h` — M2 file/directory operations
- `include/permissions.h` — M3 permission functions
- `include/queue.h`, `include/traversal.h` — M4 queue + BFS/DFS functions
- `include/audit.h` — M5 audit functions
- `include/dataset.h`, `include/persistence.h`, `include/gui.h` — M6

Your job = **write the body of the functions declared in your module header**,
in your `.c` file. The comments in the header describe each function and say
`OWNER: Member N`. Each `.c` file includes its own module header plus the
headers of modules whose functions it calls.

---

## Your exact checklist

### M1 — tree.c (baseline already works!)
Functions: `tree_create_node`, `tree_free`, `tree_attach`, `tree_detach`,
`tree_find_by_id`, `tree_find_child`, `tree_find_by_path`, `tree_get_path`,
`tree_count`, `tree_depth`, `tree_print`.

Do:
- [ ] Read the 200 lines. Understand `children` array + sorted insert.
- [ ] Write `tests/test_tree.c` with at least 8 checks (create, attach duplicate → error,
      find by path, path of deep node, depth of root = 0, free with ASan).
- [ ] Run: `gcc -Iinclude -fsanitize=address,undefined tests/test_tree.c src/tree.c -o t && ./t`

### M2 — operations.c
Functions: `ops_add`, `ops_delete`, `ops_rename`, `ops_move`, `ops_copy_subtree`.

Do:
- [ ] `ops_add`: validate name (no `/`, not empty, not "." / "..", no sibling clash) → `tree_create_node` + `tree_attach`.
- [ ] `ops_delete`: `tree_count` first, `tree_detach`, `tree_free`, set `*deleted_count`. Refuse root.
- [ ] `ops_rename`: check clash against siblings **before** changing anything.
- [ ] `ops_move`: **refuse moving a dir into itself or a descendant** → return `FS_ERR_IS_DESCENDANT`.
      Walk up from destination checking for the source.
- [ ] `tests/test_operations.c` with the 10 cases (duplicate, bad name, move into grandchild, delete root…).

### M3 — permissions.c (easiest, ~120 lines, pure functions)
Functions: `perm_parse_octal`, `perm_format`, `perm_format_node`, `perm_long_string`,
`perm_octal_string`, `perm_effective`, `perm_check`, `perm_set_bits`, `perm_toggle_bit`.

Do:
- [ ] `perm_effective`: if `user == n->owner` → `perm_owner`; else if `group == n->group` → `perm_group`; else `perm_other`.
- [ ] `perm_format(5)` → `"r-x"`. `perm_format_node` → `"rwxr-x---"`.
- [ ] `tests/test_permissions.c`: 20 asserts, including `"644"` → 6,4,4 and reject `"789"`.

### M4 — traversal.c (+ queue.c already done)
Functions: `traversal_bfs`, `traversal_dfs_preorder`, `traversal_dfs_postorder`, `visit_list_format`.

Do:
- [ ] BFS with the existing `Queue`. Push root, pop → append to list → push children.
- [ ] DFS preorder (recursion or explicit stack — say which in your report).
- [ ] `tests/test_traversal.c`: on the fixture tree, assert the exact visiting order.
- [ ] `tools/bench_traversal.c`: time BFS vs DFS on 200/1000/5000 nodes, shallow vs deep.
      Put the table in your report.

### M5 — audit.c
Functions: `audit_run`, `audit_report_free`, `audit_export`, `audit_severity_string`, `audit_rule_name`.

Do:
- [ ] Implement rules R1–R5 from `docs/AUDIT_RULES.md` (table already written — review it).
- [ ] Each finding: node id, full path (`tree_get_path`), effective bits (`perm_effective`), rule, severity.
- [ ] Walk the tree — **do NOT call M4's traversal** while it's still a stub; walk children directly
      so you're never blocked (that's what M6 did for save/load).
- [ ] `audit_export` → CSV with header `severity,rule_id,rule,node_id,path,effective,message`.
- [ ] `tests/test_audit.c` with the planted fixture in `AUDIT_RULES.md` → expect exactly 6 findings.

---

## Git workflow (copy-paste, replace N with your number)

```bash
git clone https://github.com/Medop9/fs-analyzer.git
cd fs-analyzer
git checkout memberN-<yourmodule>       # e.g. member3-permissions
make test                                # must print 17/17 before you start
make && ./fspa                           # the app must open

# ... edit ONLY your own file(s) ...

git add src/<yourfile>.c
git commit -m "[M3] permissions: effective-permission core + tests"
git push
```

If `git push` asks for a password → ask Medop9 (M6) for help. Don't struggle alone.

---

## Deadlines

| When | What |
|---|---|
| **Tonight** | M1: `tree.c` reviewed + `tests/test_tree.c` pushed |
| **Day 3 night** | M2, M3, M4, M5: your `.c` complete + tests + pushed |
| **Day 4** | M6 integrates everything into `main` |
| **Day 5** | Whole team tests the app together |

Blocked or late → **message the group immediately**, not the night before the defense.
