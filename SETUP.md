# Helium – Windows Setup

Follow these steps when setting up Helium on a new Windows computer.

## 1. Install WSL2 and Ubuntu

1. Open Windows Start Menu.
2. Search for **PowerShell**.
3. Right-click and select **Run as administrator**.
4. Run:

   ```powershell
   wsl --install -d Ubuntu
   ```

5. Restart Windows if prompted.
6. Open Ubuntu from the Start Menu.
7. Create your Linux username and password when prompted.

## 2. Install Development Tools

Inside the Ubuntu terminal, run:

```bash
sudo apt update && sudo apt upgrade -y
sudo apt install -y build-essential cmake git watchexec
```

## 3. Install Visual Studio Code

1. Download and install [Visual Studio Code](https://code.visualstudio.com/).
2. Open VS Code.
3. Install the **WSL** extension by Microsoft.

## 4. Get the Project

Inside Ubuntu:

```bash
mkdir -p ~/projects
cd ~/projects
git clone <REPOSITORY_URL> helium
cd helium
```

Replace `<REPOSITORY_URL>` with the Helium Git repository URL.

## 5. Open and Build

Open the project in VS Code:

```bash
code .
```

Configure and build:

```bash
cmake -S . -B build
cmake --build build
```

## 6. Start Development

Run the development watcher:

```bash
watchexec -w src -w include -w CMakeLists.txt -e cpp,hpp,txt -- 'cmake --build build --parallel && ./build/helium'
```

That's it! Leave the Ubuntu terminal running while developing. VS Code handles editing, and the watcher handles rebuilding and running Helium.