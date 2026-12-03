#ifndef CONFIG_H
#define CONFIG_H
typedef struct AppConfig {
    int refresh_ms; 
    int history_size; 
    char export_dir[128]; 
    char font_path[256]; 
} AppConfig;

void config_set_defaults(AppConfig *cfg);
int config_load(const char *filepath, AppConfig *cfg);

#endif