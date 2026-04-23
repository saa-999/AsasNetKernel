#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include "asas_config.h"

// Tests if the configuration parser safely handles over-sized input values
void test_config_overflow() {
    printf("Running test_config_overflow...\n");
    const char *tmp_config = "overflow_tmp.conf";
    FILE *f = fopen(tmp_config, "w");
    if (!f) {
        perror("Failed to create overflow config");
        exit(1);
    }
    
    // Create a version string (200 chars) exceeding ASAS_MAX_VERSION (64)
    fprintf(f, "server_version=");
    for(int i=0; i<200; i++) fputc('A', f);
    fprintf(f, "\n");
    
    fclose(f);
    
    AsasConfig_t config;
    memset(&config, 0, sizeof(config));
    
    int res = asas_config_load(&config, tmp_config);
    assert(res == 0);
    
    // Verify that the version string was truncated correctly and is null-terminated
    assert(strlen(config.version) == ASAS_MAX_VERSION - 1);
    assert(config.version[ASAS_MAX_VERSION - 1] == '\0');
    
    remove(tmp_config);
}

int main() {
    test_config_overflow();
    printf("SUCCESS: Config overflow tests passed.\n");
    return 0;
}
