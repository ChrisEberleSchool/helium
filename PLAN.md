# Helium: Project Plan

## Mission

**Helium runs web apps on your own servers with one command, safe defaults, and no config unless you want it.**

It is a container runtime written from scratch in C++23 on top of Linux kernel features. All code is written by hand, because understanding the systems underneath Docker is as much the point as the finished tool.

The finished experience:

```bash
helium deploy ./website --domain example.com   # put an app online
helium ps --all-workers                        # see every app on every server
```

## Goals, in priority order

When two goals conflict, the higher one wins.

1. **Secure by default.** Nothing is public unless asked, few privileges, limits on.
2. **Simple.** The common case needs no Dockerfile, compose file or port numbers. Running apps are just as easy to update, change and undo.
3. **Lightweight.** One small program, few dependencies, no always-on daemon for the core.
4. **Fast.** Containers start in a fraction of a second.
5. **Configurable.** Every default can be overridden.

**Not goals:** a graphical interface, full Docker compatibility, or safely running code from strangers.

## The phases at a glance

| Phase | You build | Afterwards, Helium can |
|---|---|---|
| 1. Foundation | Commands, errors, tests | Understand what you type |
| 2. Processes | Launching and monitoring | Run a program and report how it went |
| 3. Namespaces | Private view of the system | Hide the host from a program |
| 4. Filesystem | Private files | Run a program inside Alpine |
| 5. Limits and hardening | Memory, CPU and privilege limits | Contain a misbehaving program |
| 6. First real site | One app on a test server, by hand | **Serve a real website** |
| 7. Lifecycle | State, logs, restarts | Manage many containers |
| 8. Networking | Private network, names, isolation | Keep apps apart, or connect them on purpose |
| 9. Web apps | `deploy`, domains, HTTPS, updates | **Put a site online with one command** |
| 10. Images and data | Images, volumes, backups, secrets | **Run databases and larger apps** |
| 11. Managers and workers | Ownertokens, heartbeats, remote control | **Manage every server from your terminal** |
| 12. Release | Testing, docs, polish | Be installed and used by others |

Phases in bold are the ones where Helium becomes noticeably more useful to you.

## Milestones

Tick one when every "Done when" box in its phase, and in the phases before it, is ticked. Boxes that belong to *(can wait)* items don't count.

- [ ] **M1** (`v0.1`, end of Phase 2): Helium reliably runs and monitors a Linux process
- [ ] **M2** (`v0.2`, end of Phase 4): a recognisable container
- [ ] **M3** (`v0.3`, end of Phase 6): a real website in a container you built
- [ ] **M4** (`v0.4`, end of Phase 7): manages many containers reliably
- [ ] **M5** (`v0.5`, end of Phase 9): a site online with one command, updated without downtime
- [ ] **M6** (`v0.6`, end of Phase 10): a real app with a database
- [ ] **M7** (`v0.7`, end of Phase 11): all your servers from one terminal
- [ ] **M8** (`v1.0`, end of Phase 12): Released, documented and installable by others

## How to use this worksheet

1. Find an unticked item whose **Needs** are all ticked. It's ready to build. If several are ready, take the lowest number.
2. Build it, test it, tick it, and commit the tick together with the code.
3. When a phase's items are done, go through its "Done when" boxes. These are the real proof.
4. Items marked *(can wait)* or "Stretch" are never needed by a required item. Skip them freely.

Keep item numbers fixed once you start, so commits can refer to them ("7.8: join namespaces for exec"). Add new items at the end of a phase.

**Start with item 1.1.** Items 3.1, 4.1, 5.1 and 8.2 are hands-on exploring with no code, so they're good for days when you don't feel like programming.

### Want a specific feature?

| Feature | Item | Ready to build once these are ticked |
|---|---|---|
| Interactive shell inside a container | 7.9 | 3.8, 4.5 |
| Run a command in a running container | 7.8 | 5.9, 7.3 |
| Pause and resume | 7.7 | 7.5 |
| Find out why something stopped | 7.12 | 5.3, 7.3 |
| Check a server for problems | 6.7 | 1.5, 5.2, 6.2 |
| See containers on several servers | 11.1 | 7.4 |
| Apps that find each other by name | 8.9 | 7.3, 8.5 |
| Publish a port directly | 8.8 | 8.6 |
| One-command deploy | 9.3 | 5.6, 5.8, 5.9, 7.11, 8.7, 8.10, 8.11, 9.2 |
| Updates without downtime | 9.5 | 9.3 |
| Rollback | 9.6 | 9.5 |
| Preview a deploy | 9.12 | 9.3 |
| Email or webhook alerts | 9.9 | 7.12, 9.8 |
| Docker images from a file | 10.6 | 10.2, 10.5 |
| Docker images from a registry | 10.7 | 10.6 |
| Data that survives updates | 10.9 | 7.5, 8.1 |
| Backups | 10.10 | 10.9 |
| Secrets | 10.11 | 7.4, 8.1 |
| Link servers with an ownertoken | 11.4 | 11.3 |
| Remote restart and deploy | 11.6 | 7.6, 9.6, 9.7, 11.4 |

Each of those has needs of its own, so follow them back until you reach ticked items.

---

## 1. How to work on an item

1. **Read** the man pages listed for the phase.
2. **Try it in the shell** where a tool exists (`unshare`, `nsenter`, `mount`, `ip`). See the kernel do it before writing code that does it.
3. **Write** the smallest version that works.
4. **Break it** on purpose: wrong path, no permission, killed halfway.
5. **Test** it, then tick it.

The "Work out" questions are the parts worth solving yourself. This plan contains no implementation code on purpose.

Keep a `NOTES.md` with what surprised you. "Why did this return EPERM?" is most of the learning here.

## 2. Decisions to settle early

