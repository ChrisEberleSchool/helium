# Phase 3: Namespaces

Afterwards, Helium can hide the host from a program. Tick items off in [PLAN.md](../../PLAN.md), not here.

The order matters. UTS is a small warm-up. The user namespace comes next because it permits all the others without root.

## Items

### 3.1 Explore by hand

Use `unshare` and `nsenter`, and compare `/proc/<pid>/ns/` inside and outside.

*Needs nothing*

### 3.2 UTS namespace

The smallest one. Use it to get `clone` or `unshare` working (with `sudo` for this step). Set a hostname.

*Needs 2.6, 3.1*

### 3.3 User namespace

Map your UID to root inside. Needs parent and child to synchronise: the child waits while the parent writes the maps.

*Needs 3.2*

### 3.4 PID namespace

Your process becomes PID 1.

*Needs 3.3*

### 3.5 Mount namespace

Make mount propagation private first, then mount a fresh `/proc`.

*Needs 3.4*

### 3.6 IPC namespace

*Needs 3.3*

### 3.7 Network namespace

Only isolation for now: bring up loopback and nothing else.

*Needs 3.3*

### 3.8 A minimal init

A small loop inside Helium that stays as PID 1, starts your command as its child, reaps orphans, forwards signals and exits with your command's code. Once the ID maps are written, mark it non-dumpable (`prctl`), so the container can't reach the `helium` program on the host through `/proc/1/exe`. runc had this hole (CVE-2019-5736).

*Needs 2.5, 3.4*

## Read

`namespaces(7)`, `user_namespaces(7)`, `pid_namespaces(7)`, `mount_namespaces(7)`, `uts_namespaces(7)`, `network_namespaces(7)`, `clone(2)`, `unshare(2)`, `capabilities(7)`

## Questions

Try each one before opening the answer.

<details>
<summary>After <code>unshare(CLONE_NEWPID)</code>, why is the calling process itself not in the new namespace?</summary>

A process can't change its PID while running, since programs assume it's fixed. Only children created afterwards go into the new namespace, and the first becomes PID 1.

</details>

<details>
<summary>Why does <code>ps</code> still show host processes until <code>/proc</code> is remounted?</summary>

`ps` just reads `/proc`, and each `/proc` mount shows the PID namespace it was mounted from. Mount a new one from inside.

</details>

<details>
<summary>Why must <code>setgroups</code> be denied before an unprivileged process writes <code>gid_map</code>?</summary>

Some files are set up so that members of a group have *less* access than everyone else. If you could drop groups in your own namespace, you could get around that.

</details>

<details>
<summary>Why can PID 1 ignore a SIGTERM that would kill any other process?</summary>

The kernel protects PID 1 from signals it has no handler for, because losing it kills the whole namespace. SIGKILL and SIGSTOP sent from the parent namespace still work.

</details>

<details>
<summary>You are "root" in the container. What can you still not do, and why?</summary>

Anything belonging to the host: load kernel modules, set the clock, read other users' files, change the host's network. Your capabilities only count for things owned by your user namespace. Outside it, you're an ordinary user.

</details>

## Done when

All without `sudo`:

- `helium run -- sh -c 'echo $$'` prints 1 after 3.4, and 2 once Helium's init (3.8) is PID 1.
- `ls -l /proc/1/exe` inside the container is refused.
- `id -u` prints 0 inside, while the host's `ps` shows your own user.
- Changing the hostname inside doesn't change the host's.
- `ps ax` shows only container processes, and `ip link` shows only `lo`.
- The host's mount list (`findmnt`) is identical before and after a run.
- Killing PID 1 takes every process in the container with it.
