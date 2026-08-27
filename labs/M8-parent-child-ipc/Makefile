
CC = gcc
CFLAGS = -Wall -Wextra 


all: parent child

parent: 
	${CC} ${CFLAGS} parent.c -o parent

child:
	${CC} ${CFLAGS} child.c -o child

clean:
	rm -f parent child

run:
	./parent