| Decision | Recommendation | Why |
|---|---|---|
| Command syntax | `helium run [options] <image> -- <cmd> [args...]`. Until images exist: `helium run -- <cmd> [args...]` | Passing `"echo Hello"` as one string means writing a shell parser. Separate arguments go straight to `exec`. |
| Root or rootless | Rootless in Phases 3 to 7, including the first test server. Root mode on servers from Phase 8 | A mount mistake without root can't damage your system. Bridges and NAT need real root. In both modes, root inside a container must never be root on the server. |
| Public web traffic | Caddy faces the internet, Helium writes its config | Caddy is well tested and handles HTTPS certificates. Code that reads raw internet traffic is risky to expose early. |
| Daemon or no daemon | No daemon for running containers. One small monitor per detached container, supervised by systemd. Workers also run a small agent for remote control | Much simpler than Docker's model. If the agent dies, apps keep running. |
| Remote control | Managers and workers, linked by an ownertoken, over SSH | Encryption and login are already solved, and no new port is opened. |
| Error handling | Pick one approach (exceptions or a result type) in Phase 1 and use it everywhere | Nearly every line will be a syscall that can fail. |
| State location | Chosen by mode, in one function. Rootless: `$XDG_RUNTIME_DIR/helium` and `~/.local/share/helium`. Root: `/run/helium` and `/var/lib/helium` | Runtime state should vanish on reboot, images should not. Mixing the modes would make `helium ps` show different containers with and without `sudo`, so print the mode in `helium version`. |
| Dependencies | None in the runtime at first. A test framework is fine. Consider a JSON library in Phase 7 | Writing a JSON parser teaches little about containers. |

## 3. Architecture

| Component | Responsibility | First needed |
|---|---|---|
| CLI | Parse arguments, route commands, print results | Phase 1 |
| Process Manager | Launch, monitor, signal and reap processes | Phase 2 |
| Runtime | Runs the setup steps in the right order and undoes them on failure | Phase 3 |
| Namespace Manager | Create and join namespaces, UID/GID mapping | Phase 3 |
| Mount Manager | Individual mount operations and propagation | Phase 3 |
| Filesystem Manager | Build a container's root filesystem from mounts | Phase 4 |
| Cgroup Manager | Limits, usage, cleanup | Phase 5 |
| Container Manager | IDs, saved state, lifecycle | Phase 7 |
| Network Manager | veth, bridge, addresses, NAT | Phase 8 |
| Image Manager | Import, store, layer | Phase 10 |
| App Manager | Turn a project folder into a running app | Phase 9 |
| Proxy Manager | Generate and reload Caddy's config | Phase 9 |
| Agent | Runs on a worker, answers managers | Phase 11 |
| Worker Registry | Manager's list of workers, their keys and health | Phase 11 |

[STRUCTURE.md](STRUCTURE.md) shows which folder each component belongs in.

Create each component when its phase starts. Empty classes made in advance usually have the wrong shape.

Two rules that pay off:

- **The CLI never makes container syscalls.** It builds a plain config struct and hands it to the runtime. This makes everything testable without parsing strings.
- **Every kernel resource has an owner.** File descriptors, mounts, cgroups and child processes each get released by exactly one thing (RAII), including on error paths.

---

## 4. Roadmap

### Phase 1: C++ foundation

- [x] **1.0 Project setup.** C++23 project, CMake, VS Code + WSL2, auto rebuild, GitHub repository
- [ ] **1.1 Build hygiene.** Warnings on (`-Wall -Wextra -Wpedantic`), a Debug build with AddressSanitizer and UBSan, and `compile_commands.json` for the editor. Split the code into a library plus a thin `main`, so tests can link the library.
  - Needs: 1.0
- [ ] **1.2 Test setup.** Catch2 for unit tests, Bats for testing the real binary, both run by `ctest`. Add a GitHub Actions job that builds and tests every push. See section 6.
  - Needs: 1.1
- [ ] **1.3 Argument parser.** Your first real tests. Handle global options, a subcommand, that command's options, and everything after `--` left untouched.
  - Needs: 1.2
- [ ] **1.4 Command routing.** Map a name to a handler. Include `help` and `version`.
  - Needs: 1.3
- [ ] **1.5 Errors and logging.** A syscall error should carry which operation failed, on what, and the `errno` text. Leave room for a hint on how to fix it. Logs go to stderr so stdout stays clean for output. Add `--debug`.
  - Needs: 1.1
- [ ] **1.6 File descriptor wrapper.** A move-only type that closes on destruction. You will use it in every later phase.
  - Needs: 1.5

**Read:** `errno(3)`, `open(2)` (the `O_CLOEXEC` part), `close(2)`

**Work out:**
- Why must `errno` be saved before doing anything else, including logging?
- What goes wrong if your descriptor wrapper is copyable?

**Done when:**
- [ ] `helium`, `helium help`, `helium nonsense` and `helium run` with no command all behave sensibly, with non-zero exit codes for errors.
- [ ] `helium run --flag -- ls --flag` keeps the two `--flag`s apart.
- [ ] One `ctest` command runs both the Catch2 and Bats tests, with sanitizers on, locally and on GitHub.
- [ ] Breaking the parser on purpose makes a test fail.

### Phase 2: Process management

- [ ] **2.1 Launch and wait.** `fork`, `execvp`, `waitpid`. The child inherits the terminal.
  - Needs: 1.4, 1.5
- [ ] **2.2 Exit codes.** Return the child's code. Use the shell conventions: `128 + signal` if killed, `127` not found, `126` not executable. Docker uses `125` for failures in the runtime itself.
  - Needs: 2.1
- [ ] **2.3 Report exec failure properly.** The parent should know that `exec` failed and why, rather than guessing from an exit code. A close-on-exec pipe is the classic solution.
  - Needs: 1.6, 2.1
- [ ] **2.4 Capture output.** Pipes for stdout and stderr, read at the same time. Keep inherited stdio as the default for `run`; capture is for tests now and `logs` later.
  - Needs: 1.6, 2.1
- [ ] **2.5 Signals.** Forward SIGINT and SIGTERM to the child. Terminate politely, then SIGKILL after a timeout.
  - Needs: 2.1
- [ ] **2.6 Cleanup.** No zombies and no leaked descriptors, on any path.
  - Needs: 2.2, 2.3, 2.4, 2.5

