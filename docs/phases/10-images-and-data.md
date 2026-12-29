# Phase 10: Images and data

Afterwards, Helium can build and run a whole web app, database included, with one command. Tick items off in [PLAN.md](../../PLAN.md), not here.

Ready-made software such as databases and language runtimes, and keeping its data safe.

## Images

### 10.1 `import`

Store a root filesystem tarball under a name.

*Needs 7.1*

### 10.2 Metadata

Default command, entrypoint, environment, working directory and user, using the OCI names.

*Needs 10.1*

### 10.3 OverlayFS

Image as the read-only lower layer, a writable layer per container.

*Needs 8.1, 10.1*

### 10.4 `images`, `rmi`, `export`

List images, delete one, or save one as a tarball. `rmi` refuses while a container uses the image.

*Needs 10.3*

### 10.5 Multiple layers

Keep them stored by content hash and shared between images. Write SHA-256 yourself, checked against the published test values. A layer may be deleted once no image or container lists it; `rmi` holds a lock while it checks.

*Needs 10.4*

### 10.6 Import `docker save` and OCI archives

Read them, including their layers and metadata. This gives you real databases and language runtimes without any registry code.

*Needs 10.2, 10.5*

### 10.7 `pull`

Download an image from a registry.

- Brings in HTTPS, tokens, JSON manifests and checksums, so budget for it.
- Use libcurl, verify every digest, and choose the image matching the server's processor.
- Until it works, 10.6 is enough for everything below.

*Needs 10.6*

## Apps that need an image

### 10.8 `deploy` for one language

Pick a language you actually use. Helium detects it from its project file, such as `package.json`.

- Helium picks a matching official image and runs your start command in it.
- For now, dependencies must already be in the folder, installed on Linux (WSL counts), because some contain compiled code.
- If they're missing, say which command to run. 10.13 removes this step.
- Add other languages only when needed.

*Needs 9.5, 10.6*

## Data

### 10.9 Named volumes

Storage managed by Helium, so data survives updates, rollbacks and `rm`.

- Only `helium volume rm <name>` deletes data.
- It refuses while a container uses the volume, and asks you to type the name.
- An app with a writable volume is updated by stopping the old version first, so two copies never share the data.

*Needs 7.6, 8.1*

### 10.10 `helium backup` and `restore`

Backups are scheduled by a systemd timer, with a copy sent to another machine over SSH.

- For databases, give their own dump tool: `helium backup database -- pg_dump ...` runs it inside the container and saves its output.
- Without a command, Helium stops the app, copies the volume and starts it again.
- Store a checksum, check it before restoring, and keep the last seven.
- Backups aren't encrypted, so keep them somewhere private.
- Back up before every database upgrade or structure change.

*Needs 7.2, 7.9, 10.9*

### 10.11 Secrets

Passwords live in a file only root can read and reach the app as a file in `/run/secrets`, kept in memory (tmpfs) and never written to the image. Never show them in `inspect`, logs or `--json`.

*Needs 7.5, 8.1*

### 10.12 Disk limit per container (optional)

Set it with `--disk`, using project quotas for space and file count. Works only where the filesystem supports them, so `helium doctor` checks. It can wait: read-only roots, log limits and the 80% warning cover most of it.

*Needs 6.7, 10.3*

## Whole apps

[helium-conf.md](../helium-conf.md) shows the finished file. Build towards it.

### 10.13 Build from source

Run the `build` line in a temporary container made from the `use` image, with the project copied to `/app`.

- What the build changes is saved as a layer on top of the image, and the app runs from that. So `apt-get install` in a build line simply works.
- With `serve`, only that folder is kept, and Caddy serves it.
- The build gets internet access, but no secrets, no volumes and no way to reach other apps. Limit it to 2 GB of memory and 15 minutes.
- Keep a cache folder per service for downloaded packages. Skip the build if neither the files nor its settings changed.
- A failed build changes nothing that is running. Show the command, its last lines and its exit code.

