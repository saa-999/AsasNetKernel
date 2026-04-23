CC = gcc
CFLAGS = -I../include -Wall -Wextra -g
LDFLAGS = -lpthread

# Source files to test (relative to tests directory)
MEM_SRC = ../src/mem.c
EPOLL_SRC = ../src/net/asas_epoll.c
CONFIG_SRC = ../src/asas_config.c

# Test Binaries
UNIT_TESTS = unit/test_mem_basic \
             unit/test_epoll_basic \
             unit/test_config_basic

SECURITY_TESTS = security/test_mem_leaks \
                 security/test_config_overflow

EDGE_CASE_TESTS = edge_cases/test_mem_exhaustion

ALL_TESTS = $(UNIT_TESTS) $(SECURITY_TESTS) $(EDGE_CASE_TESTS)

all: $(ALL_TESTS)

# Unit Tests
unit/test_mem_basic: unit/test_mem_basic.c $(MEM_SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

unit/test_epoll_basic: unit/test_epoll_basic.c $(EPOLL_SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

unit/test_config_basic: unit/test_config_basic.c $(CONFIG_SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# Security Tests
security/test_mem_leaks: security/test_mem_leaks.c $(MEM_SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

security/test_config_overflow: security/test_config_overflow.c $(CONFIG_SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# Edge Case Tests
edge_cases/test_mem_exhaustion: edge_cases/test_mem_exhaustion.c $(MEM_SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test: all
	@echo "Running all tests..."
	@for t in $(ALL_TESTS); do \
		echo "Executing $$t..."; \
		./$$t || exit 1; \
	done
	@echo "All tests passed successfully!"

clean:
	rm -f $(ALL_TESTS)

.PHONY: all test clean
