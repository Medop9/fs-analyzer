# What to do NOW — Member 6, Day 1

Do these **in order**. Total time: ~1 hour, most of it waiting for git pushes.
Everything you need is in this folder (5 files already compile; see below).

---

## STEP 0 — Check your GTK install actually works (1 min)

```bash
pkg-config --modversion gtk+-3.0
```

- Prints something like `3.24.38` → ✅ continue.
- Prints an error → **stop**, fix this first:
  ```bash
  sudo apt install --reinstall libgtk-3-dev pkg-config build-essential
  ```
  No install → nothing else matters today. This is a Day-1 problem, not a Day-5 problem.

---

## STEP 1 — Replace your empty files with the working ones (2 min)

Your folder `~/fs-analyzer` currently has **empty** `.c/.h` files. An empty
`common.h` would block the entire team — replace them with the files from this
package. Copy `fspa-day1/*` over `~/fs-analyzer/`:

```bash
cd ~/fs-analyzer
cp /path/to/fspa-day1/*.c /path/to/fspa-day1/*.h .
cp /path/to/fspa-day1/Makefile .
mkdir -p docs tests
cp /path/to/fspa-day1/docs/*.md docs/
cp /path/to/fspa-day1/tests/*.c tests/
```

Then verify — this must pass **before** you tell your team anything:

```bash
make clean && make && make demo && make test
./fspa-demo &        # window opens: tree + editor + traversal + audit tabs
```

Expected: builds with no warnings, `make test` prints `passed: 17 failed: 0`,
the window shows ~40 generated nodes. Screenshot it — that's your Day-1 proof of work.

> If `make` fails with `gtk/gtk.h: No such file` → you are in the wrong directory,
> or STEP 0 failed. Nothing else. Fix and retry.

---

## STEP 2 — Commit (10 min)

```bash
cd ~/fs-analyzer
git init
git add .
git status               # sanity: no fspa / fspa-demo binaries listed
git commit -m "Day 1: frozen common.h, compiling skeleton (M2-M5 stubs), working GTK UI"
git branch -M main
```

**Create the .gitignore first if it is missing:**

```bash
printf 'fspa\nfspa-demo\ntests/smoke_test\n*.o\nsaves/\n*.csv\n' > .gitignore
git add .gitignore && git commit -m "chore: gitignore build outputs"
```

---

## STEP 3 — Create the GitHub repo and push (10 min)

Option A — GitHub CLI (easiest if installed):

```bash
gh auth login                     # if not logged in already
gh repo create fs-analyzer --private --source=. --remote=origin --push
```

Option B — website (no gh):

```bash
# 1. go to github.com -> New repository -> name: fs-analyzer -> Private -> create (NO readme)
# 2. then:
git remote add origin https://github.com/YOURNAME/fs-analyzer.git
git push -u origin main
```

Then create the five member branches **on the remote** so everyone starts from the same place:

```bash
for b in member1-tree member2-operations member3-permissions member4-traversal member5-audit; do
  git push origin main:$b
done
git checkout -b member6-interface
git push -u origin member6-interface
```

Branch list should now match the task brief exactly:

```
main
├── member1-tree
├── member2-operations
├── member3-permissions
├── member4-traversal
├── member5-audit
└── member6-interface
```

---

## STEP 4 — Invite teammates + send the message (5 min)

1. Repo → **Settings → Collaborators** → add all 5 GitHub usernames.
2. Open `docs/TEAM_MESSAGE.md`, fill in the repo URL and names, paste in the group chat.

The message already tells them: what to clone, that `common.h` is frozen, which
file each person owns, the deadlines, and how to report their work.

---

## STEP 5 — Your Day-1 proof of work completes itself

You now have, committed to `main`:

- [x] `common.h` — the frozen contract everyone codes against
- [x] all module files exist and **link** (stubs return `FS_ERR_NOT_IMPLEMENTED`)
- [x] `tree.c` and `queue.c` actually work (M1/M4 have a baseline to review)
- [x] a GTK window with tree view + metadata editor + traversal/audit panels
- [x] `make test` green (17/17, ASan)
- [x] `make demo` → fully interactive app (`stubs.c` replaces M2–M5)

That is Day 1 **done**. Save the screenshot, paste it in the group chat with:
*"skeleton is on main, make test green — everyone clone and confirm."*

---

## What's next for you (so you can plan the week)

| Day | M6 task | ~Time |
|---|---|---|
| 1 ✅ | skeleton + contract + branches + team message | 1 h |
| 2 | Move dialog (combo of all dirs from a DFS), permission checkboxes (owner/group/other × r-w-x) replacing the octal entry field in the editor | 3–4 h |
| 3 | Save/Load buttons in the toolbar; dataset buttons already wired — add generation time to the status bar; round-trip test `save → load → save → diff` | 3 h |
| 4 | Integration: `tree.c` (already real) → merge M3 perms → M2 ops → M4 traversal → M5 audit; after each: `make && ./fspa && click everything` | 4–5 h |
| 5 | Full app passes the acceptance checklist; export report UI verified | 3 h |
| 6 | 5,000-node stress test; `valgrind --leak-check=full ./fspa`; backup demo video | 3 h |
| 7 | README screenshots; assemble report from teammates' `docs/M<N>_report.md` | 3 h |

---

## The one habit that decides your week

Every time a teammate pushes a module:

```bash
git pull origin main
make clean && make            # does the real build still link?
./fspa                        # do the buttons still work?
git add -A && git commit -m "[M6] integrate <module>"
```

And when someone is late — you lose nothing, because `make demo` gives you a
complete, clickable app regardless. **You are never blocked.**
