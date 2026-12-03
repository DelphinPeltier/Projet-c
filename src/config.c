#include <stdio.h>
#include "../include/config.h"

void config_set_defaults(AppConfig *cfg){
    cfg->refresh_ms = 1000;
    cfg->history_size = 60;
    snprintf(cfg->export_dir, sizeof(cfg->export_dir), "snapshots");
    snprintf(cfg->font_path, sizeof(cfg->font_path), "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
}

int config_load(const char *filepath, AppConfig *cfg){
    config_set_defaults(cfg);
    FILE *file = fopen(filepath, "r");
    if(file == NULL){
        perror("Error opening config file");
        return -1;
    }
    char line[256];
    while(fgets(line, sizeof(line), file) != NULL){
        if(sscanf(line, "refresh_ms = %d", &cfg->refresh_ms) == 1){
            continue;
        }
        if(sscanf(line, "history_size = %d", &cfg->history_size) == 1){
            continue;
        }
        if(sscanf(line, "export_dir = %s", cfg->export_dir) == 1){
            continue;
        }
        if(sscanf(line, "font_path = %s", cfg->font_path) == 1){
            continue;
        }
    }
    fclose(file);
    return 0;
}

