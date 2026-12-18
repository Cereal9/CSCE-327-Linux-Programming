/**
 * Process self-inspection: resource limits at startup and the
 * GET /proxy-status page.
 *
 * Book: Hands-On System Programming with Linux
 *   ch 2  process memory layout (text, data, bss, heap, stack)
 *   ch 3  resource limits (getrlimit/setrlimit)
 *   ch 4  malloc internals (program break, mallinfo2, mmap threshold)
 *   ch 19 the /proc filesystem
 */
#ifndef PROC_STATUS_H
#define PROC_STATUS_H

#include <stddef.h>

/// @brief Raises the soft limits the proxy depends on to their hard limits:
/// RLIMIT_NOFILE (every connection holds two descriptors: client and
/// target) and RLIMIT_CORE (so a crash leaves a core file to debug).
/// Prints the before/after values to stderr.
/// @param num_workers size of the thread pool, used to warn when the
/// descriptor limit is too low even after raising it
extern void setup_resource_limits(int num_workers);

/// @brief Builds the plain-text body of the /proxy-status page.
/// @param len set to the body's length in bytes
/// @return a malloc'd buffer the caller frees, or NULL on failure
extern char* build_status_page(size_t* len);

#endif
