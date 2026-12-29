# Phase 1: Foundation

Afterwards, Helium can understand what you type. Tick items off in [PLAN.md](../../PLAN.md), not here.

## Items

### 1.0 Project setup

C++23 project, CMake, VS Code + WSL2, auto rebuild, GitHub repository.

### 1.1 Build hygiene

Warnings on (`-Wall -Wextra -Wpedantic`), a Debug build with AddressSanitizer and UBSan, and `compile_commands.json` for the editor. Split the code into a library plus a thin `main`, so tests can link the library.

*Needs 1.0*

### 1.2 Test setup

Catch2 for unit tests, Bats for testing the real binary, both run by `ctest`.

- Add a GitHub Actions job on `ubuntu-24.04` that builds and tests every push, using `g++-14` because the default is too old for `<print>`.
- Linting stays in `check.sh`.
- See [Testing](../design.md#testing).

*Needs 1.1*

### 1.3 Argument parser

Your first real tests. Handle global options, a subcommand, that command's options, and everything after `--` left untouched.

*Needs 1.2*

### 1.4 Command routing

Map a name to a handler. Include `help` and `version`.

*Needs 1.3*

### 1.5 Errors and logging

A syscall error should carry which operation failed, on what, and the `errno` text.

- Leave room for a hint on how to fix it.
- Logs go to stderr so stdout stays clean for output.
- Add `--debug`.

*Needs 1.1*

### 1.6 File descriptor wrapper

A move-only type that closes on destruction. You will use it in every later phase.

*Needs 1.5*

## Read

`errno(3)`, `open(2)` (the `O_CLOEXEC` part), `close(2)`

## Questions

Try each one before opening the answer.

<details>
<summary>Why must <code>errno</code> be saved before doing anything else, including logging?</summary>

Almost any library call can overwrite it, including the ones that write your log line. You'd then report the wrong error.

</details>

<details>
<summary>What goes wrong if your descriptor wrapper is copyable?</summary>

Two objects own the same number. The first one destroyed closes it. The second closes it again, and by then that number may belong to a different file.

</details>

## Done when

- `helium`, `helium help`, `helium nonsense` and `helium run` with no command all behave sensibly, with non-zero exit codes for errors.
- `helium run --flag -- ls --flag` keeps the two `--flag`s apart.
- One `ctest` command runs both the Catch2 and Bats tests, with sanitizers on, locally and on GitHub.
- Breaking the parser on purpose makes a test fail.