*Needs 10.5, 10.8*

### 10.14 Several services in one `helium.conf`

One `[section]` per service, with every setting listed in [helium-conf.md](../helium-conf.md#every-setting). A file without sections still means one service, as in 9.4.

- `connect` does three things: opens the network one way, makes the name work as an address, and sets the start order.
- Work out the order from the `connect` lines. If they form a circle, name the services in it and stop.
- Start each service once the ones it needs are **ready** (9.1), not just started.
- Visitors move over only when every service is ready. If one fails, the old version keeps serving.
- Only services that changed are rebuilt and restarted. `rollback` puts the whole app back.
- `prepare` runs once before the new version goes live, for database changes. If it fails, the deploy stops.

*Needs 8.10, 9.6, 10.9, 10.11, 10.13*

### 10.15 One domain, several services

`domain = example.com/api` sends that path to a service and the rest elsewhere. The longest match wins. The path is passed on unchanged. Two services claiming the same address is an error.

*Needs 9.2, 10.14*

### 10.16 `helium config`

Prints every setting Helium will use for a project, including the ones nobody wrote, and where each came from: the file, a guess or a default. To change one, copy its line into `helium.conf`. Unknown settings are errors, with the closest real name suggested.

*Needs 10.14*

### 10.17 `helium init`

Looks at a project, asks about what it can't tell, and writes `helium.conf`.

- Start with the project types you use. Look for folders with a `package.json`, its `build` and `start` scripts, and database packages such as `pg`.
- Every question has a suggested answer, so pressing Enter all the way through gives a sensible file.
- Never overwrite an existing file. Never guess where a database keeps its data without showing it.
- It only writes the file. Someone who writes it by hand gets exactly the same result.

*Needs 10.15, 10.16*

## Read

The kernel's "Overlay Filesystem" document, the OCI image specification (layers and whiteouts)

## Questions

Try each one before opening the answer.

<details>
<summary>How does OverlayFS represent a deleted file? How does a layer tarball represent it?</summary>

OverlayFS uses a character device numbered 0/0 with the file's name. A layer uses an empty file called `.wh.<name>`. The importer translates one to the other. For a directory replaced completely, it's the `trusted.overlay.opaque` attribute and a `.wh..wh..opq` file.

</details>

<details>
<summary>A tarball contains <code>../../home/chris/.bashrc</code>. What does your importer do? What about a symlink followed by a file written through it?</summary>

Reject the whole archive for the first. For the second, open every path with `openat2` and `RESOLVE_IN_ROOT`, so a symlink can never lead outside the folder. Checking the text of the path isn't enough.

</details>

<details>
<summary>When is it safe to delete a layer?</summary>

When no image and no container lists it, checked while holding the image store's lock so nothing new can start using it.

</details>

<details>
<summary>Old and new versions briefly run together. Why is that fine for a website but dangerous for a database using one data folder? What should Helium do for the database?</summary>

A website mostly just reads its files. Two databases writing to the same data folder corrupt it. Helium stops the old one first whenever an app has a writable volume.

</details>

## Done when: images and data

- Ten containers from one image use almost no extra disk.
- Changes in one container never appear in another, or in the image.
- Malicious tarballs are rejected, with tests to prove it.
- A web app uses a database by name, and the database isn't reachable from outside.
- The database keeps its data through an update, and a backup restores on a different server.
- A damaged backup is refused before it overwrites anything.
- Removing an app never removes its data.
- No secret appears in any Helium output.

## Done when: whole apps

- A project with a frontend, a backend and Postgres goes from `helium init` to live with one `deploy`, with nothing else installed on the server.
- The backend starts only after the database is ready, without the file mentioning any order.
- The browser can't reach the backend's port or the database directly.
- Changing only the frontend doesn't restart the backend or the database.
- A failed build or `prepare` leaves the old version serving.
- A project that needs an extra system package works by changing one line.