**Read:** `fork(2)`, `execve(2)`, `waitpid(2)`, `pipe(7)`, `poll(2)`, `signal(7)`, `signal-safety(7)`, `signalfd(2)`, `pidfd_open(2)`, `credentials(7)` (process groups)

**Work out:**
- If you read all of stdout and then all of stderr, which program makes you hang forever?
- Why does a read never reach end-of-file if the parent keeps the write end open?
- Ctrl+C goes to the whole foreground process group. Does your child get SIGINT twice?
- Which functions are safe between `fork` and `exec`? (`clone(2)` in Phase 3 makes this matter more.)
- Why should the child call `_exit` rather than `exit` when `exec` fails?

**Done when:**
- [ ] `helium run -- echo Hello from Helium` prints it and returns 0.
- [ ] `helium run -- sh -c 'exit 42'; echo $?` prints 42.
- [ ] `helium run -- doesnotexist` gives a clear error and 127.
- [ ] A test that captures several MB on both stdout and stderr completes.
- [ ] Ctrl+C on `helium run -- sleep 100` leaves nothing behind in `ps`.
- [ ] `ls -l /proc/self/fd` run through Helium shows no unexpected descriptors.

**Reached M1: Helium reliably runs and monitors a Linux process.** Tick it in the milestone list and tag `v0.1`.

### Phase 3: Namespace isolation

The order matters. UTS is a small warm-up. The user namespace comes next because it permits all the others without root.

- [ ] **3.1 Explore by hand.** Use `unshare` and `nsenter`, and compare `/proc/<pid>/ns/` inside and outside.
  - Needs: nothing, do it any time
- [ ] **3.2 UTS namespace.** The smallest one. Use it to get `clone` or `unshare` working (with `sudo` for this step). Set a hostname.
  - Needs: 2.6, 3.1
- [ ] **3.3 User namespace.** Map your UID to root inside. Needs parent and child to synchronise: the child waits while the parent writes the maps.
  - Needs: 3.2
- [ ] **3.4 PID namespace.** Your process becomes PID 1.
  - Needs: 3.3
- [ ] **3.5 Mount namespace.** Make mount propagation private first, then mount a fresh `/proc`.
  - Needs: 3.4
- [ ] **3.6 IPC namespace.**
  - Needs: 3.3
- [ ] **3.7 Network namespace.** Only isolation for now: bring up loopback and nothing else.
  - Needs: 3.3
- [ ] **3.8 A minimal init.** PID 1 must reap orphans and forward signals. Decide whether Helium provides a tiny init or the user's command is PID 1.
  - Needs: 2.5, 3.4

**Read:** `namespaces(7)`, `user_namespaces(7)`, `pid_namespaces(7)`, `mount_namespaces(7)`, `uts_namespaces(7)`, `network_namespaces(7)`, `clone(2)`, `unshare(2)`, `capabilities(7)`

**Work out:**
- After `unshare(CLONE_NEWPID)`, why is the calling process itself not in the new namespace?
- Why does `ps` still show host processes until `/proc` is remounted?
- Why must `setgroups` be denied before an unprivileged process writes `gid_map`?
- Why can PID 1 ignore a SIGTERM that would kill any other process?
- You are "root" in the container. What can you still not do, and why?

**Done when (all without `sudo`):**
- [ ] `helium run -- sh -c 'echo $$'` prints 1.
- [ ] `id -u` prints 0 inside, while the host's `ps` shows your own user.
- [ ] Changing the hostname inside doesn't change the host's.
- [ ] `ps ax` shows only container processes, and `ip link` shows only `lo`.
- [ ] The host's mount list (`findmnt`) is identical before and after a run.
- [ ] Killing PID 1 takes every process in the container with it.

### Phase 4: Filesystem isolation

- [ ] **4.1 Get a root filesystem.** Unpack the Alpine "mini root filesystem" tarball by hand. It is only a few MB. Importing comes in Phase 10.
  - Needs: nothing, do it any time
- [ ] **4.2 `chroot` first,** as an exercise. Then look up how a privileged process escapes it.
  - Needs: 2.1, 4.1
- [ ] **4.3 `pivot_root`,** then unmount the old root. This is the one to keep.
  - Needs: 3.5, 4.1
- [ ] **4.4 Essential mounts.** `/proc`, `/sys` (read-only), tmpfs on `/tmp` and `/dev`, `/dev/pts`, `/dev/shm`.
  - Needs: 3.7, 4.3
- [ ] **4.5 Device nodes.** `mknod` is refused in a user namespace, so bind-mount `null`, `zero`, `full`, `random`, `urandom` and `tty` from the host.
  - Needs: 4.4
- [ ] **4.6 Volumes.** `-v /host/path:/container/path[:ro]`.
  - Needs: 4.3
- [ ] **4.7 Read-only root** with `--read-only`.
  - Needs: 4.4
- [ ] **4.8 Environment and working directory.** Start from a clean environment, don't leak the host's.
  - Needs: 4.3

**Read:** `pivot_root(2)`, `chroot(2)`, `mount(2)`, `mount_setattr(2)`, `umount2(2)`, `path_resolution(7)`, `openat2(2)`

**Work out:**
- `pivot_root` returns EINVAL for several unrelated reasons. What are its requirements, and which one does bind-mounting a directory onto itself satisfy?
- Why does a read-only bind mount take two steps with `mount(2)`?
- If the image contains a symlink at the volume target, where does your bind mount land? This is a real class of container escape. See `RESOLVE_IN_ROOT`.

**Done when:**
- [ ] `cat /etc/os-release` inside reports Alpine.
- [ ] No host path is reachable inside, and `/proc/self/mountinfo` shows no trace of the old root.
- [ ] Writes to a `:ro` volume fail with "Read-only file system".
- [ ] A container that crashes at any point during setup leaves no mounts on the host.

**Reached M2: a recognisable container.** Tick it in the milestone list and tag `v0.2`.

### Phase 5: Resource limits and hardening

Namespaces alone are not a security boundary. This phase adds the rest.

**Cgroups v2**

