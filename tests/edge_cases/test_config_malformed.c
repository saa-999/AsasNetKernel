#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "asas_config.h"

/**
 * Verification test for FIX-03: Malformed Config Input
 * This test confirms that malformed lines (missing value or whitespace-only)
 * are skipped and do not crash the parser.
 */
int main() {
    printf("Testing Malformed Config Input...\n");
    
    const char *tmp_file = "tests/edge_cases/malformed.conf";
    FILE *f = fopen(tmp_file, "w");
    assert(f != NULL);
    
    fprintf(f, "server_version=1.0.0\n");
    fprintf(f, "invalid_line\n"); // No '='
    fprintf(f, "empty_val=\n");    // Missing value
    fprintf(f, "space_val=   \n"); // Whitespace value
    fprintf(f, "log_path=/tmp/asas.log\n");
    fclose(f);
    
    AsasConfig_t config;
    memset(&config, 0, sizeof(config));
    
    int res = asas_config_load(&config, tmp_file);
    assert(res == 0);
    
    // Verify valid parts were parsed
    assert(strcmp(config.version, "1.0.0") == 0);
    assert(strcmp(config.path, "/tmp/asas.log") == 0);
    
    printf("Malformed Config Input test passed!\n");
    return 0;
}
