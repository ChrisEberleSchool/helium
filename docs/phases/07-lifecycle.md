# Phase 7: Lifecycle

Afterwards, Helium can manage many containers. Tick items off in [PLAN.md](../../PLAN.md), not here.

## Items

### 7.1 IDs and state

A directory per container holding config and status. Each has a random ID and a name, from `--name` or generated. Write files atomically (temp file, `fsync`, then rename), and put a format version in each so later releases can read old ones.

*Needs 4.8*

### 7.2 Locking

Every command that changes a container holds a lock (`flock`) on its directory.

- A second one waits up to 10 seconds, then says what is busy.
- The kernel drops the lock if Helium dies, so there are no stale locks to detect.
- The monitor doesn't hold it while the app runs.

*Needs 7.1*

### 7.3 State machine

Draw it from the table below. A command used in the wrong state explains why and changes nothing.

What each command does in each state. "Removed" isn't a state, the container is simply gone.

| Command | Created | Running | Paused | Stopped |
|---|---|---|---|---|
| `start` | yes | no | no | yes |
| `stop` | no | yes | yes, unpauses first | already done, succeeds |
| `restart` | no | yes | yes, unpauses first | yes, same as `start` |
| `pause` / `unpause` | no | `pause` | `unpause` | no |
| `exec` | no | yes | no | no |
| `rm` | yes | only with `--force` | only with `--force` | yes |
| `logs`, `inspect`, `why` | yes | yes | yes | yes |

*Needs nothing*

### 7.4 Detached mode (`-d`)

A monitor process outlives the CLI, waits on the container, and records its exit code.

*Needs 2.4, 3.8, 7.1, 7.2, 7.3*

### 7.5 `ps`, `ps -a`, `inspect`, `stats`

Build each with a `--json` option. Phase 11 depends on it.

*Needs 5.4, 7.4*

### 7.6 `stop`, `start`, `restart`, `rm`

Follow the table in 7.3. `stop` uses the same SIGTERM, wait, SIGKILL steps as 2.5.

*Needs 5.5, 7.4*

### 7.7 `logs`

The monitor writes output to a file with a time on each line. It keeps three files of 10 MB, so a noisy app can't fill the disk.

*Needs 7.4*

### 7.8 `pause` and `unpause` (optional)

Build them using the cgroup freezer.

*Needs 7.6*

### 7.9 `exec`

Join a running container with `setns`. One of the best steps for understanding namespaces.

*Needs 5.9, 7.4*

### 7.10 Interactive mode (`-it`) (optional)

Pseudo-terminal, raw mode, window resizing.

*Needs 3.8, 4.5*

### 7.11 Restart policy

The monitor restarts a crashed container after 1 second, then doubles the wait up to 1 minute. Ten minutes without a crash resets it. A normal exit or `stop` is not a crash.

*Needs 7.6*

### 7.12 systemd supervision

Replaces the hand-written service from Phase 6.

- One template, `helium@.service`, runs each monitor as its own service, so it starts on boot and is restarted if it dies.
- If a monitor dies, systemd also kills its container and both start again cleanly.
- Use `Delegate=yes` and `DelegateSubgroup=`, so monitor and container sit in separate cgroups.
- Rootless mode needs `loginctl enable-linger`, or everything stops when you log out.

*Needs 6.4, 7.11*

### 7.13 `helium why <name>`

Explains why a container stopped, such as "ran out of memory at 3:12, limit 256 MB". Record the reason at the moment it happens, since it can't be worked out later.

*Needs 5.3, 7.4*

## Read

`setsid(2)`, `daemon(7)`, `setns(2)`, `flock(2)`, `rename(2)`, `pty(7)`, `termios(3)`, `proc_pid_stat(5)`

## Questions

Try each one before opening the answer.

<details>
<summary>Your state file says PID 4321 is running. How do you know it is still the same process and not a reused PID?</summary>

Also save its start time (field 22 of `/proc/<pid>/stat`) and the boot ID (`/proc/sys/kernel/random/boot_id`). All three must match. While running, the monitor holds a pidfd, which can never point to a different process.

</details>

<details>
<summary>Two terminals run <code>helium rm</code> on the same container. What happens?</summary>

One gets the lock and removes it. The other waits, then finds it gone and says "no such container". After getting a lock, always read the state again, and check that the directory still exists.

</details>

<details>
<summary>What should <code>helium ps</code> show if the monitor was killed with SIGKILL?</summary>

Whatever is true, not what the file says. Compare with the saved PID, start time and boot ID. With systemd, it shows "restarting" for a moment, then "running". Without it, "stopped", with "monitor was killed" as the reason.

</details>

<details>
<summary>With <code>exec</code>, why do you have to fork after joining the PID namespace?</summary>

For the same reason as `unshare`: joining only affects children created afterwards.

</details>

## Done when

- Start three containers, stop one, remove it, and `ps -a` is right at every step.
- After `wsl --shutdown`, no container is wrongly shown as running.
- `stop`, `rm` and `restart` run on one container at the same moment, 100 times over, never leave a broken state or a stray process.
- After `kill -9` on the `helium` command halfway through `start`, the next command tidies up and works.
- A container that always crashes is retried with growing delays, not in a tight loop.
- A container marked for boot is running again after a restart.
- `helium why` tells apart a normal exit, a crash, running out of memory, and being stopped by you.
- After `kill -9` on a monitor, the app recovers by itself with no stray processes left.
- If you built `-it`: it gives a shell where Ctrl+C, tab completion and `vi` work, and your terminal is normal afterwards.