- [ ] **5.1 Explore by hand** in `/sys/fs/cgroup`: make a group, set a limit, move a shell into it.
  - Needs: nothing, do it any time
- [ ] **5.2 Delegation.** Run Helium in a cgroup your user is allowed to manage. While developing, `systemd-run --user --scope -p Delegate=yes` provides one.
  - Needs: 5.1
- [ ] **5.3 Limits.** `--memory`, `--cpus`, `--pids-limit`.
  - Needs: 3.3, 5.2
- [ ] **5.4 Usage reporting.** The data behind a future `helium stats`.
  - Needs: 5.3
- [ ] **5.5 Cleanup,** including a container that is still running. See `cgroup.kill`.
  - Needs: 5.3
- [ ] **5.6 Default limits.** Every container gets a memory and process limit unless told otherwise, so one leaking app can't take down the server.
  - Needs: 5.3

**Hardening**

- [ ] **5.7 `no_new_privs`,** then drop every capability not on a short allow list.
  - Needs: 4.4
- [ ] **5.8 Mask sensitive paths** such as `/proc/kcore` and `/proc/sys`.
  - Needs: 4.4
- [ ] **5.9 Seccomp filter.** Start with a small deny list, then study Docker's default allow list.
  - Needs: 5.7

**Read:** `cgroups(7)`, the kernel's "Control Group v2" document, `capabilities(7)`, `prctl(2)`, `seccomp(2)`

**Work out:**
- What is the "no internal processes" rule, and how does it shape your cgroup tree?
- How do you make sure the process is limited before it runs any user code?
- If you only set `memory.max`, what happens with swap?
- In what order must you drop capabilities, set `no_new_privs` and install the filter? What breaks in other orders?

**Done when:**
- [ ] A process allocating past its limit is OOM-killed, and Helium says so (`memory.events`).
- [ ] A container started with no options still has a memory limit.
- [ ] A CPU burner with `--cpus 0.5` sits near 50% in `top`.
- [ ] With `--pids-limit` set, a loop spawning many `sleep`s fails inside while the host is unaffected.
- [ ] `/proc/self/status` inside shows reduced `CapEff`, `NoNewPrivs: 1` and `Seccomp: 2`.
- [ ] No Helium cgroups remain after exit.

### Phase 6: First real site

A short phase with one aim: **a small harmless web app, running in your own container, on a real test server.** Everything around the container is done by hand, so you learn what Helium should automate.

- [ ] **6.1 `--network host`.** Use the server's own network instead of a private one. Temporary, until Phase 8.
  - Needs: 4.4
- [ ] **6.2 Prepare a cheap test server.** SSH keys only, and a cloud firewall allowing only SSH, 80 and 443.
  - Needs: nothing, do it any time
- [ ] **6.3 Run a small web server** in a Helium container, as an ordinary user. A statically linked program is easiest, since it needs no image.
  - Needs: 3.8, 4.5, 4.8, 5.5, 5.6, 5.8, 5.9, 6.1, 6.2
- [ ] **6.4 Keep it running** with a systemd service you write yourself. It must delegate a cgroup, or the Phase 5 limits won't work.
  - Needs: 6.3
- [ ] **6.5 Put Caddy in front,** installed normally on the server with a hand-written config.
  - Needs: 6.3
- [ ] **6.6 Update the app twice by hand** and write down every annoying step. That list is the specification for Phase 9.
  - Needs: 6.4, 6.5
- [ ] **6.7 `helium doctor`.** Checks a machine for everything Helium needs (kernel version, user namespaces, AppArmor, cgroups, delegation) and says in plain words how to fix what's missing. Start with whatever went wrong on your test server.
  - Needs: 1.5, 5.2, 6.2

**Read:** `systemd.service(5)`, `systemd.resource-control(5)` (delegation), Caddy's reverse proxy documentation

**Watch out for:**
- Ubuntu servers usually restrict unprivileged user namespaces through AppArmor, which your WSL kernel does not. If Phase 3 code fails only on the server, look there first. The clean fix is an AppArmor profile for Helium, not turning the protection off.
- On the host network, an app listening on all addresses is only protected by the firewall. Listen on `127.0.0.1`.
- Mounting `/sys` needs a network namespace the container owns, so it fails with `--network host`.
- The container can reach everything on the server's localhost. Put no secrets on this server.

**Done when:**
- [ ] The site loads over HTTPS from your phone.
- [ ] It comes back by itself after the server reboots.
- [ ] The app runs as an unprivileged user with its limits applied.
- [ ] You have a written list of what was annoying.
- [ ] `helium doctor` passes on the server, and explains the problem when you break something on purpose.

**Reached M3: a real website in a container you built.** Tick it in the milestone list and tag `v0.3`.

### Phase 7: Container lifecycle

- [ ] **7.1 IDs and state.** A directory per container holding config and status. Write files atomically (temp file, then rename).
  - Needs: 4.8
- [ ] **7.2 State machine.** Draw it first: created, running, paused, stopped, removed. Decide which commands are legal in each.
  - Needs: nothing, do it any time
- [ ] **7.3 Detached mode (`-d`).** A monitor process outlives the CLI, waits on the container, and records its exit code.
  - Needs: 2.4, 3.8, 7.1, 7.2
- [ ] **7.4 `ps`, `ps -a`, `inspect`, `stats`,** each with a `--json` option. Phase 11 depends on it.
  - Needs: 5.4, 7.3
- [ ] **7.5 `stop`, `start`, `restart`, `rm`.**
  - Needs: 5.5, 7.3
- [ ] **7.6 `logs`.** The monitor writes output to a file with a size limit and rotation, so a noisy app can't fill the disk.
  - Needs: 7.3
- [ ] **7.7 `pause` and `unpause`** using the cgroup freezer. *(can wait)*
  - Needs: 7.5
- [ ] **7.8 `exec`.** Join a running container with `setns`. One of the best steps for understanding namespaces.
  - Needs: 5.9, 7.3
- [ ] **7.9 Interactive mode (`-it`).** Pseudo-terminal, raw mode, window resizing. *(can wait)*
  - Needs: 3.8, 4.5
