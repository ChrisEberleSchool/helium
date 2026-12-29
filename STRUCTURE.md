# Project Structure

How Helium's code is organised, from the first line to `v1.0`. [PLAN.md](PLAN.md) says **what** to build next. This says **where it goes** and **how to add it**.

## The one question

> **Is it a command someone can type, like `helium run`?**
> **Yes:** it's a feature. **No:** it's core.

```
helium/
├── src/
│   ├── main.cpp         the list of commands, nothing else
│   ├── features/        WHAT Helium can do: one part per command
│   └── core/            HOW it does it, split into seven areas
├── tests/               Bats tests that run the real program
├── CMakeLists.txt       the only CMake file, for the whole project
└── check.sh             run before every commit
```

Only `main.cpp` exists in `src/` today. Create a folder when its first file needs it.

**A part** is one name with up to three files, side by side. VS Code shows them as one line.

| File | Holds |
|---|---|
| `mounts.hpp` | What other files may use. Read this first |
| `mounts.cpp` | How it works |
| `mounts.test.cpp` | Its unit tests |

## The areas of core

Listed from lowest to highest. **An area may use itself and anything above it in this table, never below.**

| Area | Its job | Likely parts | Starts in |
|---|---|---|---|
| `base` | Tools everything needs. Knows nothing about containers | errors, log, args, commands, file_descriptor, paths, atomic_file, lock, json | Phase 1 |
| `isolation` | One kernel feature per part | process, namespaces, id_map, init, mounts, rootfs, cgroups, capabilities, seccomp, terminal | Phase 2 |
| `network` | Connecting containers | netlink, bridge, addresses, firewall, dns | Phase 8 |
| `storage` | Images and data on disk | images, layers, archive, registry, volumes, secrets | Phase 10 |
| `containers` | Combines the areas above into a container, and keeps track of it | runtime, state, monitor, logs, supervision | Phase 3 |
| `apps` | Websites built from containers | deploy, versions, caddy, health, config, build, alerts, backup | Phase 9 |
| `remote` | Other servers | ownertoken, ssh, agent, workers, audit | Phase 11 |

The part names are suggestions. The areas and their order are the fixed part.

**Not sure which area?** Pick the highest row in the table that already has everything the part needs.

## Who may include whom

```
main.cpp  →  features  →  core
```

- **Features never include each other.** If two need the same code, move it into core.
- **Core never includes a feature.**
- **Keep features thin.** They read the options, call core, and print the result. This matters in Phase 11: the agent has to restart and deploy apps too, and it can only do that if the real work is in core.

You don't have to memorise this. `tests/structure.sh` checks it and tells you how to fix each problem.

## Your daily loop

1. **Pick** the first unticked item in [PLAN.md](PLAN.md) and read its part of the phase file. Where a shell tool exists (`unshare`, `mount`, `ip`), try it by hand first.
2. **Start the watcher** and leave it running:

   ```bash
   watchexec -w src -w CMakeLists.txt -e cpp,hpp,txt -- 'cmake --build --preset debug && ./build/helium'
   ```

3. **Add the part** (steps below) and write the smallest version that works. Then break it on purpose: wrong path, no permission, killed halfway.
4. **Add a test.**
5. **Run `./check.sh`.** It builds, tests, checks the structure and looks for likely bugs.
6. **Tick the item in `PLAN.md`** and commit the tick with the code. Nothing else needs ticking.

Keep a `NOTES.md` with what surprised you. "Why did this return EPERM?" is most of the learning here.

## Add something new

This example adds a `double` command. The maths is core, the command is a feature.

**1. The core part.** Start each header with one line saying what it's for.

`src/core/base/maths.hpp`

```cpp
// Core: simple number helpers.
#pragma once

namespace helium {

int double_it(int value);

}  // namespace helium
```

`src/core/base/maths.cpp`

```cpp
#include "core/base/maths.hpp"

namespace helium {

int double_it(int value) {
    return value * 2;
}

}  // namespace helium
```

**2. The feature.**

`src/features/double.hpp`

```cpp
// Feature: `helium double` prints a doubled number.
#pragma once

namespace helium {

int double_command();

}  // namespace helium
```

`src/features/double.cpp`

```cpp
#include "features/double.hpp"

#include <print>

#include "core/base/maths.hpp"

namespace helium {

int double_command() {
    std::println("{}", double_it(21));
    return 0;
}

}  // namespace helium
```

