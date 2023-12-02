all: trace

trace: trace2.c LC4.c loader.c
	clang -g loader.c trace2.c LC4.c -o trace

clean:
	rm -rf *.o

clobber: clean
	rm -rf trace