- [ ] **7.10 Restart policy.** The monitor restarts a crashed container, waiting longer after each failure.
  - Needs: 7.5
- [ ] **7.11 systemd supervision.** Replaces the hand-written service from Phase 6. Run each monitor as its own systemd service, so it starts on boot and is restarted if it dies. Decide what happens to the container when that occurs. Stopping and restarting it cleanly is simplest.
  - Needs: 6.4, 7.10
- [ ] **7.12 `helium why <name>`.** Explains why a container stopped, such as "ran out of memory at 3:12, limit 256 MB". Record the reason at the moment it happens, since it can't be worked out later.
  - Needs: 5.3, 7.3

**Read:** `setsid(2)`, `daemon(7)`, `setns(2)`, `flock(2)`, `rename(2)`, `pty(7)`, `termios(3)`, `proc_pid_stat(5)`

**Work out:**
- Your state file says PID 4321 is running. How do you know it is still the same process and not a reused PID?
- Two terminals run `helium rm` on the same container. What happens?
- What should `helium ps` show if the monitor was killed with SIGKILL?
- With `exec`, why do you have to fork after joining the PID namespace?

**Done when:**
- [ ] Start three containers, stop one, remove it, and `ps -a` is right at every step.
- [ ] After `wsl --shutdown`, no container is wrongly shown as running.
- [ ] A container that always crashes is retried with growing delays, not in a tight loop.
- [ ] A container marked for boot is running again after a restart.
- [ ] `helium why` tells apart a normal exit, a crash, running out of memory, and being stopped by you.
- [ ] After `kill -9` on a monitor, the app recovers by itself with no stray processes left.
- [ ] If you built `-it`: it gives a shell where Ctrl+C, tab completion and `vi` work, and your terminal is normal afterwards.

**Reached M4: manages many containers reliably.** Tick it in the milestone list and tag `v0.4`.

### Phase 8: Networking

Needs `sudo`, which changes the security picture, so item 8.1 comes before any networking. The mapping from Phase 3 maps container root to whoever runs Helium. Under `sudo` that is the server's real root.

Build the network by hand with `ip` and `nft` first, and write the commands down. That script is your specification.

- [ ] **8.1 Unprivileged UID ranges.** Map container users to a high, unused range on the host, ideally a different one per container. Files in the root filesystem must match: compare changing ownership on unpack with ID-mapped mounts. Rootless mode needs `newuidmap` for this.
  - Needs: 3.3, 4.6
- [ ] **8.2 By hand:** two namespaces, a veth pair, a bridge, NAT.
  - Needs: nothing, do it any time
- [ ] **8.3 veth pair,** with one end moved into the container.
  - Needs: 3.7, 8.1, 8.2
- [ ] **8.4 Bridge** `helium0`, created on demand.
  - Needs: 8.3
- [ ] **8.5 Addresses.** A simple allocator with locking, plus the default route.
  - Needs: 7.1, 8.4
- [ ] **8.6 NAT** and IP forwarding.
  - Needs: 8.5
- [ ] **8.7 DNS.** Write the container's `resolv.conf`.
  - Needs: 8.6
- [ ] **8.8 Port forwarding** with `-p 8080:80`. *(can wait: web apps are reached through Caddy instead)*
  - Needs: 8.6
- [ ] **8.9 Container to container,** by IP first, then by name, so an app connects to `database` and never sees an IP. Databases in Phase 10 rely on names.
  - Needs: 7.3, 8.5
- [ ] **8.10 Closed by default.** Apps can't reach each other unless connected on purpose, for example `--connect database`. Also block the cloud provider's metadata address (`169.254.169.254`), which can reveal server setup data.
  - Needs: 8.6, 8.9
- [ ] **8.11 Cleanup** of interfaces, addresses and firewall rules.
  - Needs: 7.5, 8.6

Calling `ip` and `nft` from your Process Manager is a fair first version. Then replace `ip` with your own netlink code, which is where the learning is. Leaving `nft` as an external tool is reasonable.

**Read:** `newuidmap(1)`, `subuid(5)`, `mount_setattr(2)` (ID-mapped mounts), `veth(4)`, `netlink(7)`, `rtnetlink(7)`, `ip-link(8)`, `nft(8)`

**Work out:**
- Which side creates the veth pair, and how does the container know its interface is ready?
- What happens to a veth end when its namespace disappears?
- Why might a forwarded port work from another machine but not from `localhost`? What would a small userspace proxy fix?
- Traffic between two containers on one bridge may never pass the host's normal IP firewall rules. Where can you filter it?

**Done when:**
- [ ] Under `sudo`, a container's root process shows as an unprivileged UID in the host's `ps`, and can't write to a root-owned host file on a mounted volume.
- [ ] A container can `ping` the bridge, an outside IP, and then a hostname. Test in that order.
- [ ] Two connected containers reach each other by name, including one started after the other. An unconnected one can't.
- [ ] No container can reach the metadata address.
- [ ] Caddy on the server can reach a web server in a container, and the outside world can't reach it directly.
- [ ] If you built `-p`: it works from another machine.
- [ ] After removing everything, `ip link` and `nft list ruleset` match how they started.

### Phase 9: Simple web apps

Automate the annoying list from Phase 6. `deploy` runs already built files and doesn't compile anything. The target:

```bash
helium deploy ./website --domain example.com
```

**The port rule:** every container has its own network, so every app can use the same internal port without clashing. Helium always sets `PORT=8080` inside, and the app listens there. Nobody picks or remembers port numbers. `-p` remains for unusual cases.

**Deploy**

- [ ] **9.1 The port convention.** Set `PORT=8080`, and treat the app as ready once it accepts connections.
  - Needs: 4.8, 8.5
- [ ] **9.2 Domains and HTTPS through Caddy.** Caddy runs directly on the server. Helium generates Caddy's config from the running apps and reloads it on changes, without dropping connections. Caddy gets and renews the certificates. Keep its data directory on permanent storage, or every rebuild requests new certificates and can hit the issuer's rate limits.
  - Needs: 6.5, 7.1, 9.1