**3. A unit test** for logic inside core.

`src/core/base/maths.test.cpp`

```cpp
#include "core/base/maths.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("double_it doubles") {
    REQUIRE(helium::double_it(21) == 42);
}
```

**4. A Bats test** for what the user sees. `$HELIUM` is the program that was just built.

`tests/double.bats`

```bash
#!/usr/bin/env bats

@test "double prints 42" {
    run "$HELIUM" double
    [ "$status" -eq 0 ]
    [ "$output" = "42" ]
}
```

**5. List the files** at the top of `CMakeLists.txt`:

```cmake
set(HELIUM_SOURCES
    src/core/base/maths.cpp
    src/features/double.cpp
)

set(HELIUM_UNIT_TESTS
    src/core/base/maths.test.cpp
)

set(HELIUM_BATS_TESTS
    tests/double.bats
)
```

**6. Connect the command** in `main.cpp`. Item 1.4 of the plan builds the proper command list.

## CMake

**You never need another CMake file.** One `CMakeLists.txt` covers the whole plan. Day to day you only add a line to one of its three lists.

There are three ways to build:

| Preset | Folder | Use it for |
|---|---|---|
| `debug` | `build/` | Everyday work. Stops at the first memory bug it finds |
| `plain` | `build-plain/` | `strace`, `gdb`, or when the sanitizers act up inside a namespace |
| `release` | `build-release/` | Servers |

```bash
cmake --preset release            # first time only
cmake --build --preset release
```

These are the only times the plan should need more than a new line in a list:

| When | Change |
|---|---|
| 1.4 | Give `project()` a version for `helium version` to print |
| Phase 6 | Link the C++ library into the release build, so it runs on servers with an older one. The C library can't be handled this way, so build on the same Ubuntu version as the server, or an older one |
| Phase 7 | Add the JSON library (nlohmann/json) |
| Phase 8 | Add a fourth list for Bats tests that need root, labelled `root`, so they only run with `sudo ctest --preset debug -L root` |
| Phase 10 | Add zlib and zstd (10.5), libcurl (10.7) and a fuzzing program |
| 12.8 | Add install rules |

Each is a few lines in the same file. Files that aren't code, such as a systemd service or AppArmor profile, go in a `packaging/` folder when you first need one.

## Include rules

`CMakeLists.txt` decides what gets compiled. `#include` only lets a file see what another part offers.

1. **Write the path from `src/`:** `#include "core/base/maths.hpp"`. Never use `../`.
2. **A `.cpp` includes its own header first.**
3. **Include what you use.** If a file uses `std::string`, it includes `<string>` itself.
4. **Every header has `#pragma once`** after its one-line description.
5. **Never include a `.cpp` file.**
6. **Never write `using namespace` in a header.**

## When it won't build

Fix the first error first. The rest are often caused by it.

| Error | Usual cause |
|---|---|
| `No such file or directory` on an include | Path isn't written from `src/`, or there's a typo |
| `'X' was not declared` | Missing `#include`, or missing `helium::` |
| `'X' is not a member of 'std'` | Missing standard header, such as `<string>` |
| `undefined reference to X` | Its `.cpp` isn't in `CMakeLists.txt`, or the function was never written |
| `multiple definition of X` | A function body is in a header without `inline`, or a `.cpp` was included |
| `'X' does not name a type`, but you included it | Two headers include each other. Move the shared piece into its own part |

## Keeping it readable

- **One part, one job.** If you need "and" to describe it, split it.
- **No `utils` or `helpers`.** Name a part after what it does.
- **Keep private helpers in the `.cpp`,** inside `namespace { }`.
- **No folders inside an area or inside `features/`.** If a part gets long, split it into two parts.
- **Closely related commands can share a part,** such as `pause` and `unpause`.

| Thing | Style | Example |
|---|---|---|
| Files | `snake_case` | `file_descriptor.cpp` |
| Classes and structs | `PascalCase` | `FileDescriptor` |
| Functions and variables | `snake_case` | `exit_code` |
| Private members | trailing underscore | `path_` |

## Why not...

- **C++ modules?** The editor (clangd) can't follow them in this GCC setup, so you'd lose error checking.
- **A separate `include/` folder?** That's for libraries other projects use. Helium is a program.
- **A CMake file per folder?** It spreads one short list over many files.
