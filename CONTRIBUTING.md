# Commits and Versions

## Branches

| Branch | Holds |
|---|---|
| `main` | Released versions. Always works |
| `dev` | Everyday work |
| `starting-point` | The project before any code was written. Never changes |

## Commit messages

```
<label>: <what this commit does>
```

**Working on a plan item?** The label is its number from [PLAN.md](docs/PLAN.md).

```
1.3: add argument parser
2.2: return the child's exit code
7.9: join namespaces for exec
```

**Anything else?** Use one of these:

| Label | For | Example |
|---|---|---|
| `fix` | A bug in finished work | `fix: close pipe when exec fails` |
| `refactor` | Tidying code without changing what it does | `refactor: split mounts from rootfs` |
| `test` | Only tests | `test: cover empty arguments` |
| `docs` | Only documentation | `docs: explain the plain preset` |
| `build` | CMake, scripts, tools or GitHub Actions | `build: add JSON library` |
| `release` | A new version | `release: v0.1` |

**Rules**

1. **Start with a verb,** as if giving an order: "add", not "added" or "adds".
2. **Keep it under about 70 characters,** with no full stop.
3. **One commit, one change.** If you need "and", make two commits.
4. **Run `./check.sh` first.** Don't commit broken code.
5. **An item can take several commits.** Tick it in `PLAN.md` in the last one.

If the reason isn't obvious, leave a blank line and explain **why** below:

```
fix: save errno before logging

Writing the log line can change errno, so the wrong error was shown.
```

## Versions

Each **Release** line in the plan is a version. A **Finish** line isn't, so it doesn't change the version.

| Change | Version | Example |
|---|---|---|
| **Release** line reached | Middle number goes up | `v0.1` to `v0.2` |
| Fixes to a released version | Add or raise a third number | `v0.2` to `v0.2.1` |
| Plan complete | `v1.0` | `v0.8` to `v1.0` |

Before `v1.0`, anything may change between versions. After it:

| Change | Example |
|---|---|
| Fixes only | `v1.0` to `v1.0.1` |
| New features, and everything old still works | `v1.0` to `v1.1` |
| Something people rely on changed or was removed | `v1.1` to `v2.0` |

The version number is written in one place, the `project()` line in `CMakeLists.txt`. It gets added in item 1.4, and `helium version` prints it.

## Releasing a version

This example releases `v0.1`.

1. On `dev`, tick the **Release v0.1** line in `PLAN.md` and set the version in `CMakeLists.txt`:

   ```cmake
   project(Helium VERSION 0.1.0 LANGUAGES CXX)
   ```

2. Check, commit and push:

   ```bash
   ./check.sh
   git add -A
   git commit -m "release: v0.1"
   git push
   ```

3. Update `main`, tag it and push both:

   ```bash
   git switch main
   git merge --ff-only dev
   git tag -a v0.1 -m "Runs and monitors a Linux process"
   git push origin main v0.1
   git switch dev
   ```

Never move or reuse a tag that has been pushed. If a release has a bug, fix it and release `v0.1.1`.
