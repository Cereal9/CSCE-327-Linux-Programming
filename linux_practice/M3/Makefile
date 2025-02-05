CC=gcc
CFLAGS=-Wall -Wextra
ALL=compare compare_static compare_dynamic

all: ${ALL}

compare: malloc.o compare.o
	${CC} ${CFLAGS} -o compare malloc.o compare.o

compare_static: malloc.o compare.o
	${CC} ${CFLAGS} -static -o compare_static malloc.o compare.o

compare_dynamic: malloc.o compare.o
	${CC} ${CFLAGS} -o compare_dynamic malloc.o compare.o -Wl,-rpath,.

compare.o: compare.c malloc.h
	${CC} ${CFLAGS} -c compare.c -o compare.o

malloc.o: malloc.c malloc.h
	${CC} ${CFLAGS} -c malloc.c -o malloc.o

clean: 
	rm -vf *.o ${ALL}

run:
	ls -l
	./compare
