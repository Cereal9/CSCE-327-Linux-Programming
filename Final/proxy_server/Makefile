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
OBJS       = main.o http_proxy.o
TARGET     = http_proxy

all: $(TARGET)

$(TARGET): $(OBJS) $(LIBREQUEST)
	$(CC) $(LDFLAGS) $(OBJS) $(LIBS) -o $@

# Always ask librequest's own Makefile whether the library is up to date.
$(LIBREQUEST): FORCE
	$(MAKE) -C $(LIBDIR)

main.o: main.c http_proxy.h $(LIBDIR)/include/*.h
	$(CC) $(CFLAGS) -c main.c -o $@

http_proxy.o: http_proxy.c http_proxy.h $(LIBDIR)/include/common.h
	$(CC) $(CFLAGS) -c http_proxy.c -o $@

clean:
	rm -f $(OBJS) $(TARGET)
	$(MAKE) -C $(LIBDIR) clean

FORCE:
.PHONY: all clean FORCE
