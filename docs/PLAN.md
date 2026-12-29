# Helium Plan

**This is the only file you tick.** Build the first unticked line, then tick it.

- Lines are in working order. Skip anything marked optional.
- Commit the tick together with the code, using the item's number: `1.3: add argument parser`.
- **Details** opens the phase's file, with everything you need for each item.
- To add an item, put a line here and a section with the same number in the phase's file.
- **Finish** and **Release** lines are a check that it all works together. Only tick one once it does.

## Phase 1: Foundation

[Details](docs/phases/01-foundation.md). Afterwards, Helium can understand what you type.

- [x] 1.0 Project setup
- [x] 1.1 Build hygiene
- [ ] 1.2 Test setup
- [ ] 1.3 Argument parser
- [ ] 1.4 Command routing
- [ ] 1.5 Errors and logging
- [ ] 1.6 File descriptor wrapper
- [ ] **Finish Phase 1:** everything under "Done when" works

## Phase 2: Processes

[Details](docs/phases/02-processes.md). Afterwards, Helium can run a program and report how it went.

- [ ] 2.1 Launch and wait
- [ ] 2.2 Exit codes
- [ ] 2.3 Report exec failure properly
- [ ] 2.4 Capture output
- [ ] 2.5 Signals
- [ ] 2.6 Cleanup
- [ ] **Release v0.1:** everything under "Done when" works

## Phase 3: Namespaces

[Details](docs/phases/03-namespaces.md). Afterwards, Helium can hide the host from a program.

- [ ] 3.1 Explore by hand
- [ ] 3.2 UTS namespace
- [ ] 3.3 User namespace
- [ ] 3.4 PID namespace
- [ ] 3.5 Mount namespace
- [ ] 3.6 IPC namespace
- [ ] 3.7 Network namespace
- [ ] 3.8 A minimal init
- [ ] **Finish Phase 3:** everything under "Done when" works

## Phase 4: Filesystem

[Details](docs/phases/04-filesystem.md). Afterwards, Helium can run a program inside Alpine.

- [ ] 4.1 Get a root filesystem
- [ ] 4.2 `chroot` first
- [ ] 4.3 `pivot_root`
- [ ] 4.4 Essential mounts
- [ ] 4.5 Device nodes
- [ ] 4.6 Volumes
- [ ] 4.7 Read-only root
- [ ] 4.8 Environment and working directory
- [ ] **Release v0.2:** everything under "Done when" works

## Phase 5: Limits and hardening

[Details](docs/phases/05-limits-and-hardening.md). Afterwards, Helium can contain a misbehaving program.

- [ ] 5.1 Explore cgroups by hand
- [ ] 5.2 Delegation
- [ ] 5.3 Limits
- [ ] 5.4 Usage reporting
- [ ] 5.5 Cgroup cleanup
- [ ] 5.6 Default limits
- [ ] 5.7 `no_new_privs` and capabilities
- [ ] 5.8 Mask sensitive paths
- [ ] 5.9 Seccomp filter
- [ ] **Finish Phase 5:** everything under "Done when" works

## Phase 6: First real site

[Details](docs/phases/06-first-real-site.md). Afterwards, Helium can serve a real website.

- [ ] 6.1 `--network host`
- [ ] 6.2 Prepare a cheap test server
- [ ] 6.3 Run a small web server
- [ ] 6.4 Keep it running
- [ ] 6.5 Put Caddy in front
- [ ] 6.6 Update the app twice by hand
- [ ] 6.7 `helium doctor`
- [ ] **Release v0.3:** everything under "Done when" works

## Phase 7: Lifecycle

[Details](docs/phases/07-lifecycle.md). Afterwards, Helium can manage many containers.

- [ ] 7.1 IDs and state
- [ ] 7.2 Locking
- [ ] 7.3 State machine
- [ ] 7.4 Detached mode (`-d`)
- [ ] 7.5 `ps`, `ps -a`, `inspect`, `stats`
- [ ] 7.6 `stop`, `start`, `restart`, `rm`
- [ ] 7.7 `logs`
- [ ] 7.8 `pause` and `unpause` (optional)
- [ ] 7.9 `exec`
- [ ] 7.10 Interactive mode (`-it`) (optional)
- [ ] 7.11 Restart policy
- [ ] 7.12 systemd supervision
- [ ] 7.13 `helium why <name>`
- [ ] **Release v0.4:** everything under "Done when" works

