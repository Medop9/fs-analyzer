# Message to send the group chat — Day 1

> Copy, edit names, send. It closes three questions in one shot:
> what to build against, what to do today, and what NOT to touch.

---

**Team — before anyone writes code, here is the workspace. Reply 👍 when `make test` passes on your machine (5 min).**

Repo (I created it): `<https://github.com/YOURNAME/fs-analyzer>`
Branches to create: `member1-tree`, `member2-operations`, `member3-permissions`,
`member4-traversal`, `member5-audit`, `member6-interface`.

**1. `include/common.h` holds the shared types — frozen as of tonight.**
It contains the `Node` struct, error codes and shared constants. Each module's
function signatures live in that module's own header (`include/tree.h`,
`include/operations.h`, `include/permissions.h`, `include/queue.h`,
`include/traversal.h`, `include/audit.h`, ...), marked `OWNER: Member N`.
Read `common.h` and your module header, then fill in your `.c` file with
exactly those signatures. If you need a change, message here first.
Nobody edits `common.h` without M6.

**2. Your files — nobody else touches them:**

| Who | Owns |
|---|---|
| M1 | `src/tree.c` (a working baseline is committed — review it, extend it, add `tests/`) |
| M2 | `src/operations.c` |
| M3 | `src/permissions.c` |
| M4 | `src/traversal.c` + `src/queue.c` (queue baseline is committed and working) |
| M5 | `src/audit.c` (rules table is in `docs/AUDIT_RULES.md` — review it) |
| M6 | `src/main.c`, `src/dataset.c`, `src/storage.c`, `Makefile` (me) |

**3. Today (Day 1) everyone does exactly this:**
```bash
git clone <repo> && cd fs-analyzer
sudo apt install build-essential libgtk-3-dev pkg-config    # already done? skip
make test        # must print: passed: 17 failed: 0
make demo && ./build/fspa-demo   # the UI skeleton opens (mine, but yours must run too)
git checkout -b memberN-<module>
```
Then read `common.h` and your module header top to bottom and write your 3 questions here.

**4. The rules that save our week:**
- Each `.c` file has one owner. Pull requests only touch your own files + your tests.
- Every function returns `FSError`; never exit() or printf-debug in the UI path.
- `make test` green before you open a PR. PR title: `[M3] permissions: core + tests`.
- Push every evening even if unfinished (`wip:` commit message). No Day-6 surprises.
- Standup 21:00, 10 minutes: done / next / blocked.

**5. Deliverable per member (graded):** your `.c/.h`, a short doc of your functions,
test output or screenshots proving it works, and a known-bugs list. Put it in
`docs/M<N>_report.md` — I'll assemble the final report from these on Day 7.

Deadlines: M1 real tree merged by **Day 2 night** (everyone depends on it), all modules
tested by **Day 3 night**, integration complete **Day 4**, full app **Day 5**.
If you're blocked or late: message here *immediately*, not on Day 6.
