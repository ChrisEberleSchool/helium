# Phase 6: First real site

Afterwards, Helium can serve a real website. Tick items off in [PLAN.md](../../PLAN.md), not here.

A short phase with one aim: **a small harmless web app, running in your own container, on a real test server.** Everything around the container is done by hand, so you learn what Helium should automate.

## Items

### 6.1 `--network host`

Use the server's own network instead of a private one. Leave out the `/sys` mount in this mode: the kernel refuses it without a private network, and web apps don't need it. Temporary, until Phase 8.

*Needs 4.4*

### 6.2 Prepare a cheap test server

Ubuntu 26.04, 64-bit x86. SSH keys only, and a cloud firewall allowing only SSH, 80 and 443.

*Needs nothing*

### 6.3 Run a small web server

Run it in a Helium container, as an ordinary user. A statically linked program is easiest, since it needs no image.

*Needs 3.8, 4.5, 4.8, 5.5, 5.6, 5.8, 5.9, 6.1, 6.2*

### 6.4 Keep it running

Do this with a systemd service you write yourself. A system service with `User=` set to an ordinary user and `Delegate=yes`, or the Phase 5 limits won't work.

*Needs 6.3*

### 6.5 Put Caddy in front

It is installed normally on the server with a hand-written config.

*Needs 6.3*

### 6.6 Update the app twice by hand

Do it, and write down every annoying step. That list is the specification for Phase 9.

*Needs 6.4, 6.5*

### 6.7 `helium doctor`

Checks a machine for everything Helium needs (kernel version, user namespaces, AppArmor, cgroups, delegation) and says in plain words how to fix what's missing. Start with whatever went wrong on your test server.

*Needs 1.5, 5.2, 6.2*

## Read

`systemd.service(5)`, `systemd.resource-control(5)` (delegation), Caddy's reverse proxy documentation

## Watch out for

- Ubuntu servers usually restrict unprivileged user namespaces through AppArmor, which your WSL kernel does not. If Phase 3 code fails only on the server, look there first. The clean fix is an AppArmor profile for Helium, not turning the protection off.
- On the host network, an app listening on all addresses is only protected by the firewall. Listen on `127.0.0.1`.
- Build Helium on the same Ubuntu version as the server, or it may refuse to start there.
- The container can reach everything on the server's localhost. Put no secrets on this server.

## Done when

- The site loads over HTTPS from your phone.
- It comes back by itself after the server reboots.
- The app runs as an unprivileged user with its limits applied.
- You have a written list of what was annoying.
- `helium doctor` passes on the server, and explains the problem when you break something on purpose.
