# helium.conf

One file that describes a whole app. This is the target for Phase 10, not something that works yet.

**The idea:** start with nothing, and add a line only where your project is unusual.

## 1. No file

A folder with an `index.html`, or one program, needs no file.

```bash
helium deploy ./website --domain example.com
```

## 2. A normal web app

Run `helium init` and answer its questions, or write this yourself:

```ini
[frontend]
folder = ./frontend
use    = node:22
build  = npm ci && npm run build
serve  = dist
domain = example.com

[backend]
folder  = ./backend
use     = node:22
build   = npm ci
start   = node server.js
domain  = example.com/api
connect = database

[database]
use    = postgres:17
data   = /var/lib/postgresql/data
secret = POSTGRES_PASSWORD
```

```bash
helium deploy ./myapp
```

The backend reaches the database at `database:5432`. There are no networks, ports or start order to set up.

## 3. An unusual one

Add only the lines that differ:

```ini
[backend]
build   = apt-get update && apt-get install -y ffmpeg && npm ci
prepare = npm run migrate
memory  = 2g
health  = /healthz

[worker]
folder  = ./backend
use     = node:22
build   = npm ci
start   = node worker.js
connect = database
```

## 4. Beyond that

- **Long or complicated build?** Put it in a script: `build = ./build.sh`.
- **Already have a Dockerfile?** Build it with Docker and use the result: `use = ./backend.tar` (from `docker save`), or its name in a registry.

## Every setting

Only `use` or `folder` is needed. `helium config` shows what the rest will be.

| Setting | Meaning | If left out |
|---|---|---|
| `folder` | Where the service's files are | The project folder |
| `use` | The image to run in | Guessed from the files |
| `build` | Command that prepares the files | Nothing is built |
| `start` | Command that runs the service | The image's own command |
| `serve` | Folder of finished files, served without a container | Runs `start` instead |
| `prepare` | Runs once before a new version goes live | Nothing |
| `domain` | Public address, may include a path | Private |
| `connect` | Services it may reach, separated by commas | None |
| `port` | Port the service listens on | 8080 for your code, the image's own otherwise |
| `data` | Folder kept in a volume, surviving updates | Nothing is kept |
| `env` | `NAME=value`, one per line, may be repeated | None |
| `secret` | Name of a secret, given as a file. `NAME_FILE` holds its path, which many official images read | None |
| `secret-env` | Same, but as a normal variable, for apps that can't read files | None |
| `memory`, `cpus` | Limits | 512 MB, no CPU limit |
| `health` | Page that must answer before visitors arrive | Accepting connections is enough |
| `grace` | Time to finish open requests when replaced | 30 seconds |

A value never contains a password. If a secret isn't stored yet, `deploy` asks for it once.

## What it can't fix

- **Code that connects to `localhost`.** Inside a container that means the container itself. Use the service's name, such as `database`.
- **Undoing database changes.** `rollback` restores the app, not the data. Back up first.
