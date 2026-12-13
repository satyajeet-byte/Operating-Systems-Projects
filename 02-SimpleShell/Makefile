CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2

.PHONY: all run clean

all: simple-shell fib helloworld

simple-shell: simple-shell.c
	$(CC) $(CFLAGS) $< -o $@

fib: fib.c
	$(CC) $(CFLAGS) $< -o $@

helloworld: helloworld.c
	$(CC) $(CFLAGS) $< -o $@

run: all
	./simple-shell

clean:
	rm -f simple-shell fib helloworld
