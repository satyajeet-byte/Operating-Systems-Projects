.PHONY: all run-fib run-sum clean

all:
	mkdir -p bin
	$(MAKE) -C loader
	$(MAKE) -C launcher
	$(MAKE) -C test
	cp loader/lib_simpleloader.so bin/
	cp launcher/launch bin/

run-fib: all
	LD_LIBRARY_PATH=bin ./bin/launch ./test/fib

run-sum: all
	LD_LIBRARY_PATH=bin ./bin/launch ./test/sum

clean:
	$(MAKE) -C loader clean
	$(MAKE) -C launcher clean
	$(MAKE) -C test clean
	rm -f bin/lib_simpleloader.so bin/launch
