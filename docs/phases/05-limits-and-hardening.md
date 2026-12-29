# Phase 5: Limits and hardening

Afterwards, Helium can contain a misbehaving program. Tick items off in [PLAN.md](../../PLAN.md), not here.

Namespaces alone are not a security boundary. This phase adds the rest.

## Cgroups v2

### 5.1 Explore cgroups by hand

Work in `/sys/fs/cgroup`: make a group, set a limit, move a shell into it.

*Needs nothing*

### 5.2 Delegation

Run Helium in a cgroup your user is allowed to manage. While developing, `systemd-run --user --scope -p Delegate=yes` provides one.

*Needs 5.1*

### 5.3 Limits

`--memory`, `--cpus`, `--pids-limit`.

*Needs 3.3, 5.2*

### 5.4 Usage reporting

The data behind a future `helium stats`.

*Needs 5.3*

### 5.5 Cgroup cleanup

Remove the cgroup, including a container that is still running. See `cgroup.kill`.

*Needs 5.3*

### 5.6 Default limits

512 MB of memory, no swap and 512 processes unless told otherwise, so one leaking app can't take down the server. No CPU limit by default.

*Needs 5.3*

## Hardening

### 5.7 `no_new_privs` and capabilities

Set `no_new_privs`, then drop every capability except `CHOWN`, `DAC_OVERRIDE`, `FOWNER`, `FSETID`, `KILL`, `SETUID`, `SETGID` and `NET_BIND_SERVICE`. Database images need most of these to start.

*Needs 4.4*

### 5.8 Mask sensitive paths

Hide paths such as `/proc/kcore` and `/proc/sys`.

*Needs 4.4*

### 5.9 Seccomp filter

Block one harmless call first, to see it work.

- Then build the real one before Phase 6: an allow list based on Docker's default profile, with anything unlisted refused.
- Check the processor type first, and answer `clone3` with `ENOSYS` so programs fall back to `clone`.

*Needs 5.7*

## Read

`cgroups(7)`, the kernel's "Control Group v2" document, `capabilities(7)`, `prctl(2)`, `seccomp(2)`

## Questions

Try each one before opening the answer.

<details>
<summary>What is the "no internal processes" rule, and how does it shape your cgroup tree?</summary>

Apart from the root, a cgroup can't both contain processes and hand out controllers such as memory to its children. So processes live only in the leaves: one leaf for the monitor, another for the container.

</details>

<details>
<summary>How do you make sure the process is limited before it runs any user code?</summary>

Make the child wait on a pipe. The parent creates the cgroup, writes the limits and moves the child in, then lets it go. `clone3` with `CLONE_INTO_CGROUP` can start it there directly.

</details>

<details>
<summary>If you only set <code>memory.max</code>, what happens with swap?</summary>

The app spills into swap and gets very slow instead of being stopped, and uses more in total than you allowed. Set `memory.swap.max` to 0 as well.

</details>

<details>
<summary>In what order must you drop capabilities, set <code>no_new_privs</code> and install the filter? What breaks in other orders?</summary>

Finish all mounts and other setup first. Then drop capabilities from the bounding set (this needs `SETPCAP`), change user if needed, reduce the remaining sets, set `no_new_privs`, install the filter, then `exec`. Without `no_new_privs`, installing a filter needs `SYS_ADMIN`, which you've just dropped. Install the filter too early and it blocks your own setup.

</details>

## Done when

- With the filter on, `mount` and `unshare` are refused, while Alpine's shell and basic commands work.
- A process allocating past its limit is OOM-killed, and Helium says so (`memory.events`).
- A container started with no options still has a memory limit.
- A CPU burner with `--cpus 0.5` sits near 50% in `top`.
- With `--pids-limit` set, a loop spawning many `sleep`s fails inside while the host is unaffected.
- `/proc/self/status` inside shows reduced `CapEff`, `NoNewPrivs: 1` and `Seccomp: 2`.
- No Helium cgroups remain after exit.
