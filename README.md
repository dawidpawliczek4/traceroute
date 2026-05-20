# Traceroute

A `traceroute` implementation using raw ICMP sockets in C.

University project for **Computer Networks** course.

## How it works

For each TTL value (1–30), the program sends 3 ICMP Echo Request packets and waits up to 1 second for replies. Intermediate routers respond with ICMP Time Exceeded; the destination responds with ICMP Echo Reply. RTT is measured per-probe using `CLOCK_MONOTONIC`.

**Output per hop:**
- `<ip> <avg_rtt>ms` — all 3 replies received
- `<ip> ???` — partial replies (1 or 2 received)
- `*` — no reply within timeout

## Build & run

```bash
make
sudo ./traceroute <destination_ip>
```

Raw sockets require root privileges (or `CAP_NET_RAW`).

Example:
```bash
sudo ./traceroute 8.8.8.8
```

## Structure

| File | Contents |
|------|----------|
| `main.c` | TTL loop, reply matching, output formatting |
| `net.c` | ICMP packet construction, send/receive with `poll` |
| `helpers.c` | error handling utility |
