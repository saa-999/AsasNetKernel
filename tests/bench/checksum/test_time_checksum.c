#include <time.h>
#include <sys/types.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

unsigned short checksum_asm(const void* buff, int len);
unsigned short checksum_c(const void* restrict buff, int len);
unsigned short checksum_pro(const void* restrict buff, int len);

int main(void) {
    int PACKET_SIZE = 5000;
    int ITERATIONS = 100000000;

    void* raw_memory = malloc(PACKET_SIZE + 31);
    if (!raw_memory) {
        return 1;
    }

    uint8_t* packet = (uint8_t*)(((uintptr_t)raw_memory + 31) & ~31);

    for(int i = 0; i < PACKET_SIZE; i++) {
        packet[i] = (uint8_t)(rand() % 256);
    }

    struct timespec start, end;
    uint32_t sum_asm = 0, sum_c = 0, sum_pro = 0;
    double time_asm, time_c, time_pro;

    clock_gettime(CLOCK_MONOTONIC, &start);
    for(int i = 0; i < ITERATIONS; i++) {
        sum_asm += checksum_asm(packet, PACKET_SIZE);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    time_asm = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    clock_gettime(CLOCK_MONOTONIC, &start);
    for(int i = 0; i < ITERATIONS; i++) {
        sum_c += checksum_c(packet, PACKET_SIZE);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    time_c = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    clock_gettime(CLOCK_MONOTONIC, &start);
    for(int i = 0; i < ITERATIONS; i++) {
        sum_pro += checksum_pro(packet, PACKET_SIZE);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    time_pro = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    printf("Iterations  : %d\n", ITERATIONS);
    printf("Packet Size : %d bytes\n", PACKET_SIZE);

    printf("\n[ ASM ]\n");
    printf("Time : %f s\n", time_asm);
    printf("Speed: %.2f GB/s\n", ((double)ITERATIONS * PACKET_SIZE) / (time_asm * 1024 * 1024 * 1024));

    printf("\n[ Pure C ]\n");
    printf("Time : %f s\n", time_c);
    printf("Speed: %.2f GB/s\n", ((double)ITERATIONS * PACKET_SIZE) / (time_c * 1024 * 1024 * 1024));

    printf("\n[ PRO ]\n");
    printf("Time : %f s\n", time_pro);
    printf("Speed: %.2f GB/s\n", ((double)ITERATIONS * PACKET_SIZE) / (time_pro * 1024 * 1024 * 1024));

    free(raw_memory);

    if (sum_asm != sum_c || sum_c != sum_pro) {
        printf("\nERROR: Mismatch!\n");
        printf("ASM: %u | C: %u | PRO: %u\n", sum_asm, sum_c, sum_pro);
        return 1;
    }

    printf("\nSUCCESS: All checksums match.\n");
    return 0;
}
