CC = gcc
CFLAGS = -m32 -Wall -Wextra -fno-pie

.PHONY: all clean

all: fib sum

fib: fib.c
	$(CC) $(CFLAGS) -no-pie -nostdlib -o $@ $<

sum: sum.c
	$(CC) $(CFLAGS) -no-pie -nostdlib -o $@ $<

clean:
	rm -f fib sum
