# Helium

Lightweight non agentically coded alternative to docker using CMake and C++20.

## Getting Started

1. Open the Windows Start Menu.
2. Search for **Ubuntu** and open the terminal.
3. Navigate to the project:

   ```bash
   cd ~/projects/helium
   ```

4. Open the project in VS Code:

   ```bash
   code .
   ```

5. Install dependencies (first time only):

   ```bash
   sudo apt update
   sudo apt install build-essential cmake watchexec
   ```

## Development

Start the development watcher in the Ubuntu terminal:

```bash
watchexec -w src -w include -w CMakeLists.txt -e cpp,hpp,txt -- 'cmake --build build --parallel && ./build/helium'
```

Leave it running. Whenever you save a source file, Helium automatically rebuilds and runs. Build errors appear in the terminal.

## Manual Build

```bash
cmake -S . -B build
cmake --build build
./build/helium
```