## Phase 8: Networking

[Details](docs/phases/08-networking.md). Afterwards, Helium can keep apps apart, or connect them on purpose.

- [ ] 8.1 Unprivileged UID ranges
- [ ] 8.2 Build a network by hand
- [ ] 8.3 veth pair
- [ ] 8.4 Bridge
- [ ] 8.5 Addresses
- [ ] 8.6 NAT
- [ ] 8.7 DNS
- [ ] 8.8 Port forwarding (optional)
- [ ] 8.9 Container to container
- [ ] 8.10 Closed by default
- [ ] 8.11 Network cleanup
- [ ] **Finish Phase 8:** everything under "Done when" works

## Phase 9: Web apps

[Details](docs/phases/09-web-apps.md). Afterwards, Helium can put a site online with one command.

- [ ] 9.1 The port convention and readiness
- [ ] 9.2 Domains and HTTPS through Caddy
- [ ] 9.3 `deploy` for a single program, then a static folder
- [ ] 9.4 Optional `helium.conf`
- [ ] 9.5 Update without downtime
- [ ] 9.6 `helium rollback <app>`
- [ ] 9.7 `helium set <app> ...`
- [ ] 9.8 `helium status`
- [ ] 9.9 Alerts
- [ ] 9.10 Server safety check
- [ ] 9.11 Errors that suggest the fix
- [ ] 9.12 `--dry-run`
- [ ] 9.13 For learning: your own proxy (optional)
- [ ] **Release v0.5:** everything under "Done when" works

## Phase 10: Images and data

[Details](docs/phases/10-images-and-data.md). Afterwards, Helium can build and run a whole web app, database included, with one command.

- [ ] 10.1 `import`
- [ ] 10.2 Metadata
- [ ] 10.3 OverlayFS
- [ ] 10.4 `images`, `rmi`, `export`
- [ ] 10.5 Multiple layers
- [ ] 10.6 Import `docker save` and OCI archives
- [ ] 10.7 `pull`
- [ ] 10.8 `deploy` for one language
- [ ] 10.9 Named volumes
- [ ] 10.10 `helium backup` and `restore`
- [ ] 10.11 Secrets
- [ ] 10.12 Disk limit per container (optional)
- [ ] **Release v0.6:** everything under "Done when: images and data" works
- [ ] 10.13 Build from source
- [ ] 10.14 Several services in one `helium.conf`
- [ ] 10.15 One domain, several services
- [ ] 10.16 `helium config`
- [ ] 10.17 `helium init`
- [ ] **Release v0.7:** everything under "Done when: whole apps" works

## Phase 11: Managers and workers

[Details](docs/phases/11-managers-and-workers.md). Afterwards, Helium can manage every server from your terminal.

- [ ] 11.1 Remote commands over plain SSH
- [ ] 11.2 The agent
- [ ] 11.3 `helium worker init`
- [ ] 11.4 `helium manager add`
- [ ] 11.5 Live connection and heartbeat
- [ ] 11.6 Remote control
- [ ] 11.7 List and revoke managers
- [ ] 11.8 Audit log (optional)
- [ ] 11.9 Always-on manager
- [ ] 11.10 Recover a dead server (optional)
- [ ] 11.11 Private network between servers (optional)
- [ ] **Release v0.8:** everything under "Done when" works

## Phase 12: Release

[Details](docs/phases/12-release.md). Afterwards, Helium can be installed and used by others.

- [ ] 12.1 Consistent interface
- [ ] 12.2 Config file
- [ ] 12.3 Leak test
- [ ] 12.4 Failure test
- [ ] 12.5 Startup time
- [ ] 12.6 Security review
- [ ] 12.7 Test every supported system
- [ ] 12.8 Package and publish
- [ ] **Release v1.0:** everything under "Done when" works

## Later ideas

Not part of the plan. Leave them until after `v1.0`.

- **Automatic rollback.** If a new version starts crashing within a few minutes of going live, switch back by itself.
- **`helium move <app> --to <worker>`.** Back up, transfer and restart an app on another server.
- **Sleeping apps.** Stop idle sites and start them on the next visit, to fit more on a small server.
- **AppArmor profile per container,** as a second wall behind namespaces and seccomp.
