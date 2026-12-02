#include <stdio.h>
#include <string.h>
#include "../include/cpu.h"
#include "../include/system_metrics.h"
#include <stdbool.h>

typedef struct {
    unsigned long temps_total;
    unsigned long temps_inactif;
    unsigned long coeurs_total[MAX_CORES];
    unsigned long coeurs_inactif[MAX_CORES];
} cpu_stats;

static cpu_stats ancien_temps = {0};
static bool premier_appel = true;

cpu_stats get_cpu_temp(void){
    FILE *f = fopen("/proc/stat", "r");
    if (f == NULL){
        printf("echec de l'ouverture du fichier");
        return (cpu_stats){0, 0, {0}, {0}};
    }

    cpu_stats stats;
    char ligne[256];
    int valeur[10];
    int cpu_index = 0;

    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        if (strncmp(ligne, "cpu ", 4) == 0) {
            if (sscanf(ligne, "cpu %d %d %d %d %d %d %d %d %d %d",
                       &valeur[0], &valeur[1], &valeur[2], &valeur[3], &valeur[4],
                       &valeur[5], &valeur[6], &valeur[7], &valeur[8], &valeur[9]) == 10) {
                stats.temps_inactif = valeur[3] + valeur[4];
                stats.temps_total = valeur[0] + valeur[1] + valeur[2] + valeur[3] + valeur[4] +
                                    valeur[5] + valeur[6] + valeur[7] + valeur[8] + valeur[9];
            }
        } else if (sscanf(ligne, "cpu%d %d %d %d %d %d %d %d %d %d %d",
                          &cpu_index,
                          &valeur[0], &valeur[1], &valeur[2], &valeur[3], &valeur[4],
                          &valeur[5], &valeur[6], &valeur[7], &valeur[8], &valeur[9]) == 11) {
            if (cpu_index < MAX_CORES) {
                stats.coeurs_inactif[cpu_index] = valeur[3] + valeur[4];
                stats.coeurs_total[cpu_index] = valeur[0] + valeur[1] + valeur[2] + valeur[3] + valeur[4] +
                                                valeur[5] + valeur[6] + valeur[7] + valeur[8] + valeur[9];
            }
        }
    }

    fclose(f);
    return stats;
}

int get_cpu_info(SystemSnapshot *snap){
    //NB de coeurs et cpu frequence
    FILE *f = fopen("/proc/cpuinfo", "r");
    if (f == NULL){
        printf("echec de l'ouverture du fichier");
        return 1;
    }
    char ligne[256];
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        if (strncmp(ligne, "siblings", 8) == 0) {
            char *p = strchr(ligne, ':');
            if (p) sscanf(p + 1, "%d", &snap->cpu_core_count);
        }
        else if (strncmp(ligne, "cpu MHz", 7) == 0) {
            char *p = strchr(ligne, ':');
            if (p) sscanf(p + 1, "%f", &snap->cpu_frequency_mhz);
        }
    }
    fclose(f);

    if(premier_appel){
        ancien_temps = get_cpu_temp();
        premier_appel = false;
        return 0;
    }else{
        cpu_stats temps2 = get_cpu_temp();
        unsigned long delta_total = temps2.temps_total - ancien_temps.temps_total > 0 ? temps2.temps_total - ancien_temps.temps_total : 1;
        unsigned long delta_inactif = temps2.temps_inactif - ancien_temps.temps_inactif;
        snap->cpu_total_usage = ((float)(delta_total - delta_inactif) / delta_total) * 100;
        for (int i = 0; i < (snap->cpu_core_count); i++) {
            unsigned long delta_total_core = temps2.coeurs_total[i] - ancien_temps.coeurs_total[i] > 0 ? temps2.coeurs_total[i] - ancien_temps.coeurs_total[i] : 1;
            unsigned long delta_inactif_core = temps2.coeurs_inactif[i] - ancien_temps.coeurs_inactif[i];
            snap->cpu_cores_usage[i] = ((float)(delta_total_core - delta_inactif_core) / delta_total_core) * 100;
        }
        ancien_temps = temps2;
    }
    return 0;
}