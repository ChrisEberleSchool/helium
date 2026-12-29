# Helium Design

Why Helium is the way it is. Look things up here, there is nothing to tick. The work itself is in [PLAN.md](../PLAN.md).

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

## Decisions

Settled on 2026-12-29. If one changes, update it here first, then the items it affects.

| Decision | Settled on | Why |
|---|---|---|
| Command syntax | `helium run [options] <image> -- <cmd> [args...]`. Until images exist: `helium run -- <cmd> [args...]` | Passing `"echo Hello"` as one string means writing a shell parser. Separate arguments go straight to `exec`. |
| Root or rootless | Rootless in Phases 3 to 7, including the first test server. Root mode on servers from Phase 8 | A mount mistake without root can't damage your system. Bridges and NAT need real root. In both modes, root inside a container must never be root on the server. |
| Public web traffic | Caddy faces the internet, Helium writes its config | Caddy is well tested and handles HTTPS certificates. Code that reads raw internet traffic is risky to expose early. |
| Daemon or no daemon | No daemon for running containers. One small monitor per detached container, supervised by systemd. Workers also run a small agent for remote control | Much simpler than Docker's model. If the agent dies, apps keep running. |
| Remote control | Managers and workers, linked by an ownertoken, over SSH | Encryption and login are already solved, and no new port is opened. |
| Error handling | `std::expected` everywhere, with one shared error type (see 1.5). Helium's own code doesn't throw | Nearly every line is a syscall that can fail, so failure should show in the function's signature. An exception must never escape a child after `fork` or `clone`. |
| State location | Chosen by mode, in one function. Rootless: `$XDG_RUNTIME_DIR/helium` and `~/.local/share/helium`. Root: `/run/helium` and `/var/lib/helium` | Runtime state should vanish on reboot, images should not. Mixing the modes would make `helium ps` show different containers with and without `sudo`, so print the mode in `helium version`. |
| Dependencies | None in the runtime until Phase 7, then nlohmann/json. Phase 10 adds libcurl, zlib and zstd. Helium also calls a few installed programs: `systemctl`, `newuidmap`, `nft`, `caddy`, `curl` and `ssh`. Catch2 and Bats are for tests only | Writing a JSON parser teaches little about containers. |
| Supported systems | 64-bit x86, kernel 6.8 or newer, cgroups v2, systemd. Tested on Ubuntu 24.04 and 26.04 and Debian 13 | Everything the plan uses is in 6.8. System call numbers differ per processor, so ARM waits until after `v1.0`. |
| Release builds | Made on Ubuntu 24.04 by GitHub Actions. Until then, the test server runs Ubuntu 26.04 like your WSL | A program built on a newer Ubuntu won't start on an older one, because the C library is newer. |
| PID 1 | Always Helium's own tiny init, with your command as its child | Most programs don't clean up orphans or react to SIGTERM when they are PID 1. |
| What `deploy` accepts | Ready-to-run files in Phase 9. From 10.13 also source code, built in a temporary container | Most projects have a build step, and asking people to run it themselves breaks the one-command promise. |
| App description | One [helium.conf](helium-conf.md) for the whole app. No Dockerfile or Compose support | One short file covers what needs several in Docker. An image built with Docker still works, so nobody is stuck. |
| Unusual projects | Add one line where the project differs. No conditions, loops or templates in the file | Real logic belongs in a script, which `build` can call. |
| Image format | OCI. Layers are stored by content hash, and `docker save` files are converted on import | It's the shared standard, so nearly every existing image works. |
| Container addresses | One bridge, `10.83.0.0/16`, IPv4 only | Caddy still serves visitors over IPv6. Containers don't need it. |
| Licence | Apache-2.0, added in 12.8 | Permissive and common for this kind of tool. Without a licence nobody else may legally use Helium. |

## Architecture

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

[STRUCTURE.md](../STRUCTURE.md) shows which folder each component belongs in.

Create each component when its phase starts. Empty classes made in advance usually have the wrong shape.

Two rules that pay off:

- **The CLI never makes container syscalls.** It builds a plain config struct and hands it to the runtime. This makes everything testable without parsing strings.
- **Every kernel resource has an owner.** File descriptors, mounts, cgroups and child processes each get released by exactly one thing (RAII), including on error paths.

### Who runs with which power

| | Rootless | Root mode |
|---|---|---|
| Used for | Development, and servers until Phase 8 | Servers from Phase 8 |
| Started with | `helium ...` | `sudo helium ...` |
| CLI and monitor run as | You | Root |
| Root in the container is really | You | An unused high UID, different for each container |
| Container files belong to | You | Root on disk, shown to the container through ID-mapped mounts |
| Network | None or the host's | Private, with bridge and NAT |

- Root mode uses its power only for setup: mounts, cgroups, network and ID maps. The container's program never has it.
- Anyone who can run `sudo helium` or reach the agent's socket effectively controls the server. Neither is ever open to ordinary users.
- The modes never share containers. Moving to root mode means creating the containers again.

## Target CLI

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
| `helium init`, `helium config` | 10 |
| `helium volume`, `helium secret`, `helium backup`, `helium restore` | 10 |
| `helium worker init`, `helium manager add <ownertoken>`, `helium workers` | 11 |
| `helium ps --all-workers`, `--on <worker>`, `--to <worker>` | 11 |

## Testing

| Tool | Tests | Example |
|---|---|---|
| **Catch2 v3** | Logic inside the library, in C++ | `256m` parses to the right number of bytes |
| **Bats** | The real `helium` program, from the shell | `helium run -- sh -c 'exit 42'` returns 42 |
| **CTest** | Runs both with one command | `ctest --preset debug` |
| **GitHub Actions** | Runs everything on each push | |

