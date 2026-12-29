# Phase 12: Release

Afterwards, Helium can be installed and used by others. Tick items off in [PLAN.md](../../PLAN.md), not here.

## Items

### 12.1 Consistent interface

Consistent options, help text and error messages.

*Needs 9.12, 11.6*

### 12.2 Config file

For defaults: `/etc/helium/helium.conf`, or `~/.config/helium/helium.conf` when rootless. Same format as 9.4.

*Needs 9.4*

### 12.3 Leak test

Run 1,000 containers, then compare mounts, cgroups, descriptors, interfaces and disk.

*Needs 8.11, 10.4*

### 12.4 Failure test

Force each setup step to fail in turn and check the cleanup.

*Needs 8.11, 10.4*

### 12.5 Startup time

Measure it against Docker, then find and fix the slowest step.

*Needs 10.3*

### 12.6 Security review

Review your own code, with a written list of what Helium does **not** protect against.

*Needs 11.7*

### 12.7 Test every supported system

Run every test on each supported system, and 200 containers at once on one of them.

*Needs 8.11, 10.4*

### 12.8 Package and publish

A `.deb` package on GitHub Releases, the licence, documentation, `v1.0`. Updating keeps apps running. Uninstalling removes Helium but keeps data unless you purge.

*Needs 12.1, 12.2, 12.3, 12.4, 12.6, 12.7*

## Done when

- Someone else can install Helium from the documentation alone and put a site online.
- Every test passes on every supported system.
