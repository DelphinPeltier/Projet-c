#include <stdio.h>
#include "../include/config.h"

void config_set_defaults(AppConfig *cfg){
    cfg->refresh_ms = 1000;
    cfg->history_size = 60;
    snprintf(cfg->export_dir, sizeof(cfg->export_dir), "snapshots");
    snprintf(cfg->font_path, sizeof(cfg->font_path), "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
}

int config_load(const char *filepath, AppConfig *cfg){
    if(cfg == NULL){
        return -1;
    }
    config_set_defaults(cfg);
    if(filepath == NULL){
        return -1;
    }
    FILE *file = fopen(filepath, "r");
    if(file == NULL){
        perror("Error opening config file");
        return -1;
    }
    char line[256];
    int tmp = 0;
    while(fgets(line, sizeof(line), file) != NULL){
        if(sscanf(line, "refresh_ms = %d", &tmp) == 1){
            if(tmp >= 100) cfg->refresh_ms = tmp;
            continue;
        }
        if(sscanf(line, "history_size = %d", &tmp) == 1){
            if(tmp > 0) cfg->history_size = tmp;
            continue;
        }
        if(sscanf(line, "export_dir = %127s", cfg->export_dir) == 1){
            continue;
        }
        if(sscanf(line, "font_path = %255s", cfg->font_path) == 1){
            continue;
        }
    }
    fclose(file);
    return 0;
}

