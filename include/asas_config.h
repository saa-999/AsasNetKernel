#ifndef ASAS_CONFIG_H
#define ASAS_CONFIG_H



#define ASAS_MAX_PATH 512
#define ASAS_MAX_VERSION 64

#define ASAS_MAX_LINE 1024

typedef struct AsasConfig{
    char path[ASAS_MAX_PATH];
    char version[ASAS_MAX_VERSION];
}AsasConfig_t;

int asas_config_load(AsasConfig_t *config, const char *path);


#endif // ASAS_CONFIG_H