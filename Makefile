CC ?= cc
CFLAGS ?= -std=c99 -Wall -Wextra -pedantic -O2
CPPFLAGS ?= -I.

.PHONY: all check clean format

all: examples/basic

examples/basic: examples/basic.c sigpipe.c sigpipe.h
	$(CC) $(CPPFLAGS) $(CFLAGS) sigpipe.c examples/basic.c -o $@

tests/test_sigpipe: tests/test_sigpipe.c sigpipe.c sigpipe.h
	$(CC) $(CPPFLAGS) $(CFLAGS) sigpipe.c tests/test_sigpipe.c -o $@

check: tests/test_sigpipe
	./tests/test_sigpipe

clean:
	rm -f examples/basic tests/test_sigpipe

format:
	clang-format -i sigpipe.c sigpipe.h examples/basic.c tests/test_sigpipe.c