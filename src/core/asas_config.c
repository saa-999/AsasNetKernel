#include "asas/core/asas_config.h"

#include <stdio.h>
#include <string.h>

static void trim_newline(char *str) {
    size_t len = strlen(str);
    if (len > 0 && str[len - 1] == '\n') {
        str[len - 1] = '\0';
    }
}

int asas_config_load(AsasConfig_t *config, const char *path) {
    if(config == NULL || path == NULL){
        fprintf(stderr, "Invalid arguments to asas_config_load\n");
        return -1;
    }
    FILE *file = fopen(path, "r");
   if(file == NULL){
     perror("Failed to open config file");
        return -1;
   }
   char line[ASAS_MAX_LINE];
    while (fgets(line, sizeof(line), file)){
        trim_newline(line);
        if(line[0] == '#' || line[0] == '\0'){
            continue; // Skip comments and empty lines
        }
        char *delimiter = strchr(line, '=');
        if (delimiter == NULL) {
            fprintf(stderr, "Invalid config line: %s\n", line);
            continue; // Skip invalid lines
        }
        *delimiter = '\0'; // Split key and value
        char *key = line;
        char *value = delimiter + 1;

        if (*value == '\0') {
            fprintf(stderr, "Error: Missing value for key: %s\n", key);
            continue;
        }
        char *p = value;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0') {
            fprintf(stderr, "Warning: Whitespace-only value for key: %s\n", key);
            continue;
        }

        if(strcmp(key,"server_version") == 0){
            strncpy(config->version, value, ASAS_MAX_VERSION - 1);
        }else if (strcmp(key,"log_path") == 0)
        {
            strncpy(config->path, value, ASAS_MAX_PATH - 1);
        }
        
    }
    fclose(file);
    return 0;

}


