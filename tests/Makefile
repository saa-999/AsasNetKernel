# AsasNetKernel test suite (Linux / POSIX)
#
#   make / make all   -> build every test under build/
#   make test         -> build and run unit, edge_cases, security and bench tests
#   make clean        -> remove build/
#
# The library sources are compiled once with the test flags (debug info,
# assertions enabled) into build/libasas_test.a and linked into each test.
# Every .c file in unit/, edge_cases/, security/ and bench/ is a test of its
# own; bench/checksum/ holds manual benchmarks and is not built here.
#
# Extra compiler flags can be passed in, e.g. a sanitizer build:
#   make clean test EXTRA_CFLAGS="-fsanitize=address,undefined"

CC     = gcc
AR     = ar
CFLAGS = -Wall -Wextra -g -MMD -MP -I../include -I../src $(EXTRA_CFLAGS)
B      = build

LIB_SRCS = ../src/core/kerror.c \
           ../src/mm/sys_alloc.c ../src/mm/net_buf.c ../src/mm/conn_pool.c \
           ../src/event/backend/asas_epoll.c \
           ../src/net/socket.c ../src/net/checksum.c ../src/net/protocols/ipv4.c
LIB_OBJS = $(LIB_SRCS:../src/%.c=$(B)/lib/%.o)
LIB      = $(B)/libasas_test.a

TEST_SRCS = $(wildcard unit/*.c edge_cases/*.c security/*.c bench/*.c)
TESTS     = $(TEST_SRCS:%.c=$(B)/%)

.PHONY: all test clean

all: $(TESTS)

$(B)/lib/%.o: ../src/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

$(LIB): $(LIB_OBJS)
	$(AR) rcs $@ $^

$(B)/%: %.c $(LIB)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $< $(LIB) -o $@

test: all
	@fail=0; \
	for t in $(TESTS); do \
		echo "--- $$t"; \
		./$$t || { echo "FAILED: $$t"; fail=1; }; \
	done; \
	if [ $$fail -ne 0 ]; then echo "SOME TESTS FAILED"; exit 1; fi; \
	echo "ALL TESTS PASSED"

clean:
	rm -rf $(B)

-include $(LIB_OBJS:.o=.d) $(TESTS:=.d)
