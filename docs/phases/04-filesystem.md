# Phase 4: Filesystem

Afterwards, Helium can run a program inside Alpine. Tick items off in [PLAN.md](../../PLAN.md), not here.

## Items

### 4.1 Get a root filesystem

Unpack the Alpine "mini root filesystem" tarball by hand. It is only a few MB. Importing comes in Phase 10.

*Needs nothing*

### 4.2 `chroot` first

Build it as an exercise, then look up how a privileged process escapes it.

*Needs 2.1, 4.1*

### 4.3 `pivot_root`

Switch to it, then unmount the old root. This is the one to keep.

*Needs 3.5, 4.1*

### 4.4 Essential mounts

`/proc`, `/sys` (read-only), tmpfs on `/tmp` and `/dev`, `/dev/pts`, `/dev/shm`. Use `nosuid`, `nodev` and `noexec` wherever they fit (`/tmp` stays executable). Give each tmpfs a size and file-count limit: 64 MB for `/tmp` and `/dev/shm`.

*Needs 3.7, 4.3*

### 4.5 Device nodes

`mknod` is refused in a user namespace, so bind-mount `null`, `zero`, `full`, `random`, `urandom` and `tty` from the host.

*Needs 4.4*

### 4.6 Volumes

`-v /host/path:/container/path[:ro]`.

*Needs 4.3*

### 4.7 Read-only root

The `--read-only` option mounts the whole root filesystem read-only.

*Needs 4.4*

### 4.8 Environment and working directory

Start from a clean environment, don't leak the host's. Set only `PATH`, `HOME`, `TERM` and what `--env` adds. The default folder is `/`.

*Needs 4.3*

## Read

`pivot_root(2)`, `chroot(2)`, `mount(2)`, `mount_setattr(2)`, `umount2(2)`, `path_resolution(7)`, `openat2(2)`

## Questions

Try each one before opening the answer.

<details>
<summary><code>pivot_root</code> returns EINVAL for several unrelated reasons. What are its requirements, and which one does bind-mounting a directory onto itself satisfy?</summary>

The new root must be a mount point, and must not be on the same mount as the current root. The place for the old root must be at or underneath the new root. The parent mounts involved must not have shared propagation. The bind mount satisfies the first: it turns a plain directory into a mount point.

</details>

<details>
<summary>Why does a read-only bind mount take two steps with <code>mount(2)</code>?</summary>

When creating a bind mount, the kernel ignores nearly all other flags, including read-only. A second call with `MS_REMOUNT | MS_BIND | MS_RDONLY` applies it. `mount_setattr` is the newer way.

</details>

<details>
<summary>If the image contains a symlink at the volume target, where does your bind mount land? This is a real class of container escape. See <code>RESOLVE_IN_ROOT</code>.</summary>

Wherever the symlink points, which can be on the host if you haven't switched root yet. Open the target with `openat2` and `RESOLVE_IN_ROOT`, then mount onto that open descriptor (`/proc/self/fd/N`) rather than using the path again.

</details>

## Done when

- `cat /etc/os-release` inside reports Alpine.
- No host path is reachable inside, and `/proc/self/mountinfo` shows no trace of the old root.
- Filling `/tmp` gives "No space left on device" inside and costs the host at most 64 MB.
- Writes to a `:ro` volume fail with "Read-only file system".
- A container that crashes at any point during setup leaves no mounts on the host.
