#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include "asas_config.h"

// Tests the loading and parsing of a standard configuration file
void test_config_load() {
    printf("Running test_config_load...\n");
    const char *tmp_config = "test_config_tmp.conf";
    FILE *f = fopen(tmp_config, "w");
    if (!f) {
        perror("Failed to create test config");
        exit(1);
    }
    fprintf(f, "server_version=1.2.3\n");
    fprintf(f, "log_path=/var/log/asas.log\n");
    fprintf(f, "# Comment line\n");
    fprintf(f, "\n"); // Empty line
    fclose(f);
    
    AsasConfig_t config;
    memset(&config, 0, sizeof(config));
    
    int res = asas_config_load(&config, tmp_config);
    assert(res == 0);
    assert(strcmp(config.version, "1.2.3") == 0);
    assert(strcmp(config.path, "/var/log/asas.log") == 0);
    
    remove(tmp_config);
}

int main() {
    test_config_load();
    printf("SUCCESS: Config basic tests passed.\n");
    return 0;
}