- [ ] **9.3 `deploy` for a single program, then a static folder.** Neither needs an image. Each version gets its own folder. Caddy can serve static files directly, so decide whether a static site needs a container at all.
  - Needs: 5.6, 5.8, 5.9, 7.11, 8.7, 8.10, 8.11, 9.2
- [ ] **9.4 Optional `helium.conf`** for when detection is wrong: start command, domain, memory. A few lines at most.
  - Needs: 9.3

**Update and change**

- [ ] **9.5 Update without downtime.** Running `deploy` again starts the new version beside the old one, waits until it is ready, switches Caddy over, lets open requests finish, then stops the old one. If the new version never becomes ready, the old one keeps serving. Only that app is touched.
  - Needs: 9.3
- [ ] **9.6 `helium rollback <app>`.** Keep the last few versions and switch back the same way.
  - Needs: 9.5
- [ ] **9.7 `helium set <app> ...`** to change a running app. Memory and CPU limits and domains apply live. Environment variables need a new process, so they go through the 9.5 update.
  - Needs: 9.5

**Watch and protect**

- [ ] **9.8 `helium status`.** One screen: each app's health, version, domain, and days left on its certificate. Warn when a renewal is overdue, so a failure is noticed weeks before the site breaks.
  - Needs: 7.4, 9.3
- [ ] **9.9 Alerts.** A systemd timer on each server checks certificates, disk space and crashed apps, then sends an email or webhook. A dead server can't report itself, so use an outside uptime check until the always-on manager in 11.9 exists.
  - Needs: 7.12, 9.8
- [ ] **9.10 Server safety check.** Warn if anything other than SSH, 80 and 443 is reachable from outside. Forwarded ports can bypass a firewall such as `ufw`, so recommend the provider's cloud firewall, SSH keys only, and regular updates.
  - Needs: 6.7, 9.2

**Explain itself**

- [ ] **9.11 Errors that suggest the fix.** Detect common mistakes and say what to change, such as "your app only listens on 127.0.0.1, so visitors can't reach it". Collect these from your own mistakes.
  - Needs: 9.3
- [ ] **9.12 `--dry-run`.** Shows what a deploy would change before changing anything.
  - Needs: 9.3

**Optional**

- [ ] **9.13 For learning: your own proxy.** Listens privately behind Caddy and picks the app by the `Host` header. Not needed for the rest of the phase. *(can wait)*
  - Needs: 9.1

**Read:** `socket(7)`, `tcp(7)`, `epoll(7)`, RFC 9112 (HTTP/1.1 message format)

**Work out:**
- How much of a request must your own proxy read before it knows where to send it?
- One connection can carry several requests. Can they be for different domains?
- An app only listens on `127.0.0.1` inside its container. Why can't the proxy reach it, and how should Helium explain that to the user?

**Done when:**
- [ ] Two apps on one server answer on two domains, over HTTPS, with no port typed anywhere.
- [ ] Only SSH, 80 and 443 are reachable from another machine.
- [ ] A static folder deploys with one command and no config file.
- [ ] A broken new version never takes the site down, and `rollback` restores the previous one.
- [ ] Updating one app doesn't restart any other app.
- [ ] `--dry-run` describes exactly what the real deploy then does, and changes nothing itself.
- [ ] A crashed app triggers an alert with nobody logged in.
- [ ] A certificate renews with nobody involved. Test with the issuer's staging environment.
- [ ] Redeploying during a constant stream of requests drops none of them.

**Reached M5: a site online with one command, updated without downtime.** Tick it in the milestone list and tag `v0.5`. This is the first version that delivers the mission.

### Phase 10: Images and data

Ready-made software such as databases and language runtimes, and keeping its data safe.

**Images**

- [ ] **10.1 `import`** a root filesystem tarball under a name.
  - Needs: 7.1
- [ ] **10.2 Metadata.** Default command, environment, working directory.
  - Needs: 10.1
- [ ] **10.3 OverlayFS.** Image as the read-only lower layer, a writable layer per container.
  - Needs: 8.1, 10.1
- [ ] **10.4 `images`, `rmi`, `export`.**
  - Needs: 10.3
- [ ] **10.5 Multiple layers,** stored by content hash and shared between images.
  - Needs: 10.4
- [ ] **10.6 Import `docker save` archives,** including their layers and metadata. This gives you real databases and language runtimes without any registry code.
  - Needs: 10.2, 10.5
- [ ] **10.7 `pull`** from a registry. Brings in HTTPS, tokens, JSON manifests and checksums, so budget for it. Use libcurl, verify every digest, and choose the image matching the server's processor. Until it works, 10.6 is enough for everything below.
  - Needs: 10.6

**Apps that need an image**

- [ ] **10.8 `deploy` for one language** you actually use, detected from its project file (such as `package.json`). Add others only when needed. Decide where dependencies get installed: your computer, the server, or a separate build container.
  - Needs: 9.5, 10.6

**Data**

- [ ] **10.9 Named volumes** managed by Helium, so data survives updates, rollbacks and `rm`. Deleting data needs its own explicit command.
  - Needs: 7.5, 8.1
- [ ] **10.10 `helium backup` and `restore`,** with a schedule and copies kept off the server. For databases, use their own dump tool or stop them first, since copying live files can give a broken backup.
  - Needs: 10.9
- [ ] **10.11 Secrets.** Passwords live in a file only root can read and reach the app as a mounted file. Never show them in `inspect`, logs or `--json`.
  - Needs: 7.4, 8.1

**Read:** the kernel's "Overlay Filesystem" document, the OCI image specification (layers and whiteouts)

**Work out:**
- How does OverlayFS represent a deleted file? How does a layer tarball represent it?
- A tarball contains `../../home/chris/.bashrc`. What does your importer do? What about a symlink followed by a file written through it?
- When is it safe to delete a layer?
- Old and new versions briefly run together. Why is that fine for a website but dangerous for a database using one data folder? What should Helium do for the database?

