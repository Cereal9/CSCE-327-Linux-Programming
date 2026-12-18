/**
 * Process self-inspection: resource limits and the /proxy-status page.
 * See proc_status.h for the book chapters this file demonstrates.
 */
#define _GNU_SOURCE

#include "proc_status.h"

#include <malloc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <unistd.h>

// Linker-defined symbols that mark the end of each segment (see end(3)).
// ch 2: text is the code, data holds initialized globals, bss the rest.
extern char etext, edata, end;

static int initialized_global = 327;  // lives in the data segment
static int uninitialized_global;      // lives in bss (zero-filled at exec)

/// @brief Resource limits worth showing; the full list is in ch 3 and
/// booksrc/ch3/rlimits_show.c.
static const struct {
    int resource;
    const char* name;
    const char* why;
} shown_limits[] = {
    {RLIMIT_NOFILE, "RLIMIT_NOFILE", "open descriptors (2 per connection)"},
    {RLIMIT_CORE, "RLIMIT_CORE", "core file size on crash"},
    {RLIMIT_STACK, "RLIMIT_STACK", "main thread stack; default pthread stack size"},
    {RLIMIT_NPROC, "RLIMIT_NPROC", "processes + threads for this user"},
    {RLIMIT_AS, "RLIMIT_AS", "virtual address space"},
    {RLIMIT_MEMLOCK, "RLIMIT_MEMLOCK", "bytes lockable with mlock(2)"},
};

/// @brief Formats a limit value, spelling out RLIM_INFINITY (ch 3 caveat:
/// it is all ones, so printing it as a number is misleading).
static const char* fmt_rlim(rlim_t value, char* buf, size_t size) {
    if (value == RLIM_INFINITY) {
        snprintf(buf, size, "unlimited");
    } else {
        snprintf(buf, size, "%ju", (uintmax_t)value);
    }
    return buf;
}

/// @brief Raises one soft limit to its hard limit. An unprivileged
/// process may do this freely; only raising the hard limit needs
/// CAP_SYS_RESOURCE (ch 3, "Hard and soft limits").
/// @return the soft limit now in effect
static rlim_t raise_soft_to_hard(int resource, const char* name) {
    struct rlimit rl;
    if (getrlimit(resource, &rl) == -1) {
        perror("getrlimit");
        return 0;
    }

    char before[32], after[32];
    fmt_rlim(rl.rlim_cur, before, sizeof(before));

    if (rl.rlim_cur != rl.rlim_max) {
        rl.rlim_cur = rl.rlim_max;
        if (setrlimit(resource, &rl) == -1) {
            perror("setrlimit");
            return 0;
        }
    }

    fprintf(stderr, "%-13s soft %s -> %s\n", name, before,
            fmt_rlim(rl.rlim_cur, after, sizeof(after)));
    return rl.rlim_cur;
}

void setup_resource_limits(int num_workers) {
    rlim_t nofile = raise_soft_to_hard(RLIMIT_NOFILE, "RLIMIT_NOFILE");
    raise_soft_to_hard(RLIMIT_CORE, "RLIMIT_CORE");

    // stdin/out/err + the listening socket + client and target per worker.
    rlim_t needed = 4 + 2 * (rlim_t)num_workers;
    if (nofile != RLIM_INFINITY && nofile < needed) {
        fprintf(stderr, "warning: RLIMIT_NOFILE %ju is below the %ju descriptors "
                        "%d workers need\n",
                (uintmax_t)nofile, (uintmax_t)needed, num_workers);
    }
}

/// @brief ch 2: show where each segment sits by printing the address of
/// something that lives in it.
static void write_memory_layout(FILE* out) {
    int on_stack = 0;
    void* on_heap = malloc(16);  // small: comes from the brk heap, not mmap

    fprintf(out, "== Memory layout (ch 2) ==\n");
    fprintf(out, "text   %p  build_status_page()   end of text  %p\n",
            (void*)build_status_page, (void*)&etext);
    fprintf(out, "data   %p  initialized global    end of data  %p\n",
            (void*)&initialized_global, (void*)&edata);
    fprintf(out, "bss    %p  uninitialized global  end of bss   %p\n",
            (void*)&uninitialized_global, (void*)&end);
    fprintf(out, "heap   %p  16-byte malloc        program break %p (sbrk(0), ch 4)\n",
            on_heap, sbrk(0));
    fprintf(out, "stack  %p  local variable in this worker thread\n", (void*)&on_stack);
    fprintf(out, "       (worker stacks are mmap'd regions, not the [stack] mapping: ch 14)\n\n");

    free(on_heap);
}

