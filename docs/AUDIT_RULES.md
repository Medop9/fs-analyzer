
# Security Audit Rules — M5

Owner: Member 5.

Each finding stores:
- Node ID
- Full absolute path
- Effective permissions of the audit user
- Rule ID and description
- Severity and message

The audit is read-only. It must never modify the filesystem tree.

## Rules

| Rule | Condition | Severity | Rationale |
|---|---|---|---|
| R5 | Sensitive name AND group or other has read permission | CRITICAL | Sensitive information may be exposed |
| R1 | `NODE_FILE && (perm_other & PERM_WRITE)` | HIGH | Anyone can modify file content |
| R2 | `NODE_DIR && (perm_other & PERM_WRITE)` | HIGH | Anyone can add or remove entries. The model has no sticky bit |
| R3 | `NODE_DIR && !(perm_owner & PERM_EXEC)` | MEDIUM | Owner cannot traverse the directory |
| R4 | `NODE_FILE && !(perm_owner & PERM_EXEC) && (perm_other & PERM_READ)` | LOW | World-readable file without owner execute permission |

### R5 sensitive names

A node is sensitive when its basename is:
- `passwd`
- `shadow`
- `id_rsa`
- `credentials`
- `.ssh`
- Or ends with `.key`

The sensitive name must also satisfy:

`(perm_group & PERM_READ) || (perm_other & PERM_READ)`

## Rule priority

At most one finding per node.

Check rules in this exact order:

`R5 -> R1 -> R2 -> R3 -> R4`

The first matching rule wins.

## Test fixture

Create exactly these 12 nodes:

```text
/                       dir  root:root    755   clean
/etc                    dir  root:root    755   clean
/etc/passwd             file root:root    644   -> R5 CRITICAL
/etc/shadow             file root:root    600   clean
/home                   dir  root:root    755   clean
/home/alice             dir  alice:users  750   clean
/home/alice/id_rsa      file alice:users  640   -> R5 CRITICAL
/home/alice/notes.txt   file alice:users  640   clean
/tmp                    dir  root:root    777   -> R2 HIGH
/tmp/shared.txt         file root:root    666   -> R1 HIGH
/opt                    dir  root:root    600   -> R3 MEDIUM
/opt/tool.bin           file root:root    644   -> R4 LOW
```

Expected results:

- Total findings: 6
- CRITICAL: 2
- HIGH: 2
- MEDIUM: 1
- LOW: 1
- INFO: 0

The audit must be read-only:
- `tree_count()` before and after must be identical.
- All node IDs and node properties must remain unchanged.

## Export format

### CSV

The header must be exactly:

`severity,rule_id,rule,node_id,path,effective,message`

Each finding produces one row with exactly 7 columns.

- Quote fields containing commas or double quotes.
- Escape embedded double quotes by doubling them.
- Format effective permissions using `perm_format()`.
- Add totals at the end as a comment line beginning with `# totals:`.

### Markdown

The report must contain:

- Title: `# FSPA Security Audit Report`
- Audit user, group and generation date
- A findings table
- Severity totals

## Error handling

- Invalid report or filepath: `FS_ERR_INVALID`
- Unsupported extension: `FS_ERR_INVALID`
- File open or write failure: `FS_ERR_IO`
- `audit_report_free(NULL)` must be safe.
- Findings storage starts at capacity 16 and doubles when needed.