**Done when:**
- [ ] Ten containers from one image use almost no extra disk.
- [ ] Changes in one container never appear in another, or in the image.
- [ ] Malicious tarballs are rejected, with tests to prove it.
- [ ] A web app uses a database by name, and the database isn't reachable from outside.
- [ ] The database keeps its data through an update, and a backup restores on a different server.
- [ ] No secret appears in any Helium output.

**Reached M6: a real app with a database.** Tick it in the milestone list and tag `v0.6`.

### Phase 11: Managers and workers

- A **worker** is a server that hosts apps.
- A **manager** is any Helium terminal that watches and controls workers.
- An **ownertoken** links them. Whoever holds it controls that worker.

```bash
# on the server
helium worker init                    # prints an ownertoken once

# on your computer
helium manager add <ownertoken>       # linked
helium workers                        # health of every server
helium restart website --on server-a
```

**How the token works:** it bundles the worker's address, the worker's SSH host key fingerprint (so an impostor is detected) and a new SSH key. That key can only talk to Helium. It gives no shell. SSH provides the encryption and login, so there is no custom security protocol and no new public port.

**Workers never depend on a manager.** Apps keep running, restarting and renewing certificates with no manager connected.

- [ ] **11.1 Remote commands over plain SSH.** Run `helium ps --json` on each server with your normal login and merge the results. This proves the data format first, and can be done any time after Phase 7.
  - Needs: 7.4
- [ ] **11.2 The agent,** on each worker. The same program in a different mode (`helium agent`), not a second one. Listens on a local Unix socket only, runs a fixed list of commands, and streams stats and events.
  - Needs: 7.5, 11.1
- [ ] **11.3 `helium worker init`.** Creates a dedicated system user and a restricted key (`restrict` and `command=` in `authorized_keys`), then prints the ownertoken.
  - Needs: 11.2
- [ ] **11.4 `helium manager add`.** Checks the fingerprint, then replaces the token's key with one generated on the manager. A token copied from an old message is then useless.
  - Needs: 11.3
- [ ] **11.5 Live connection and heartbeat.** Show each worker as online, late or unreachable, with the time last heard from.
  - Needs: 11.4
- [ ] **11.6 Remote control:** `logs`, `restart`, `stop`, `set`, `rollback`, `deploy --to <worker>`.
  - Needs: 7.6, 9.6, 9.7, 11.4
- [ ] **11.7 List and revoke managers.** Needed before you rely on tokens. View-only tokens, for people who should see but not touch, can wait.
  - Needs: 11.4
- [ ] **11.8 Audit log** on the worker: which manager did what, and when. *(can wait)*
  - Needs: 11.6
- [ ] **11.9 Always-on manager.** Run a manager on a small server at a different provider or region, so missed heartbeats raise an alert while your laptop is off.
  - Needs: 9.9, 11.5
- [ ] **11.10 Stretch: recover a dead server** through the provider's API. Helium can't restart a machine it can't reach, but DigitalOcean can.
  - Needs: 11.5
- [ ] **11.11 Stretch: private network between servers** with WireGuard, so apps on different servers reach each other by name.
  - Needs: 8.9, 11.4

**Read:** `unix(7)`, `sshd(8)` (the `authorized_keys` format), `ssh_config(5)` (keepalives and connection sharing)

**Work out:**
- A worker goes silent. Is the server down, the agent down, or your own Wi-Fi? How could the manager tell these apart?
- The connection drops just after you send `restart`. Did it happen? Is it safe to send again?
- Two managers deploy different versions of one app at the same moment. Who wins?
- Manager and worker run different Helium versions. How does the protocol cope?

**Done when:**
- [ ] A new server is linked with one command on each side.
- [ ] Pulling a worker's network marks it unreachable within a minute, without delaying the others.
- [ ] Stopping the manager has no effect on any running app.
- [ ] A revoked manager is refused at once. If you built view-only tokens, they can't restart anything.
- [ ] The token's key can't open a shell or forward ports.
- [ ] Helium has opened no new public port for management.

**Reached M7: all your servers from one terminal.** Tick it in the milestone list and tag `v0.7`.

### Phase 12: Polish and release

- [ ] **12.1** Consistent options, help text and error messages
  - Needs: 9.12, 11.6
- [ ] **12.2** Config file for defaults
  - Needs: 9.4
- [ ] **12.3** Leak test: run 1,000 containers, then compare mounts, cgroups, descriptors, interfaces and disk
  - Needs: 8.11, 10.4
- [ ] **12.4** Failure test: force each setup step to fail in turn and check the cleanup
  - Needs: 8.11, 10.4
- [ ] **12.5** Startup time measured against Docker, then profiled
  - Needs: 10.3
- [ ] **12.6** Security review of your own code, with a written list of what Helium does **not** protect against
  - Needs: 11.7
- [ ] **12.7** Install target, documentation, `v1.0`
  - Needs: 12.1, 12.3, 12.4, 12.6

**Reached M8: released.** Tick it in the milestone list and tag `v1.0`.

### Later ideas

Good features that should wait until the basics are solid. Their needs are listed so you know when they become possible.

- [ ] **L1 Automatic rollback.** If a new version starts crashing within a few minutes of going live, switch back by itself.
  - Needs: 7.10, 9.6
- [ ] **L2 `helium move <app> --to <worker>`.** Back up, transfer and restart an app on another server.
  - Needs: 10.10, 11.6
- [ ] **L3 Sleeping apps.** Stop idle sites and start them on the next visit, to fit more on a small server.
  - Needs: 7.5, 9.2

---

## 5. Target CLI

