CC = gcc
CFLAGS = -m32 -Wall -Wextra -fPIC

.PHONY: all clean

all: lib_simpleloader.so

lib_simpleloader.so: loader.c loader.h
	$(CC) $(CFLAGS) -shared loader.c -o $@

clean:
	rm -f lib_simpleloader.so
