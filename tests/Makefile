CC = gcc
CFLAGS = -Wall -Wextra -g -I../include -I../src -I../third_party/wepoll
LDFLAGS = -lssl -lcrypto -lpthread

SRCS = ../src/event/backend/asas_epoll.c ../src/core/kerror.c
UNIT_TESTS = unit/test_epoll_init unit/test_epoll_fd_management unit/test_epoll_event_dispatch unit/test_epoll_destroy
EDGE_TESTS = edge_cases/test_epoll_edge_null
PERF_TESTS = bench/test_epoll_bench_throughput

ALL_BINARIES = $(UNIT_TESTS) $(EDGE_TESTS) $(PERF_TESTS)

all: $(ALL_BINARIES)

unit/%: unit/%.c $(SRCS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

edge_cases/%: edge_cases/%.c $(SRCS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

bench/%: bench/%.c $(SRCS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test: all
	@for t in $(ALL_BINARIES); do \
		echo "Running $$t..."; \
		./$$t; \
	done

clean:
	rm -f $(ALL_BINARIES)
