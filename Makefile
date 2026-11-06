.PHONY: all test run clean

all:
	cmake -B build
	cmake --build build
	cp build/myvalkey-server .

test: all
	ctest --test-dir build --output-on-failure

run: all
	./myvalkey-server

clean:
	rm -rf build myvalkey-server
