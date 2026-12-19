# Book coverage

How the final project (the HTTP proxy in `proxy_server/` and the queue and
thread pool library in `librequest/`) demonstrates each chapter of
*Hands-On System Programming with Linux* (Kaiwan N Billimoria, Packt). The
book's sample code is in [`booksrc/`](../../booksrc), one folder per chapter.

Each feature is one a real proxy needs. Code comments cite the chapter they
come from, e.g. `(ch 4)`.

**Status:** ✅ done · 🟡 partial · ⬜ planned

| Ch | Topic | Status | Where |
|---|---|---|---|
| 1 | System architecture | 🟡 | stdout for progress, stderr for diagnostics; `curl-api.sh` is a separate tool that sends the test requests. Planned: register dump in the crash handler (stage 4) |
| 2 | Virtual memory | ✅ | `/proxy-status` prints text/data/bss/heap/stack addresses and `/proc/self/maps`: [proc_status.c `write_memory_layout`](../proxy_server/proc_status.c#L92) |
| 3 | Resource limits | ✅ | Soft limit raised to hard for `RLIMIT_NOFILE` and `RLIMIT_CORE` at startup, with a warning if descriptors are too few: [proc_status.c `raise_soft_to_hard`](../proxy_server/proc_status.c#L54); all limits listed on `/proxy-status` |
| 4 | Dynamic memory | ✅ | Request buffer grows with `realloc`: [http_proxy.c](../proxy_server/http_proxy.c#L134); `calloc` and dummy-node queue in [queue.c](../librequest/src/queue.c); `mallinfo2`, `sbrk(0)`, mmap threshold on `/proxy-status`; `open_memstream`. Planned: `mmap`/`mprotect`/`mlock` cache memory (stage 2) |
| 5 | Memory issues | ✅ | `realloc` result kept in a temporary so a failure can't leak the old block; `sscanf` field widths; ownership of every `malloc` documented (who frees what) |
| 6 | Memory debugging tools | ✅ | `make asan`, `make ubsan`, `make valgrind`, `make malloc-check` (`MALLOC_CHECK_` + `MALLOC_PERTURB_`), `make cov` + `make coverage` (gcov): [Makefile](../proxy_server/Makefile) |
| 7 | Process credentials | ⬜ | Stage 4: start as root to bind a low port, drop to `nobody` with `setresgid`/`setresuid`, verify the drop |
| 8 | Capabilities | ⬜ | Stage 4: `setcap cap_net_bind_service` instead of root; clear every other capability with libcap |
| 9 | Process execution | ⬜ | Stage 4: `SIGHUP` re-runs the binary with `execv`, passing the listening socket down so no connection is dropped |
| 10 | Process creation | ⬜ | Stage 4: supervisor `fork`s the proxy, `waitpid`s it, restarts it on a crash; optional `-d` daemon (double fork + `setsid`) |
| 11 | Signals I | 🟡 | `sigaction` without `SA_RESTART` so `accept` returns `EINTR`; `volatile sig_atomic_t` flag; signals blocked with `pthread_sigmask` before workers start; `MSG_NOSIGNAL` instead of dying on `SIGPIPE`: [main.c](../proxy_server/main.c#L76). Planned: `SIGCHLD` + `SA_NOCLDSTOP`, `SIGUSR1` stats |
| 12 | Signals II | ⬜ | Stage 3: `signalfd`. Stage 4: `SA_SIGINFO` `SIGSEGV` handler on an alternate stack printing `si_addr`, registers, backtrace |
| 13 | Timers | 🟡 | Every client and target socket gets a 10 s `SO_RCVTIMEO`/`SO_SNDTIMEO` (also bounds `connect`): a silent client gets 408, a silent target 504, and Ctrl-C can't hang on a stuck worker: [http_proxy.c `set_socket_timeouts`](../proxy_server/http_proxy.c#L398). Planned (stage 3): `timerfd` for periodic stats |
| 14 | Pthreads essentials | 🟡 | Worker pool, `pthread_create`/`pthread_join`, a heap params struct per thread: [thread_pool.c](../librequest/src/thread_pool.c#L18). Planned (stage 2): attributes (stack size, guard), `pthread_setname_np`, default size from `sysconf(_SC_NPROCESSORS_ONLN)` |
| 15 | Synchronization | 🟡 | Mutex + condition variable queue, `while` loop around `pthread_cond_wait`, broadcast on close: [queue.c](../librequest/src/queue.c#L62); `make tsan`. Planned (stage 2): bounded queue with two condvars, `pthread_rwlock` cache, error-checking mutex, lock ordering (idea: a dining-philosophers deadlock demo) |
| 16 | Thread safety | 🟡 | `getaddrinfo` instead of non-reentrant `gethostbyname`. Planned (stage 2): `__thread` per-worker counters, cancellation cleanup handlers, a dedicated signal thread |
| 17 | CPU scheduling | ⬜ | Stage 2: optional `--affinity` (`pthread_setaffinity_np`) and `--rt` (`SCHED_FIFO`) |
| 18 | Advanced file I/O | ⬜ | Stage 3: `epoll` event loop. Planned: access log with `writev`, disk cache served with `pread`/`sendfile`, blocklist reloaded with `inotify` |
| 19 | Troubleshooting | 🟡 | `/proc/self/status` and `/proc/self/maps` on `/proxy-status`. Planned: `scripts/` for `strace -f`, `perf record`, running under a cgroup with `systemd-run -p MemoryMax=` |

## Stages

1. ✅ **Memory, limits, debug builds** (ch 2–6, 19)
2. ⬜ **Threads**: bounded queue, rwlock cache, TLS stats, attributes, affinity (ch 4, 14–17)
3. ⬜ **Event loop and timers**: `epoll` + `signalfd` + `timerfd` (ch 11–13, 18); socket timeouts done early, after a hung origin froze shutdown
4. ⬜ **Process model**: supervisor, privileges, capabilities, exec reload, crash handler (ch 1, 7–10, 12)

## Trying it

With the origin server and proxy running (see the top-level README):

```bash
curl http://localhost:8080/proxy-status
```

Debug builds, from `Final/proxy_server`:

```bash
make asan && ./http_proxy_asan 4      # Ctrl-C prints any leaks
make tsan && ./http_proxy_tsan 4      # reports data races as they happen
make valgrind                         # Memcheck on the normal build
make cov && ./http_proxy_cov 4        # send requests, Ctrl-C, then: make coverage
```