**Why these:** most of Helium's behaviour is only visible from outside the program: exit codes, leftover mounts, processes. Bats tests exactly that and will do most of the work. Catch2 covers pure logic, works well with CMake, and is actively maintained. GoogleTest is an equally sound choice, but its main extra, mocking, matters little here: a fake kernel would only prove your code agrees with your own assumptions.

**Rules**

- Turn each "Done when" line into a Bats test where possible.
- **Host-unchanged check.** Record mounts, cgroups, processes and (from Phase 8) interfaces before each test and compare afterwards. Write it once in Phase 3, in the shared Bats setup and teardown.
- Give every test a timeout. Process bugs tend to hang rather than fail.
- Label tests that need root and keep them separate, so the normal run never needs `sudo`. A test that can't run should report "skipped", never "passed".
- Never let a forked child return into Catch2, or it runs the remaining tests a second time. Always end it with `exec` or `_exit`.
- Run root and networking tests one at a time. They share the host.

**Added later**

| Phase | Addition |
|---|---|
| 3 | GitHub's Ubuntu machines restrict unprivileged user namespaces, as in Phase 6. Allow them in the job with `sudo sysctl kernel.apparmor_restrict_unprivileged_userns=0` |
| 6 | Run the Bats tests on the test server too |
| 7 | Run conflicting commands at the same time, kill Helium and its monitors at random moments, and damage a state file. It must report the damage, never crash or guess |
| 10 | Fuzz the archive importer, then the `helium.conf` parser, with Clang's libFuzzer. It reads files from strangers, so it's the riskiest parser you write |
| 11 | Kill connections halfway through commands and check nothing runs twice |

Debugging tools: `strace -f` (the most useful by far), `lsns`, `findmnt`, `nsenter`, `/proc/<pid>/status`, `/proc/<pid>/mountinfo`, `dmesg`.

AddressSanitizer can misbehave inside new namespaces or without `/proc`. If a run fails strangely, try the `plain` build before suspecting your code. Expect this from 3.8 on: its leak check needs `ptrace`, which a non-dumpable init and the seccomp filter both block. `ASAN_OPTIONS=detect_leaks=0` turns off only that check.

## Environment

Checked on 2026-12-29: Ubuntu 26.04.1, kernel 6.18 (WSL2), GCC 15.2, CMake 4.2, systemd on, cgroups v2.

- Unprivileged user, PID, mount, UTS, IPC and network namespaces all work without `sudo`.
- The kernel has veth, nftables, NAT, OverlayFS, seccomp and the cgroup freezer. Bridge support is a module, so Phase 8 may need `sudo modprobe bridge`.
- Your user is delegated the `cpu`, `memory` and `pids` controllers, which covers Phase 5.

Not installed yet:

```bash
sudo apt install nlohmann-json3-dev                                   # Phase 7
sudo apt install nftables uidmap                                      # Phase 8
sudo apt install zlib1g-dev libzstd-dev libcurl4-openssl-dev clang    # Phase 10
```

A real server differs from WSL2, mainly in AppArmor and networking. From Phase 6 on, test on both.

WSL2 specifics:

- **All WSL distros share one kernel and one network namespace.** Docker Desktop's distro is installed too, so in Phase 8 its interfaces and rules can appear next to yours. Use distinct names and subnets, and quit Docker Desktop when debugging networking.
- Keep the project and container files in the Linux filesystem, never under `/mnt/c`. Ownership and OverlayFS don't behave properly there.
- `wsl --shutdown` in PowerShell is a full reset if you wreck networking or mounts. It stops every distro.

## Principles

1. **Build from scratch.** Use kernel interfaces, don't wrap Docker or runc.
2. **Keep it lightweight.** Every dependency needs a reason.
3. **Always runnable.** Each step ends with something that works.
4. **Clean up everything,** especially when setup fails halfway.
5. **Security is a feature, with honest limits.** Never run untrusted code in Helium, and put nothing on the internet before Phase 5 is finished. After that, still treat it as a learning project: try it on a test server, and keep sites that matter on Docker or Podman until it is proven.
6. **Defaults over configuration.** If Helium can work something out, don't ask the user for it.
7. **Say what's wrong and how to fix it.** Clear explanations are what should set Helium apart.

## Known limitations

These are accepted trade-offs, not bugs to fix.

- **Shared kernel.** A kernel bug can break isolation, so don't host code from strangers.
- **No failover.** Each app lives on one server. If it dies, the app is down until redeployed elsewhere.
- **Updates need spare memory,** because old and new versions briefly run together.
- **Databases have a short stop when updated,** because two copies can't share one data folder. The same goes for any app with a writable volume.
- **Rollback doesn't undo database changes.** Restore a backup for that.
- **No disk limit per container by default.** An app can fill its volume.
- **Small fleets.** Built for a handful of servers, perhaps dozens. Not hundreds.
- **An ownertoken is as powerful as a root password** for that worker's apps. Anyone who gets it before it is used controls them.
- **Silence only alerts you if a manager is running.** A sleeping laptop notices nothing.
- **Linux only,** and apps must match the server's processor type.

Automatic failover and scheduling across servers are what Kubernetes is for. Leaving them out keeps Helium simple.

## Further reading

- *The Linux Programming Interface*, Michael Kerrisk. Covers Phases 1 and 2 thoroughly.
- "Namespaces in operation", a series on LWN.net by the same author.
- *Container Security*, Liz Rice. Also her talk "Containers From Scratch", which is in Go. Watch it after trying Phase 3 yourself.
- The OCI runtime specification, for how the real ones define a container.
- The source of `crun`, a real runtime in C. Good for comparing after you finish a phase.
