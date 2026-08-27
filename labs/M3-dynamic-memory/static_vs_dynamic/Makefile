CC=gcc
CFLAGS=-Wall -Wextra
ALL=compare_static compare_dynamic

all: ${ALL}

compare_static: compare.o
	${CC} ${CFLAGS} -static -o compare_static compare.o

compare_dynamic: compare.o
	${CC} ${CFLAGS} -o compare_dynamic compare.o 

compare.o: compare.c
	${CC} ${CFLAGS} -c compare.c -o compare.o


clean: 
	rm -vf *.o compare_static compare_dynamic

run:
	ls -l
	./compare
compare: 
	@echo "compare_static:"
	@ls -l compare_static 
	@echo "compare_dynamic"
	@ls -l compare_dynamic
	@echo "./compare_static: Success!"
	@echo "./compare_dynamic: Success!"