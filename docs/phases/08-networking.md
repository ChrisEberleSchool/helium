# Phase 8: Networking

Afterwards, Helium can keep apps apart, or connect them on purpose. Tick items off in [PLAN.md](../../PLAN.md), not here.

Needs `sudo`, which changes the security picture, so item 8.1 comes before any networking. The mapping from Phase 3 maps container root to whoever runs Helium. Under `sudo` that is the server's real root.

Build the network by hand with `ip` and `nft` first, and write the commands down. That script is your specification.

## Items

### 8.1 Unprivileged UID ranges

Give each container its own 65,536 UIDs, counting up from 1879048192, a range systemd leaves unused.

- Stop at 4,000 containers.
- Record the range in `/etc/subuid` and `/etc/subgid` so other tools avoid it.
- Use ID-mapped mounts to make files match, so images are never copied or re-owned.
- Rootless mode can't use those, so there `newuidmap` maps your own `/etc/subuid` range.

*Needs 3.3, 4.6*

### 8.2 Build a network by hand

Make two namespaces, a veth pair, a bridge, NAT.

*Needs nothing*

### 8.3 veth pair

Create one, with one end moved into the container.

*Needs 3.7, 8.1, 8.2*

### 8.4 Bridge

Call it `helium0`, created on demand.

*Needs 8.3*

### 8.5 Addresses

A simple allocator with locking, plus the default route.

- `10.83.0.1` is the bridge.
- If `10.83.0.0/16` is already in use, stop and say so; a config setting changes it.
- Set `ping_group_range` in the container's network, or `ping` fails without `NET_RAW`.

*Needs 7.1, 8.4*

### 8.6 NAT

Set up NAT and IP forwarding.

*Needs 8.5*

### 8.7 DNS

Write the container's `resolv.conf`. Copy the server's real DNS servers from `/run/systemd/resolve/resolv.conf`, since the usual `127.0.0.53` doesn't work inside a container. Without that file, use `/etc/resolv.conf`.

*Needs 8.6*

### 8.8 Port forwarding (optional)

Publish a port with `-p 8080:80`. It can wait: web apps are reached through Caddy instead.

*Needs 8.6*

### 8.9 Container to container

Connect them by IP first, then by name, so an app connects to `database` and never sees an IP.

- Helium writes the names into each container's `/etc/hosts` and updates it when containers start or stop.
- No DNS server needed.
- Rewrite the file in place, because a rename breaks its bind mount.
- Databases in Phase 10 rely on names.

*Needs 7.4, 8.5*

### 8.10 Closed by default

Apps can't reach each other unless connected on purpose, for example `--connect database`.

- Filter with an `nft` table of the `bridge` family, because traffic on one bridge skips the normal IP rules.
- Block containers from reaching the server itself, apart from replies, and the cloud provider's metadata address (`169.254.169.254`), which can reveal server setup data.
- The internet stays reachable.

*Needs 8.6, 8.9*

### 8.11 Network cleanup

Remove every trace of interfaces, addresses and firewall rules.

*Needs 7.6, 8.6*

Calling `ip` and `nft` from your Process Manager is a fair first version. Then replace `ip` with your own netlink code, which is where the learning is. Leaving `nft` as an external tool is reasonable.

## Read

`newuidmap(1)`, `subuid(5)`, `mount_setattr(2)` (ID-mapped mounts), `veth(4)`, `netlink(7)`, `rtnetlink(7)`, `ip-link(8)`, `nft(8)`

## Questions

Try each one before opening the answer.

<details>
<summary>Which side creates the veth pair, and how does the container know its interface is ready?</summary>

The host side, because it has the power to attach one end to the bridge. It moves the other end in and sets it up, then signals through the same pipe used for the ID maps. The container waits for that before starting your command.

</details>

<details>
<summary>What happens to a veth end when its namespace disappears?</summary>

It's deleted, and its partner on the host goes with it. Addresses in your allocator and firewall rules don't clean themselves up.

</details>

<details>
<summary>Why might a forwarded port work from another machine but not from <code>localhost</code>? What would a small userspace proxy fix?</summary>

Forwarding rules normally act on packets arriving from outside, and local ones take a different path. The kernel also refuses to route `127.0.0.1` addresses out to a bridge. A small proxy listening on localhost avoids both by opening a second, ordinary connection.

</details>

<details>
<summary>Traffic between two containers on one bridge may never pass the host's normal IP firewall rules. Where can you filter it?</summary>

In an `nft` table of the `bridge` family, which sees packets as they cross the bridge.

</details>

## Done when

- Under `sudo`, a container's root process shows as an unprivileged UID in the host's `ps`, and can't write to a root-owned host file on a mounted volume.
- A container can `ping` the bridge, an outside IP, and then a hostname. Test in that order.
- Two connected containers reach each other by name, including one started after the other. An unconnected one can't.
- No container can reach the metadata address, or SSH and other services on the server.
- Caddy on the server can reach a web server in a container, and the outside world can't reach it directly.
- If you built `-p`: it works from another machine.
- After removing everything, `ip link` and `nft list ruleset` match how they started.