static void write_resource_limits(FILE* out) {
    fprintf(out, "== Resource limits (ch 3) ==\n");
    fprintf(out, "%-15s %12s %12s  %s\n", "resource", "soft", "hard", "matters for");
    for (size_t i = 0; i < sizeof(shown_limits) / sizeof(shown_limits[0]); i++) {
        struct rlimit rl;
        if (getrlimit(shown_limits[i].resource, &rl) == -1) continue;
        char soft[32], hard[32];
        fprintf(out, "%-15s %12s %12s  %s\n", shown_limits[i].name,
                fmt_rlim(rl.rlim_cur, soft, sizeof(soft)),
                fmt_rlim(rl.rlim_max, hard, sizeof(hard)), shown_limits[i].why);
    }
    fprintf(out, "\n");
}

/// @brief ch 4: allocations below the mmap threshold (128 KiB by default)
/// come from the brk heap; larger ones get their own mmap region.
static void write_malloc_stats(FILE* out) {
    struct mallinfo2 mi = mallinfo2();
    fprintf(out, "== malloc statistics, mallinfo2(3) (ch 4) ==\n");
    fprintf(out, "arena     %10zu  bytes in the brk heap\n", mi.arena);
    fprintf(out, "uordblks  %10zu  bytes in use\n", mi.uordblks);
    fprintf(out, "fordblks  %10zu  bytes free (kept for reuse, not returned to the OS)\n", mi.fordblks);
    fprintf(out, "keepcost  %10zu  bytes trimmable from the top of the heap\n", mi.keepcost);
    fprintf(out, "hblks     %10zu  blocks allocated with mmap (above the mmap threshold)\n", mi.hblks);
    fprintf(out, "hblkhd    %10zu  bytes in those mmap blocks\n", mi.hblkhd);
    if (mi.arena == 0 && mi.hblkhd == 0) {
        fprintf(out, "(all zero: a sanitizer build replaces glibc's malloc with its own, ch 6)\n");
    }
    fprintf(out, "\n");
}

/// @brief Copies the lines of a /proc file that start with one of the
/// given prefixes (all lines when prefixes is NULL).
static void write_proc_file(FILE* out, const char* path, const char* const* prefixes) {
    FILE* in = fopen(path, "r");
    if (!in) {
        fprintf(out, "(cannot open %s)\n\n", path);
        return;
    }

    char* line = NULL;
    size_t cap = 0;
    while (getline(&line, &cap, in) != -1) {
        if (!prefixes) {
            fputs(line, out);
            continue;
        }
        for (const char* const* p = prefixes; *p; p++) {
            if (strncmp(line, *p, strlen(*p)) == 0) {
                fputs(line, out);
                break;
            }
        }
    }
    free(line);
    fclose(in);
    fprintf(out, "\n");
}

char* build_status_page(size_t* len) {
    // open_memstream grows its buffer with realloc as we write (ch 4);
    // the caller frees it.
    char* buf = NULL;
    size_t size = 0;
    FILE* out = open_memstream(&buf, &size);
    if (!out) {
        perror("open_memstream");
        return NULL;
    }

    fprintf(out, "http_proxy status: pid %d, page size %ld bytes\n\n",
            getpid(), sysconf(_SC_PAGESIZE));

    write_memory_layout(out);
    write_resource_limits(out);
    write_malloc_stats(out);

    static const char* const status_fields[] = {
        "VmPeak", "VmSize", "VmRSS", "VmData", "VmStk", "Threads",
        "voluntary_ctxt_switches", "nonvoluntary_ctxt_switches", NULL};
    fprintf(out, "== /proc/self/status (ch 19) ==\n");
    write_proc_file(out, "/proc/self/status", status_fields);

    fprintf(out, "== /proc/self/maps: the virtual address space (ch 2) ==\n");
    write_proc_file(out, "/proc/self/maps", NULL);

    if (fclose(out) != 0) {
        free(buf);
        return NULL;
    }
    *len = size;
    return buf;
}
