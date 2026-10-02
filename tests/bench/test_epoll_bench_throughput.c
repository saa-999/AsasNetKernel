#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <unistd.h>
#include <sys/socket.h>
#include "asas/event/epoll.h"

#define ITERATIONS 100000

double get_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

void bench_throughput() {
    AsasEpollEngine *engine = asas_create(1);
    int sv[2];
    socketpair(AF_UNIX, SOCK_STREAM, 0, sv);
    asas_control(engine, ASAS_CTL_ADD, sv[0], ASAS_PLLIN, NULL);

    asas_event_t events[1];
    char buf[1] = {0};

    double start = get_time_ms();
    for (int i = 0; i < ITERATIONS; i++) {
        write(sv[1], "a", 1);
        asas_wait(engine, -1, events);
        read(sv[0], buf, 1);
    }
    double end = get_time_ms();

    double total_time = end - start;
    double events_per_sec = (ITERATIONS / total_time) * 1000.0;
    double avg_latency = (total_time / ITERATIONS) * 1000.0; // in us

    printf("[BENCH] epoll_throughput     : %.0f events/sec\n", events_per_sec);
    printf("[BENCH] event_latency_avg    : %.2f us\n", avg_latency);

    close(sv[0]);
    close(sv[1]);
    asas_destroy(engine);
}

void bench_registration() {
    int num_fds = 1000;
    AsasEpollEngine *engine = asas_create(num_fds);
    int *fds = malloc(sizeof(int) * num_fds * 2);

    for (int i = 0; i < num_fds; i++) {
        int sv[2];
        socketpair(AF_UNIX, SOCK_STREAM, 0, sv);
        fds[i*2] = sv[0];
        fds[i*2+1] = sv[1];
    }

    double start = get_time_ms();
    for (int i = 0; i < num_fds; i++) {
        asas_control(engine, ASAS_CTL_ADD, fds[i*2], ASAS_PLLIN, NULL);
    }
    double end = get_time_ms();

    double total_time = end - start;
    printf("[BENCH] fd_registration_1000 : %.2f ms total / %.2f us per FD\n", total_time, (total_time / num_fds) * 1000.0);

    for (int i = 0; i < num_fds * 2; i++) {
        close(fds[i]);
    }
    free(fds);
    asas_destroy(engine);
}

int main() {
    bench_throughput();
    bench_registration();
    return 0;
}
