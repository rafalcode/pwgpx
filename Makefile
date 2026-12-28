CPP=g++
CFLAGS=-g -Wall
EXECUTABLES=gp1 gp2 gp3 gpchar gpcmp

gp1: gp1.cpp
	${CPP} ${CFLAGS} -I/usr/include/libxml2 -o $@ $^ -lxml2 

gp2: gp2.cpp
	${CPP} ${CFLAGS} -I/usr/include/libxml2 -o $@ $^ -lxml2 

gp3: gp3.cpp
	${CPP} ${CFLAGS} -I/usr/include/libxml2 -o $@ $^ -lxml2 

gpchar: gpchar.cpp gpx.h
	${CPP} ${CFLAGS} -O2 -I/usr/include/libxml2 -o $@ $< -lxml2 

gpcmp: gpcmp.cpp gpx.h
	${CPP} ${CFLAGS} -O2 -I/usr/include/libxml2 -o $@ $< -lxml2 

# heatmap of any track: make sometrack.png
%.png: %.gpx gp3 heat.R
	Rscript heat.R $< $@

.PHONY: clean test

test: gpchar gpcmp
	python3 test_gpx.py

clean:
	rm -f ${EXECUTABLES}

