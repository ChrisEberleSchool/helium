# Phase 9: Web apps

Afterwards, Helium can put a site online with one command. Tick items off in [PLAN.md](../../PLAN.md), not here.

Automate the annoying list from Phase 6. `deploy` runs files that are ready to run. Building from source comes in 10.13. Until then, if your project has a build step, run it first and deploy the result, such as `./dist`. Until remote deploys arrive in 11.6, copy the folder to the server (`rsync`) and run `deploy` there. The target:

```bash
helium deploy ./website --domain example.com
```

**The port rule:** every container has its own network, so every app can use the same internal port without clashing. Helium always sets `PORT=8080` inside, and the app listens there. Nobody picks or remembers port numbers. `-p` remains for unusual cases.

## Deploy

### 9.1 The port convention and readiness

Set `PORT=8080`.

- An app is ready once it accepts connections and is still running 3 seconds later.
- If `health = /path` is set, that page must also answer with a 2xx or 3xx code.
- Not ready within 60 seconds means the deploy failed, and the message includes the last log lines.

*Needs 4.8, 8.5*

### 9.2 Domains and HTTPS through Caddy

Caddy runs directly on the server.

- Helium generates one file, `/etc/caddy/helium.caddy`, which the main Caddyfile imports.
- It runs `caddy validate` before every reload and keeps the old file if that fails.
- Put Caddy's admin access on a Unix socket, so apps can't reach it.
- A reload keeps normal requests but cuts WebSockets, so set `stream_close_delay` to 5 minutes.
- Caddy gets and renews the certificates.
- Keep its data directory on permanent storage, or every rebuild requests new certificates and can hit the issuer's rate limits.

*Needs 6.5, 7.1, 9.1*

### 9.3 `deploy` for a single program, then a static folder

Neither needs an image.

- Each version gets its own folder.
- A folder with `index.html` is a static site: Caddy serves it directly, with no container.
- A folder with one executable is a program, and more than one needs `start` in `helium.conf`.
- The program must be statically linked until images arrive in Phase 10; say so if it isn't.
- Programs get a read-only root, with `/tmp` for scratch files.

*Needs 5.6, 5.8, 5.9, 7.12, 8.7, 8.10, 8.11, 9.2*

### 9.4 Optional `helium.conf`

A small file in the project folder, for when detection is wrong. One `name = value` per line: `start`, `domain`, `memory`, `cpus`, `health`, `grace`. Options typed on the command line win over the file. Phase 10 adds `[sections]` for several services, so leave room for them in the parser.

*Needs 9.3*

## Update and change

### 9.5 Update without downtime

Running `deploy` again starts the new version beside the old one, waits until it is ready, switches Caddy over, lets open requests finish, then stops the old one: wait `grace` (30 seconds by default), send SIGTERM, then SIGKILL after 10 more.

- WebSockets still open then are closed, and browsers normally reconnect to the new version.
- Apps with long connections can raise `grace`.
- If the new version never becomes ready, the old one keeps serving.
- Only that app is touched.
- A second deploy of the same app is refused while one is running (the 7.2 lock).

*Needs 9.3*

### 9.6 `helium rollback <app>`

Keep the last three versions and switch back the same way. It brings back files and settings, not data: if the new version changed the database's structure, the old one may not understand it. Print that warning when the app is connected to a database.

*Needs 9.5*

### 9.7 `helium set <app> ...`

A command to change a running app. Memory and CPU limits and domains apply live. Environment variables need a new process, so they go through the 9.5 update.

*Needs 9.5*

## Watch and protect

### 9.8 `helium status`

One screen: each app's health, version, domain, and days left on its certificate. Warn when a renewal is overdue, so a failure is noticed weeks before the site breaks.

*Needs 7.5, 9.3*

### 9.9 Alerts

A systemd timer on each server checks certificates, disk space and crashed apps, then calls a webhook, using the `curl` program.

- Most chat and alerting services accept those.
- Helium sends no email itself.
- Warn at 80% disk use.
- A dead server can't report itself, so use an outside uptime check until the always-on manager in 11.9 exists.

*Needs 7.13, 9.8*

### 9.10 Server safety check

Warn if anything other than SSH, 80 and 443 is reachable from outside. Forwarded ports can bypass a firewall such as `ufw`, so recommend the provider's cloud firewall, SSH keys only, and regular updates.

*Needs 6.7, 9.2*

## Explain itself

### 9.11 Errors that suggest the fix

Detect common mistakes and say what to change, such as "your app only listens on 127.0.0.1, so visitors can't reach it". Collect these from your own mistakes.

*Needs 9.3*

### 9.12 `--dry-run`

Shows what a deploy would change before changing anything.

*Needs 9.3*

## Optional

### 9.13 For learning: your own proxy (optional)

Listens privately behind Caddy and picks the app by the `Host` header. Not needed for the rest of the phase.

*Needs 9.1*

## Read

`socket(7)`, `tcp(7)`, `epoll(7)`, RFC 9112 (HTTP/1.1 message format)

## Questions

Try each one before opening the answer.

<details>
<summary>How much of a request must your own proxy read before it knows where to send it?</summary>

Everything up to and including the `Host` header, which can be anywhere in the headers. In practice, read to the blank line that ends them, with a size limit. Then send on everything you've read.

</details>

<details>
<summary>One connection can carry several requests. Can they be for different domains?</summary>

Yes. Look at `Host` for every request, not once per connection.

</details>

<details>
<summary>An app only listens on <code>127.0.0.1</code> inside its container. Why can't the proxy reach it, and how should Helium explain that to the user?</summary>

Every network namespace has its own localhost, and the proxy arrives through the container's other address. Helium can spot this by reading `/proc/<pid>/net/tcp` and say: "your app only listens on 127.0.0.1. Make it listen on 0.0.0.0."

</details>

## Done when

- Two apps on one server answer on two domains, over HTTPS, with no port typed anywhere.
- Only SSH, 80 and 443 are reachable from another machine.
- A static folder deploys with one command and no config file.
- An app that opens its port and then crashes is never given traffic.
- A WebSocket open during a deploy to another app stays open.
- Two deploys of one app at once: one works, the other is refused clearly.
- A broken new version never takes the site down, and `rollback` restores the previous one.
- Updating one app doesn't restart any other app.
- `--dry-run` describes exactly what the real deploy then does, and changes nothing itself.
- A crashed app triggers an alert with nobody logged in.
- A certificate renews with nobody involved. Test with the issuer's staging environment.
- Redeploying during a constant stream of requests drops none of them.
