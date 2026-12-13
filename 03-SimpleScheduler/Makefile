CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
NCPU ?= 2
TSLICE ?= 100

.PHONY: all run clean

all: simpleshell simple-scheduler fib hello job1

simpleshell: simple-shell.c scheduler.h
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

simple-scheduler: simple-scheduler.c scheduler.h
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

fib: fib.c dummy_main.h
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

hello: Hello.c dummy_main.h
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

job1: job1.c dummy_main.h
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

run: all
	./simpleshell $(NCPU) $(TSLICE)

clean:
	rm -f simpleshell simple-scheduler fib hello job1
