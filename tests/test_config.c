#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../include/config.h"

int main(void) {
    AppConfig cfg;

    // 1. Chargement du fichier de configuration normal
    assert(config_load("etc/config.ini", &cfg) == 0);
    assert(cfg.refresh_ms == 1000);
    assert(cfg.history_size == 60);
    assert(strcmp(cfg.export_dir, "snapshots") == 0);

    // 2. Fichier inexistant : renvoie -1 mais conserve les valeurs par defaut
    assert(config_load("etc/n_existe_pas.ini", &cfg) == -1);
    assert(cfg.refresh_ms == 1000);
    assert(cfg.history_size == 60);
    assert(strcmp(cfg.export_dir, "snapshots") == 0);

    // 3. Fichier vide : renvoie 0 et conserve les valeurs par defaut
    FILE *f = fopen("/tmp/test_empty.ini", "w");
    assert(f != NULL);
    fclose(f);
    assert(config_load("/tmp/test_empty.ini", &cfg) == 0);
    assert(cfg.refresh_ms == 1000);
    assert(cfg.history_size == 60);
    remove("/tmp/test_empty.ini");

    // 4. Valeurs invalides dans le fichier : ignorees au profit des defauts
    f = fopen("/tmp/test_invalid.ini", "w");
    assert(f != NULL);
    fprintf(f, "refresh_ms = -50\nhistory_size = 0\n");
    fclose(f);
    assert(config_load("/tmp/test_invalid.ini", &cfg) == 0);
    assert(cfg.refresh_ms == 1000);
    assert(cfg.history_size == 60);
    remove("/tmp/test_invalid.ini");

    printf("test_config.c : OK\n");
    return 0;
}
