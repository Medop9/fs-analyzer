# Audit rules — DRAFT for Member 5 to review (freeze on Day 2)

Owner: Member 5. Each finding stores: node id, full path, effective permissions of the
audit user, rule id, rule description, severity. Implement with `audit_run()` in
`src/audit.c`; the UI renders whatever the report contains — no rule logic in the UI.

| # | Rule | Condition | Severity | Rationale |
|---|------|-----------|----------|-----------|
| R1 | World-writable file | `type == FILE && (perm_other & 2)` | HIGH | Anyone can corrupt content |
| R2 | World-writable directory | `type == DIR && (perm_other & 2)` | HIGH | Anyone can add/remove entries (our model has no sticky bit — note it in the report) |
| R3 | Non-traversable directory | `type == DIR && !(perm_owner & 1)` | MEDIUM | Owner can't enter; traversal/edit blocked |
| R4 | File without execute bit | `type == FILE && !(perm_owner & 1)` | LOW | Operational, not security-critical |
| R5 | Sensitive name exposed | name matches `passwd, shadow, id_rsa, *.key, credentials, .ssh` AND `perm_other != 0` | CRITICAL | Credential material accessible to all |

## Test fixture (for `tests/test_audit.c`) — plant exactly these, assert count & severities

```
/                       dir  root:root   755   clean
/etc                    dir  root:root   755   clean
/etc/passwd             file root:root   644   -> R5 CRITICAL (name + other!=0)
/etc/shadow             file root:root   600   clean (name but other==0)
/home                   dir  root:root   755   clean
/home/alice             dir  alice:users 750   clean
/home/alice/id_rsa      file alice:users 640   -> R5 CRITICAL
/home/alice/notes.txt   file alice:users 640   clean
/tmp                    dir  root:root   777   -> R2 HIGH
/tmp/shared.txt         file root:root   666   -> R1 HIGH
/opt                    dir  root:root   600   -> R3 MEDIUM (no owner x)
/opt/tool.bin           file root:root   644   -> R4 LOW
```
Expected: `count == 6`, critical=2, high=2, medium=1, low=1. Also assert the audit is
**read-only** (tree_count before == after, all ids unchanged).

## Export format
See `contract/SAVE_FORMAT.md` §2. CSV header must be exactly:
`severity,rule_id,rule,node_id,path,effective,message`
