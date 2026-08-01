# AsasNetKernel 
The core was designed to be cross-platform, making it easy for programmers to develop any software or concept—regardless of complexity—and ASAS will streamline this process.

## features
**You can communicate directly with the kernel, and you can interact with the transport layer smoothly and easily.**

* Creating a custom payload for a network
* It is possible to control the transport layer, as well as any other layer, regardless of its complexity.
* Ease of use and its development


## Project Structuring
```
├── CONTRIBUTING.md
├── Gemini
│   └── GEMINI.md
├── README.md
├── benchmark_test
├── compile_flags.txt
├── docs
│   ├── api.md
│   ├── architecture.md
│   └── development.md
├── include
│   ├── Memory
│   │   └── Model
│   │       └── Fast
│   │           ├── Core
│   │           │   └── sys_alloc.h
│   │           ├── conn_pool.h
│   │           └── net_buf.h
│   ├── asas_config.h
│   ├── asas_kerror.h
│   ├── asas_platform.h
│   ├── compiler.h
│   ├── encryption.h
│   ├── event
│   │   └── model
│   │       ├── asas_events.h
│   │       ├── epoll
│   │       │   └── asas_epoll.h
│   │       └── wepoll
│   │           └── wepoll.h
│   ├── http.h
│   ├── macro.h
│   └── net
│       ├── asas_connection.h
│       ├── asas_socket.h
│       ├── protocols
│       │   ├── ipv4.h
│       │   └── utils
│       │       └── checksum.h
│       └── socket.h
├── scripts
│   ├── build.sh
│   ├── clean.sh
│   └── run_tests.sh
├── src
│   ├── Memory
│   │   └── Model
│   │       └── Fast
│   │           ├── Core
│   │           │   └── sys_alloc.c
│   │           ├── conn_pool.c
│   │           └── net_buf.c
│   ├── asas_config.c
│   ├── asas_kerror.c
│   ├── encryption.c
│   ├── event
│   │   └── model
│   │       ├── asas_events.c
│   │       ├── epoll
│   │       │   └── asas_epoll.c
│   │       └── wepoll
│   │           ├── asas_wepoll.c
│   │           └── wepoll.c
│   ├── http.c
│   ├── main.c
│   └── net
│       ├── asas_connection.c
│       ├── protocols
│       │   ├── ipv4.c
│       │   └── utils
│       │       └── checksum.c
│       └── socket.c
└── tests
    ├── Makefile
    ├── README.md
    ├── edge_cases
    │   ├── malformed.conf
    │   ├── test_config_malformed.c
    │   ├── test_epoll_edge_null.c
    │   ├── test_epoll_max_events.c
    │   └── test_mem_exhaustion.c
    ├── fixtures
    │   ├── certs
    │   │   ├── cert.pem
    │   │   └── key.pem
    │   ├── helpers.c
    │   └── mock_data
    │       └── setting.conf
    ├── integration
    │   └── performance
    │       └── test_epoll_bench_throughput.c
    ├── reports
    │   └── epoll_analysis_report.md
    ├── security
    │   ├── test_config_overflow.c
    │   ├── test_mem_leaks.c
    │   └── test_mem_reset_leak.c
    └── unit
        ├── check_compatibility.c
        ├── checksum_asm.c
        ├── checksum_c.c
        ├── checksum_proV.c
        ├── checksum_test
        ├── test_config_basic.c
        ├── test_epoll_api_flags.c
        ├── test_epoll_basic.c
        ├── test_epoll_data_copy.c
        ├── test_epoll_destroy.c
        ├── test_epoll_event_dispatch.c
        ├── test_epoll_fd_management.c
        ├── test_epoll_init.c
        ├── test_epoll_wait_basic.c
        ├── test_mem_alignment.c
        ├── test_mem_api_sync.c
        ├── test_mem_basic.c
        ├── test_socket_basic.c
        └── test_time_checksum.c
```

## Applications developed using this kernel.
