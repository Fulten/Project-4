CC = gcc
CFLAGS = -g3 -Wall

all: main

main: main.c scanner.c toFSALookupValue.c parser.c staticSemantics.c
	${CC} ${CFLAGS} main.c scanner.c toFSALookupValue.c parser.c staticSemantics.c -o statSem

clean: 
	rm -f statSem