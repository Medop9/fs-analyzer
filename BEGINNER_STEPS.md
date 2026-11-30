# 🟢 SIMPLEST PATH — from zero to "it works" (Windows 11 + Kali)

You need to do **3 things today**:
1. Get the project files into Kali
2. Put them on GitHub
3. Run 3 commands and see the app open

The trick: do step 1 and 2 **together** through the GitHub website on Windows.
No USB, no file sharing, no git commands needed on Windows.

---

## PART 1 — On Windows: make the GitHub repo and upload the files

**1.1** Download `fspa-day1.zip` from our chat (it's the file viewer panel).
It lands in `C:\Users\<you>\Downloads`.

**1.2** Right-click the zip → **Extract All** → you now have a folder `fspa-day1`
containing files like `common.h`, `gui.c`, `Makefile`, plus folders `docs` and `tests`.

**1.3** Open your browser → `github.com` → log in → click the **+** (top right) → **New repository**.

**1.4** Fill it in:
- Repository name: `fs-analyzer`
- Description: (leave empty)
- Choose: **Public** ← pick this, it makes everything else easier
- **Don't** tick "Add a README file"
- Click **Create repository**

**1.5** On the next page there's a blue link: **"uploading an existing file"** → click it.

**1.6** Open the extracted `fspa-day1` folder in File Explorer. Select
**everything inside it** (Ctrl+A) — all files AND the `docs` / `tests` folders —
then **drag and drop** them into the browser window.

Wait for the file list to finish loading. At the bottom click **Commit changes**.

✅ Check: your repo page now shows `common.h`, `gui.c`, `Makefile`, etc.

**1.7** Create the 6 branches (the task requires them):
- Click the branch dropdown (says `main`) → type `member1-tree` → **Create branch: member1-tree**
- Repeat 5 times: `member2-operations`, `member3-permissions`, `member4-traversal`, `member5-audit`, `member6-interface`
- Switch back to `main` at the end.

**1.8** Add your teammates: repo → **Settings** → **Collaborators** → **Add people** → their usernames.

---

## PART 2 — In Kali: download and run (5 commands)

Open a terminal in Kali. Type these **one line at a time**:

```bash
# 1. remove the old empty folder you made earlier
rm -rf ~/fs-analyzer
```

```bash
# 2. download your repo  (replace YOURNAME)
git clone https://github.com/YOURNAME/fs-analyzer.git ~/fs-analyzer
```

```bash
# 3. go into it
cd ~/fs-analyzer
```

```bash
# 4. build everything and run the test
make test
```

👉 You must see: **`passed: 17   failed: 0`**
If you see that — the whole project skeleton works. 

```bash
# 5. build the app and open it
make demo
./fspa-demo
```

👉 A window opens: a file tree on the left, editor on the right, tabs for
Metadata / Traversal / Audit. **Congratulations, your Day 1 is done.**

Close the window with the X (or press `Ctrl+C` in the terminal).

---

## If something breaks (only 2 likely problems)

| What you see | What to do |
|---|---|
| `gtk/gtk.h: No such file` | GTK missing. Run: `sudo apt update && sudo apt install build-essential libgtk-3-dev pkg-config -y` then `make clean && make demo` again |
| `make: command not found` | Run: `sudo apt install build-essential -y`, then retry |
| `could not display / cannot open display` | You're not inside the Kali desktop. Open the terminal from inside Kali's GUI, not from SSH |
| `fatal: could not read Username` on clone | The repo is Private (you picked Private in 1.4). Easiest: make it Public in Settings → scroll to Dangerous zone → Change visibility |

That's it. There is nothing else to install or configure.

---

## PART 3 — Tell your team (copy-paste this into your group chat)

> Hey everyone — repo is ready: https://github.com/YOURNAME/fs-analyzer
> Branches: member1-tree, member2-operations, member3-permissions, member4-traversal, member5-audit, member6-interface
>
> Everyone do this today:
> ```
> git clone https://github.com/YOURNAME/fs-analyzer.git
> cd fs-analyzer
> make test        # must print: passed: 17 failed: 0
> make demo && ./fspa-demo    # the app must open
> git checkout -b memberN-<yourmodule>
> ```
> Then open `common.h` and read your section (marked OWNER: Member N).
> Your job = fill in your own .c file with exactly those functions.
> Nobody edits `common.h` except me — if you need a change, ask here first.
> Deadlines: tree.c ready by tomorrow night (M1), all modules by Day 3 night.

---

## What "done" looks like today

- [ ] Files are on GitHub
- [ ] Branches exist
- [ ] `make test` prints 17/17 inside Kali
- [ ] `./fspa-demo` opens the window
- [ ] Team message sent

Tomorrow (Day 2) your only job: click around the app, then improve the editor
(permission checkboxes) and add a Move dialog. I'll give you that code when you're ready.
