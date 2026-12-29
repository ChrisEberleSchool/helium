# Phase 2: Processes

Afterwards, Helium can run a program and report how it went. Tick items off in [PLAN.md](../../PLAN.md), not here.

## Items

### 2.1 Launch and wait

`fork`, `execvp`, `waitpid`. The child inherits the terminal.

*Needs 1.4, 1.5*

### 2.2 Exit codes

Return the child's code. Use the shell conventions: `128 + signal` if killed, `127` not found, `126` not executable. Docker uses `125` for failures in the runtime itself.

*Needs 2.1*

### 2.3 Report exec failure properly

The parent should know that `exec` failed and why, rather than guessing from an exit code. A close-on-exec pipe is the classic solution.

*Needs 1.6, 2.1*

### 2.4 Capture output

Pipes for stdout and stderr, read at the same time. Keep inherited stdio as the default for `run`; capture is for tests now and `logs` later.

*Needs 1.6, 2.1*

### 2.5 Signals

Pass on signals sent to Helium itself. Skip a Ctrl+C from the terminal, because the child already got it. To stop: SIGTERM, wait 10 seconds, then SIGKILL.

*Needs 2.1*

### 2.6 Cleanup

No zombies and no leaked descriptors, on any path.

*Needs 2.2, 2.3, 2.4, 2.5*

## Read

`fork(2)`, `execve(2)`, `waitpid(2)`, `pipe(7)`, `poll(2)`, `signal(7)`, `signal-safety(7)`, `signalfd(2)`, `pidfd_open(2)`, `credentials(7)` (process groups)

## Questions

Try each one before opening the answer.

<details>
<summary>If you read all of stdout and then all of stderr, which program makes you hang forever?</summary>

One that writes more to stderr than the pipe holds (usually 64 KB) before closing stdout. It waits for you to empty stderr, and you wait for stdout to end. Use `poll` on both.

</details>

<details>
<summary>Why does a read never reach end-of-file if the parent keeps the write end open?</summary>

End-of-file means nobody can write any more. The parent's own copy of the write end counts as a possible writer, so close it straight after `fork`.

</details>

<details>
<summary>Ctrl+C goes to the whole foreground process group. Does your child get SIGINT twice?</summary>

Yes, if you also forward it. The terminal sends it to both of you. Read signals with `signalfd` and check `ssi_code`: `SI_KERNEL` came from the terminal, so skip it. `SI_USER` came from `kill`, so forward it.

</details>

<details>
<summary>Which functions are safe between <code>fork</code> and <code>exec</code>? (<code>clone(2)</code> in Phase 3 makes this matter more.)</summary>

Only those listed in `signal-safety(7)`, such as `write`, `dup2`, `close` and `_exit`. Another thread may have held the memory allocator's lock during the fork, and in the child nobody will ever release it. Prepare strings and argument lists before forking. A single-threaded program has more freedom, but this habit is the safe one.

</details>

<details>
<summary>Why should the child call <code>_exit</code> rather than <code>exit</code> when <code>exec</code> fails?</summary>

`exit` runs the parent's cleanup code in the child and prints any buffered output a second time. `_exit` just ends the process.

</details>

## Done when

- `helium run -- echo Hello from Helium` prints it and returns 0.
- `helium run -- sh -c 'exit 42'; echo $?` prints 42.
- `helium run -- doesnotexist` gives a clear error and 127.
- A test that captures several MB on both stdout and stderr completes.
- Ctrl+C on `helium run -- sleep 100` leaves nothing behind in `ps`.
- `ls -l /proc/self/fd` run through Helium shows no unexpected descriptors.
