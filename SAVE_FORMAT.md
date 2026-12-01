# SAVE_FORMAT.md — simulation save file (owner: Member 6)

Status: **frozen on Day 1**, same rules as `common.h` (change = team vote).

## 1. Save file (`.fspa` or `.txt`)

Plain text, UTF-8, one node per line. Lines starting with `#` are comments.
Fields separated by `|`. Order: **BFS order of the tree** so that a parent
always appears before its children (loading is then a single pass).

```
# FSPA save v1
# path|type|owner|group|po|pg|pw|size
/home|dir|root|root|7|5|5|0
/etc|dir|root|root|7|5|5|0
/home/alice|dir|alice|users|7|5|0|0
/home/bob|dir|bob|users|7|7|0|0
/etc/passwd|file|root|root|6|4|4|1024
/home/alice/notes.txt|file|alice|users|6|4|0|2048
```

Rules:

- `path` is absolute and starts with `/`; the first meaningful line MUST be
  the root `/`.
- `type` is literally `dir` or `file`.
- `po`, `pg`, `pw` are `perm_owner`, `perm_group`, `perm_other`: 0–7.
- `size` is bytes (0 for directories).
- Names may contain spaces; they may not contain `|` or `/` (enforced by M2).
- Escaping: not needed with the rules above — document that in the README.

## 2. Audit report export — CSV (`-rwx---------` style fields)

`audit_export()` chooses format by extension.

**`.csv`** (RFC-4180 style, first line header, always these columns):

```csv
severity,rule_id,rule,node_id,path,effective,message
CRITICAL,R5,Sensitive name exposed,/etc/passwd,rw-r--r--,World-readable credential-like file
HIGH,R1,World-writable file,/home/bob/tmp.txt,rw-rw-rw-,File is writable by everyone
```

**`.md`** (human-readable summary):

```markdown
# FSPA Security Audit Report
- Tree: 5,000 nodes scanned
- Audit user: alice (users) — 14 November 2026 21:40

| Severity | Rule | Path | Effective | Message |
|----------|------|------|-----------|---------|
| CRITICAL | R5   | /etc/passwd | rw-r--r-- | ... |
```

**Totals footer** in both formats: counts per severity.

## 3. Datasets

Datasets are generated **in memory** (no file required). If a team member
wants to persist one for tests, use the normal save file above — do not
invent a second format.
