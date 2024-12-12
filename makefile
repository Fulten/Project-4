CC = gcc
CFLAGS = -g3 -Wall

all: main

main: main.c scanner.c toFSALookupValue.c parser.c staticSemantics.c compiler.c
	${CC} ${CFLAGS} main.c scanner.c toFSALookupValue.c parser.c staticSemantics.c compiler.c -o compfs

clean: 
	rm -f statSem