# Helium

Lightweight non agentically coded alternative to docker using CMake and C++23.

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

On a new computer, follow [SETUP.md](SETUP.md) first.

## Development

Start the development watcher in the Ubuntu terminal:

```bash
watchexec -w src -w CMakeLists.txt -e cpp,hpp,txt -- 'cmake --build --preset debug && ./build/helium'
```

Leave it running. Whenever you save a source file, Helium automatically rebuilds and runs. Build errors appear in the terminal.

## Manual Build

```bash
cmake --preset debug
cmake --build --preset debug
./build/helium
```

## Before Committing

```bash
./check.sh
```

## Methodologies

I wanted to build something with a real use. For me I hated using docker and found the setup cumbersome. 

My philosophy here is to go back and forth with ai agents to construct a plan and architecture for the project. Once that is complete, I then code the software following the workitem plan constructed earlier. This will allow me to gain a full understanding of the system. Realistically, I don't foresee this project being widely adopted. But, it will definitely give me a leg up in knowledge gained and help me produce better webapps in the future for clients.

### Project Structure

How the code is organised and how to add to it: [STRUCTURE.md](STRUCTURE.md).

### Project Plan

The full plan is in [PLAN.md](PLAN.md). Useful places to start:

- [Milestones](PLAN.md#milestones)
- [How to use the worksheet](PLAN.md#how-to-use-this-worksheet)
- [Roadmap and work items](PLAN.md#4-roadmap)
