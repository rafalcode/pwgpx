CPP=g++
CFLAGS=-g -Wall
EXECUTABLES=gp1

gp1: gp1.cpp
	${CPP} ${CFLAGS} -I/usr/include/libxml2 -o $@ $^ -lxml2 

.PHONY: clean

clean:
	rm -f ${EXECUTABLES}

