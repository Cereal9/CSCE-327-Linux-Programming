# 25sp327_RealC

Coursework for **CSCE 327 – Linux Programming** (Spring 2025, Prof. Aloia) — Cesar Real.
C systems programming: memory, processes, signals, threads, and sockets.

## Layout

| Path | What's in it |
|---|---|
| `labs/` | Weekly module labs, `M2` … `M9` (see below) |
| `Final/` | Final project — a multithreaded HTTP proxy |
| `linux_practice/` | Shell / command-line practice files and notes |
| `booksrc/` | Sample code from *Hands-On System Programming with Linux* (third-party, reference only) |

## Labs

| Lab | Topic |
|---|---|
| `M2-c-basics` | First C programs — `hello`, `future_value` |
| `M3-dynamic-memory` | `malloc_stats/` heap allocation wrappers; `static_vs_dynamic/` static vs. dynamic linking |
| `M4-input-validation` | Safe stdin parsing with `getline`, unit tested |
| `M5-system-info` | Reading system state from `/proc` and `sysinfo` |
| `M6-setuid` | Real vs. effective UID, privilege dropping |
| `M8-parent-child-ipc` | `fork()` + signal-based parent/child IPC |
| `M9-thread-pool` | Worker thread pool over a mutex/condvar request queue |

## Building

Every lab has a `Makefile`:

```bash
cd labs/M9-thread-pool
make          # build
make clean    # remove binaries
```

`M2` has no Makefile — compile by hand: `gcc -Wall -Wextra hello.c -o hello`.

The unit tests in `M4-input-validation` and `M9-thread-pool` need [cmocka](https://cmocka.org):

```bash
sudo apt install libcmocka-dev
```

## Final project

A threaded HTTP proxy that sits in front of a small Python web server.

```bash
cd Final/target_server && python3 web_server.py      # origin server on :8000
cd Final/proxy_server  && make && ./http_proxy 4     # proxy on :8080, 4 workers
cd Final/proxy_server  && ./curl-api.sh              # fire requests through it
```

**Known gap:** `proxy_server` links against `-lrequest` from `Final/librequest/lib/`, but
`librequest/` currently holds only headers — the matching `.c` files live in
`labs/M9-thread-pool/` and the static library was never checked in, so the proxy does not
link from a clean checkout.

## Notes

Build output (executables, `.o`, `.a`) is gitignored — run `make` to regenerate it.
