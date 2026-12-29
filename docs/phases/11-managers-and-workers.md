# Phase 11: Managers and workers

Afterwards, Helium can manage every server from your terminal. Tick items off in [PLAN.md](../../PLAN.md), not here.

- A **worker** is a server that hosts apps.
- A **manager** is any Helium terminal that watches and controls workers.
- An **ownertoken** links them. Whoever holds it controls that worker.

```bash
# on the server
helium worker init                    # prints an ownertoken once

# on your computer
helium manager add <ownertoken>       # linked
helium workers                        # health of every server
helium restart website --on server-a
```

**How the token works:** it bundles the worker's address, the worker's SSH host key fingerprint (so an impostor is detected) and a new SSH key. That key can only talk to Helium. It gives no shell. SSH provides the encryption and login, so there is no custom security protocol and no new public port.

**Workers never depend on a manager.** Apps keep running, restarting and renewing certificates with no manager connected.

## Items

### 11.1 Remote commands over plain SSH

Run `helium ps --json` on each server with your normal login and merge the results. This proves the data format first, and can be done any time after Phase 7.

*Needs 7.5*

### 11.2 The agent

It runs on each worker.

- The same program in a different mode (`helium agent`), not a second one.
- Runs as root under systemd, because it manages root-mode containers.
- Listens on a local Unix socket only, open to root and the `helium` user.
- Runs a fixed list of commands, and streams stats and events.
- Messages are JSON, one per line, starting with a protocol number.
- Different numbers mean a clear "update Helium on ..." and nothing runs.
- Each request has an ID, and the agent remembers recent ones, so a repeat after a lost connection never runs twice.

*Needs 7.6, 11.1*

### 11.3 `helium worker init`

Creates a system user called `helium` and a restricted key (`restrict` and `command=` in `authorized_keys`) that only connects to the agent, then prints the ownertoken. An unused token expires after an hour (`expiry-time=`).

*Needs 11.2*

### 11.4 `helium manager add`

Checks the fingerprint, then replaces the token's key with one generated on the manager. A token copied from an old message is then useless.

*Needs 11.3*

### 11.5 Live connection and heartbeat

Uses the normal `ssh` program.

- A heartbeat every 10 seconds: late after 20, unreachable after 45.
- If every worker goes silent at once, say that your own connection is probably down.
- Show each worker as online, late or unreachable, with the time last heard from.

*Needs 11.4*

### 11.6 Remote control

Support `logs`, `restart`, `stop`, `set`, `rollback`, `deploy --to <worker>`. Deploy sends the folder as a tar archive over the same SSH connection. If two managers deploy one app at once, the first wins and the second is refused.

*Needs 7.7, 9.6, 9.7, 11.4*

### 11.7 List and revoke managers

Revoking removes the key and closes any open connection. Needed before you rely on tokens. View-only tokens, for people who should see but not touch, can wait.

*Needs 11.4*

### 11.8 Audit log (optional)

Keep one on the worker: which manager did what, and when.

*Needs 11.6*

### 11.9 Always-on manager

Run a manager on a small server at a different provider or region, so missed heartbeats raise an alert while your laptop is off.

*Needs 9.9, 11.5*

### 11.10 Recover a dead server (optional)

Do it through the provider's API. Helium can't restart a machine it can't reach, but DigitalOcean can.

*Needs 11.5*

### 11.11 Private network between servers (optional)

Build it with WireGuard, so apps on different servers reach each other by name.

*Needs 8.9, 11.4*

## Read

`unix(7)`, `sshd(8)` (the `authorized_keys` format), `ssh_config(5)` (keepalives and connection sharing)

## Questions

Try each one before opening the answer.

<details>
<summary>A worker goes silent. Is the server down, the agent down, or your own Wi-Fi? How could the manager tell these apart?</summary>

If all workers went silent together, it's probably you. If SSH still connects but the agent doesn't answer, it's the agent. If SSH fails for only that one, it's the server or its network, and you can't tell which from here.

</details>

<details>
<summary>The connection drops just after you send <code>restart</code>. Did it happen? Is it safe to send again?</summary>

You can't know, so make repeating it safe. Send it again with the same request ID. If the agent already did it, it returns the old result.

</details>

<details>
<summary>Two managers deploy different versions of one app at the same moment. Who wins?</summary>

Whoever gets the app's lock first. The other is refused and told a deploy is already running, so nobody's version is silently replaced.

</details>

<details>
<summary>Manager and worker run different Helium versions. How does the protocol cope?</summary>

The first message carries a protocol number. If they differ, nothing runs and Helium says which side to update. The number only changes when the messages do, so most updates don't matter.

</details>

## Done when

- A new server is linked with one command on each side.
- Pulling a worker's network marks it unreachable within a minute, without delaying the others.
- Cutting the connection halfway through `restart` and sending it again restarts the app once.
- Stopping the manager has no effect on any running app.
- A revoked manager is refused at once. If you built view-only tokens, they can't restart anything.
- The token's key can't open a shell or forward ports.
- Helium has opened no new public port for management.