| Command | Phase |
|---|---|
| `helium run -- <cmd>` | 2 |
| `helium run --rootfs <dir> -- <cmd>` | 4 |
| `helium run --memory 256m --cpus 0.5 ...` | 5 |
| `helium run --network host ...` | 6 (temporary) |
| `helium doctor` | 6 |
| `helium run -d ...`, `helium run -it ...` | 7 |
| `helium ps [-a]`, `inspect`, `stats`, `logs`, `start`, `stop`, `restart`, `pause`, `unpause`, `exec`, `rm`, `why` | 7 |
| `helium run --connect <name> ...`, `helium run -p 8080:80 ...` | 8 |
| `helium deploy <folder> [--domain <name>] [--dry-run]` | 9 |
| `helium status`, `helium set <app> ...`, `helium rollback <app>` | 9 |
| `helium run <image> [-- <cmd>]` | 10 |
| `helium import`, `pull`, `export`, `images`, `rmi` | 10 |
| `helium volume`, `helium secret`, `helium backup`, `helium restore` | 10 |
| `helium worker init`, `helium manager add <ownertoken>`, `helium workers` | 11 |
| `helium ps --all-workers`, `--on <worker>`, `--to <worker>` | 11 |

## 6. Testing

| Tool | Tests | Example |
|---|---|---|
| **Catch2 v3** | Logic inside the library, in C++ | `256m` parses to the right number of bytes |
| **Bats** | The real `helium` program, from the shell | `helium run -- sh -c 'exit 42'` returns 42 |
| **CTest** | Runs both with one command | `ctest --preset debug` |
| **GitHub Actions** | Runs everything on each push | |

**Why these:** most of Helium's behaviour is only visible from outside the program: exit codes, leftover mounts, processes. Bats tests exactly that and will do most of the work. Catch2 covers pure logic, works well with CMake, and is actively maintained. GoogleTest is an equally sound choice, but its main extra, mocking, matters little here: a fake kernel would only prove your code agrees with your own assumptions.

**Rules**

- Turn each "Done when" item into a Bats test where possible.
- **Host-unchanged check.** Record mounts, cgroups, processes and (from Phase 8) interfaces before each test and compare afterwards. Write it once in Phase 3, in the shared Bats setup and teardown.
- Give every test a timeout. Process bugs tend to hang rather than fail.
- Label tests that need root and keep them separate, so the normal run never needs `sudo`. A test that can't run should report "skipped", never "passed".
- Never let a forked child return into Catch2, or it runs the remaining tests a second time. Always end it with `exec` or `_exit`.
- Run root and networking tests one at a time. They share the host.

**Added later**

| Phase | Addition |
|---|---|
| 3 | GitHub's Ubuntu machines may restrict unprivileged user namespaces, as in Phase 6. Check before blaming your code |
| 6 | Run the Bats tests on the test server too |
| 10 | Fuzz the archive importer with Clang's libFuzzer. It reads files from strangers, so it's the riskiest parser you write |
| 11 | Kill connections halfway through commands and check nothing runs twice |

Debugging tools: `strace -f` (the most useful by far), `lsns`, `findmnt`, `nsenter`, `/proc/<pid>/status`, `/proc/<pid>/mountinfo`, `dmesg`.

AddressSanitizer can misbehave inside new namespaces or without `/proc`. If a run fails strangely, try a build without it before suspecting your code.

## 7. Environment

Checked on 2026-12-29: Ubuntu 26.04.1, kernel 6.18 (WSL2), GCC 15.2, CMake 4.2, systemd on, cgroups v2.

- Unprivileged user, PID, mount, UTS, IPC and network namespaces all work without `sudo`.
- The kernel has veth, nftables, NAT, OverlayFS, seccomp and the cgroup freezer. Bridge support is a module, so Phase 8 may need `sudo modprobe bridge`.
- Your user is delegated the `cpu`, `memory` and `pids` controllers, which covers Phase 5.

Not installed yet:

```bash
sudo apt install nftables                     # Phase 8
sudo apt install uidmap                       # Phase 8
sudo apt install clang                        # Phase 10, for fuzzing
```

A real server differs from WSL2, mainly in AppArmor and networking. From Phase 6 on, test on both.

WSL2 specifics:

- **All WSL distros share one kernel and one network namespace.** Docker Desktop's distro is installed too, so in Phase 8 its interfaces and rules can appear next to yours. Use distinct names and subnets, and quit Docker Desktop when debugging networking.
- Keep the project and container files in the Linux filesystem, never under `/mnt/c`. Ownership and OverlayFS don't behave properly there.
- `wsl --shutdown` in PowerShell is a full reset if you wreck networking or mounts. It stops every distro.

## 8. Principles

1. **Build from scratch.** Use kernel interfaces, don't wrap Docker or runc.
2. **Keep it lightweight.** Every dependency needs a reason.
3. **Always runnable.** Each step ends with something that works.
4. **Clean up everything,** especially when setup fails halfway.
5. **Security is a feature, with honest limits.** Never run untrusted code in Helium, and put nothing on the internet before Phase 5 is finished. After that, still treat it as a learning project: try it on a test server, and keep sites that matter on Docker or Podman until it is proven.
6. **Defaults over configuration.** If Helium can work something out, don't ask the user for it.
7. **Say what's wrong and how to fix it.** Clear explanations are what should set Helium apart.

## 9. Known limitations

These are accepted trade-offs, not bugs to fix.

- **Shared kernel.** A kernel bug can break isolation, so don't host code from strangers.
- **No failover.** Each app lives on one server. If it dies, the app is down until redeployed elsewhere.
- **Updates need spare memory,** because old and new versions briefly run together.
- **Databases have a short stop when updated,** because two copies can't share one data folder.
- **Small fleets.** Built for a handful of servers, perhaps dozens. Not hundreds.
- **An ownertoken is as powerful as a root password** for that worker's apps. Anyone who gets it before it is used controls them.
- **Silence only alerts you if a manager is running.** A sleeping laptop notices nothing.
- **Linux only,** and apps must match the server's processor type.

Automatic failover and scheduling across servers are what Kubernetes is for. Leaving them out keeps Helium simple.

## 10. Further reading

- *The Linux Programming Interface*, Michael Kerrisk. Covers Phases 1 and 2 thoroughly.
- "Namespaces in operation", a series on LWN.net by the same author.
- *Container Security*, Liz Rice. Also her talk "Containers From Scratch", which is in Go. Watch it after trying Phase 3 yourself.
- The OCI runtime specification, for how the real ones define a container.
- The source of `crun`, a real runtime in C. Good for comparing after you finish a phase.
