#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../include/snapshot.h"
#include "../include/system_metrics.h"

int main(void) {
    // 1. Cas limites : pointeurs NULL
    assert(snapshot_export_csv(NULL, "/tmp/test_snap.csv") == -1);

    SystemSnapshot snap = {0};
    snap.timestamp = 1700000000;
    snap.cpu_total_usage = 42.5f;
    snap.cpu_frequency_mhz = 2500.0f;
    snap.cpu_core_count = 2;
    snap.cpu_cores_usage[0] = 30.0f;
    snap.cpu_cores_usage[1] = 55.0f;
    snap.mem_total_kb = 8000000;
    snap.mem_used_kb = 2000000;
    snap.mem_free_kb = 6000000;
    snap.mem_used_pourcentage = 25.0;

    assert(snapshot_export_csv(&snap, NULL) == -1);

    // 2. Export nominal vers un fichier temporaire
    const char *path = "/tmp/test_snap.csv";
    assert(snapshot_export_csv(&snap, path) == 0);

    // 3. Verification que le fichier existe et commence bien par l'en-tete CSV
    FILE *f = fopen(path, "r");
    assert(f != NULL);

    char line[512];
    assert(fgets(line, sizeof(line), f) != NULL);
    assert(strncmp(line, "TIMESTAMP,CPU_GLOBAL", 20) == 0);

    assert(fgets(line, sizeof(line), f) != NULL);
    assert(strncmp(line, "1700000000,42.50", 16) == 0);

    fclose(f);
    remove(path);

    printf("test_snapshot.c : OK\n");
    return 0;
}
