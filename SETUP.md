# Helium: Windows Setup

Follow these steps when setting up Helium on a new Windows computer.

## 1. Install WSL2 and Ubuntu

1. Open the Windows Start Menu.
2. Search for **PowerShell**.
3. Right-click and select **Run as administrator**.
4. Run:

   ```powershell
   wsl --install -d Ubuntu
   ```

5. Restart Windows if prompted.
6. Open Ubuntu from the Start Menu.
7. Create your Linux username and password when prompted.

## 2. Install the Development Tools

Inside the Ubuntu terminal, run:

```bash
sudo apt update && sudo apt upgrade -y
sudo apt install -y build-essential cmake ninja-build git gdb clangd clang-tidy curl catch2 bats shellcheck strace
```

Check the compiler:

```bash
g++ --version
```

Helium uses C++23, so this needs to be version 14 or newer.

## 3. Install watchexec

This rebuilds Helium whenever you save. It isn't in Ubuntu's package list, so install it with Rust:

```bash
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
. "$HOME/.cargo/env"
cargo install watchexec-cli
```

Press Enter to accept the defaults when the Rust installer asks. The last command takes a few minutes.

## 4. Install Visual Studio Code

1. On Windows, download and install [Visual Studio Code](https://code.visualstudio.com/).
2. Open VS Code and install the **WSL** extension by Microsoft.
3. Close and reopen the Ubuntu terminal so it can find the `code` command.

## 5. Get the Project

Inside Ubuntu:

```bash
mkdir -p ~/projects
cd ~/projects
git clone https://github.com/ChrisEberleSchool/helium.git
cd helium
```

Keep it in the Linux filesystem as shown, not under `/mnt/c`.

## 6. Build

```bash
cmake --preset debug
cmake --build --preset debug
./build/helium
```

It should build without errors, and Helium should start.

Do this before opening the editor. The build creates `build/compile_commands.json`, which tells the editor how Helium is compiled.

## 7. Open in VS Code

Install the clangd extension on the WSL side, then open the project:

```bash
code --install-extension llvm-vs-code-extensions.vscode-clangd
code .
```

The bottom-left corner should say **WSL: Ubuntu**. The editor settings are already in the project.

To check that it works, type `int x = "bad";` inside `main()`. It should get a red underline. Delete it afterwards.

If it doesn't, press `Ctrl+Shift+P` and run **clangd: Restart language server**.

## 8. Start Development

Run the development watcher:

```bash
watchexec -w src -w CMakeLists.txt -e cpp,hpp,txt -- 'cmake --build --preset debug && ./build/helium'
```

Leave the terminal running while developing. VS Code handles editing, and the watcher handles rebuilding and running Helium.

## Before You Commit

```bash
./check.sh
```

It builds Helium, runs every test, checks the project structure and looks for likely bugs. Ignore the "warnings generated" counts, which come from the standard library. It ends with "All good" if there is nothing to fix.

## Next

Read [STRUCTURE.md](STRUCTURE.md) for where code goes, then start on [PLAN.md](PLAN.md).
