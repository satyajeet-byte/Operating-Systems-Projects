.PHONY: all run clean

all:
	mkdir -p bin
	$(MAKE) -C loader
	$(MAKE) -C launcher
	$(MAKE) -C test
	cp loader/lib_simpleloader.so bin/
	cp launcher/launch bin/

run: all
	LD_LIBRARY_PATH=bin ./bin/launch ./test/fib

clean:
	$(MAKE) -C loader clean
	$(MAKE) -C launcher clean
	$(MAKE) -C test clean
	rm -f bin/lib_simpleloader.so bin/launch
