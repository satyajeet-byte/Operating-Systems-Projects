CC = gcc
CFLAGS = -m32 -Wall -Wextra

.PHONY: all clean

all: launch

launch: launch.c ../loader/loader.h ../loader/lib_simpleloader.so
	$(CC) $(CFLAGS) launch.c -I../loader -L../loader -l_simpleloader -o $@

clean:
	rm -f launch
