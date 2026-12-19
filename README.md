# 25sp327_RealC

Coursework for **CSCE 327 – Linux Programming** (Spring 2025, Prof. Aloia) — Cesar Real.
C systems programming: memory, processes, signals, threads, and sockets.

![The final project running: 50 requests through a 4-thread HTTP proxy, then its /proxy-status page](Final/docs/demo.gif)

*The [final project](#final-project): an origin server (top left), the multithreaded proxy in C
(top right), and a client firing 50 parallel requests through it, then reading the proxy's
`/proxy-status` page (memory layout, resource limits, malloc stats).*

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

The unit tests in `M4-input-validation`, `M9-thread-pool` and `Final/librequest` need [cmocka](https://cmocka.org):

```bash
sudo apt install libcmocka-dev
```

## Final project

A threaded HTTP proxy that sits in front of a small Python web server.

![How the proxy handles a request](Final/docs/proxy-architecture.svg)

It needs three terminals. Run each command from the repo root; the `( … )`
keeps the `cd` inside the command, so the order you paste them in doesn't matter.

```bash
# Terminal 1: origin server on :8000 (leave it running)
(cd Final/target_server && python3 web_server.py)

# Terminal 2: build and start the proxy on :8080 with 4 workers (1-20)
make -C Final/proxy_server && (cd Final/proxy_server && ./http_proxy 4)

# Terminal 3: send 50 requests through the proxy
(cd Final/proxy_server && ./curl-api.sh)
```

Ctrl-C (or SIGTERM) in terminal 2 stops accepting, lets the workers finish queued
requests, and exits. If the origin server isn't running, requests get `502 Bad Gateway`.

To check for memory leaks, run the proxy under Valgrind in terminal 2 instead, then
Ctrl-C it after the requests finish to see the leak summary:

```bash
make -C Final/proxy_server && (cd Final/proxy_server && valgrind --leak-check=full ./http_proxy 4)
```

Ask the proxy about itself (memory layout, resource limits, malloc stats, `/proc`):

```bash
curl http://localhost:8080/proxy-status
```

Sanitizer and coverage builds (`make asan`, `ubsan`, `tsan`, `cov`, `malloc-check`) are
described in [`Final/docs/BOOK_COVERAGE.md`](Final/docs/BOOK_COVERAGE.md), which also maps each
chapter of the textbook to the code that demonstrates it.

Unit tests for the library (need cmocka, see above):

```bash
make -C Final/librequest test
```

| Path | What's in it |
|---|---|
| `Final/librequest/` | Static library `librequest.a`: blocking request queue + worker thread pool. `include/` is the public API (`queue.h`, an opaque `thread_pool_t`), `src/` the private implementation, `tests/` cmocka tests (`make test`). Built from the M9 lab code. |
| `Final/proxy_server/` | The proxy. Its `make` builds `librequest` first, so it links from a clean checkout. |
| `Final/target_server/` | Python origin server with static pages and a `/api/*` passthrough to JSONPlaceholder. |

## Notes

Build output (executables, `.o`, `.a`) is gitignored — run `make` to regenerate it.
