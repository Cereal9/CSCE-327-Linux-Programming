# librequest: a mutex/condvar request queue plus a worker thread pool.
#
#   make        build lib/librequest.a
#   make test   build and run the cmocka unit tests (needs libcmocka-dev)
#   make clean  remove build output

CC      = gcc
AR      = ar
CFLAGS  = -Wall -Wextra -O0 -g -Iinclude -Isrc

SRCS    = src/queue.c src/thread_pool.c src/worker_thread.c
OBJS    = $(SRCS:src/%.c=build/%.o)
LIB     = lib/librequest.a
TEST    = build/test_queue

all: $(LIB)

$(LIB): $(OBJS) | lib
	$(AR) rcs $@ $^

build/%.o: src/%.c include/*.h src/queue_internal.h | build
	$(CC) $(CFLAGS) -c $< -o $@

# The tests replace pthread_mutex_lock/unlock with cmocka mocks via --wrap.
$(TEST): tests/test_queue.c build/queue.o | build
	$(CC) $(CFLAGS) $^ -o $@ -lcmocka -lpthread \
		-Wl,--wrap=pthread_mutex_lock,--wrap=pthread_mutex_unlock

test: $(TEST)
	./$(TEST)

build lib:
	mkdir -p $@

clean:
	rm -rf build lib

.PHONY: all test clean
