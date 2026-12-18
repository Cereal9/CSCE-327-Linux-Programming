CC      = gcc
LIBDIR  = ../librequest

# -I$(LIBDIR)/include   where the librequest headers live
CFLAGS  = -Wall -Wextra -O0 -g -I$(LIBDIR)/include
LDFLAGS = -g

# -L$(LIBDIR)/lib   where librequest.a is built
# -lrequest         link librequest.a (lib prefix and .a suffix are implied)
# -lpthread         POSIX threads
LIBS    = -L$(LIBDIR)/lib -lrequest -lpthread

LIBREQUEST = $(LIBDIR)/lib/librequest.a
OBJS       = main.o http_proxy.o proc_status.o
TARGET     = http_proxy
THREADS   ?= 4

all: $(TARGET)

$(TARGET): $(OBJS) $(LIBREQUEST)
	$(CC) $(LDFLAGS) $(OBJS) $(LIBS) -o $@

# Always ask librequest's own Makefile whether the library is up to date.
$(LIBREQUEST): FORCE
	$(MAKE) -C $(LIBDIR)

main.o: main.c http_proxy.h proc_status.h $(LIBDIR)/include/*.h
	$(CC) $(CFLAGS) -c main.c -o $@

http_proxy.o: http_proxy.c http_proxy.h proc_status.h $(LIBDIR)/include/common.h
	$(CC) $(CFLAGS) -c http_proxy.c -o $@

proc_status.o: proc_status.c proc_status.h
	$(CC) $(CFLAGS) -c proc_status.c -o $@

# ---------------------------------------------------------------------------
# Debug builds (book ch 6, "Debugging Tools for Memory Issues").
#
# Each variant compiles the proxy *and* librequest's sources with the same
# flags, so the instrumentation covers the queue and thread pool too. They
# are separate binaries; run one in place of ./http_proxy.
#
#   make asan      AddressSanitizer + LeakSanitizer: out-of-bounds, use-after-
#                  free/return/scope, double free, leaks (reported at exit)
#   make ubsan     UndefinedBehaviorSanitizer: overflow, bad shifts, misaligned
#                  or NULL access (ch 5, "Undefined behavior")
#   make tsan      ThreadSanitizer: data races and lock-order inversions (ch 15)
#   make cov       gcov coverage build; run it, Ctrl-C it, then `make coverage`
#
#   make valgrind     run the normal build under Valgrind Memcheck
#   make malloc-check run with glibc's malloc debugging hooks (ch 6, mallopt)
# ---------------------------------------------------------------------------
DBG_SRCS  = main.c http_proxy.c proc_status.c \
            $(LIBDIR)/src/queue.c $(LIBDIR)/src/thread_pool.c $(LIBDIR)/src/worker_thread.c
DBG_DEPS  = $(DBG_SRCS) *.h $(LIBDIR)/include/*.h $(LIBDIR)/src/*.h
DBG_FLAGS = -Wall -Wextra -O0 -g -fno-omit-frame-pointer \
            -I$(LIBDIR)/include -I$(LIBDIR)/src

asan: $(TARGET)_asan
$(TARGET)_asan: $(DBG_DEPS)
	$(CC) $(DBG_FLAGS) -fsanitize=address -fsanitize-address-use-after-scope \
		$(DBG_SRCS) -o $@ -lpthread

ubsan: $(TARGET)_ubsan
$(TARGET)_ubsan: $(DBG_DEPS)
	$(CC) $(DBG_FLAGS) -fsanitize=undefined -fno-sanitize-recover=all \
		$(DBG_SRCS) -o $@ -lpthread

tsan: $(TARGET)_tsan
$(TARGET)_tsan: $(DBG_DEPS)
	$(CC) $(DBG_FLAGS) -fsanitize=thread $(DBG_SRCS) -o $@ -lpthread

# -fprofile-update=atomic: the counters are bumped from many threads.
cov: $(TARGET)_cov
$(TARGET)_cov: $(DBG_DEPS)
	$(CC) $(DBG_FLAGS) --coverage -fprofile-update=atomic $(DBG_SRCS) -o $@ -lpthread

# Summarize the coverage data a run of http_proxy_cov left behind.
coverage:
	gcov -o . $(TARGET)_cov-*.gcda | grep -A1 "^File '[^/]"

valgrind: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
		./$(TARGET) $(THREADS)

# Since glibc 2.34 the checks live in a separate library that must be
# preloaded. MALLOC_PERTURB_ fills freed memory with a byte pattern so
# use-after-free reads return garbage instead of the old data.
malloc-check: $(TARGET)
	LD_PRELOAD=libc_malloc_debug.so.0 MALLOC_CHECK_=3 MALLOC_PERTURB_=165 \
		./$(TARGET) $(THREADS)

clean:
	rm -f $(OBJS) $(TARGET) $(TARGET)_asan $(TARGET)_ubsan $(TARGET)_tsan $(TARGET)_cov \
		*.gcda *.gcno *.gcov
	$(MAKE) -C $(LIBDIR) clean

FORCE:
.PHONY: all clean FORCE asan ubsan tsan cov coverage valgrind malloc-check
