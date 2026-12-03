#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../include/snapshot.h"
#include "../include/system_metrics.h"

int main(void) {
    // 1. Cas limites : pointeurs NULL et fichier inexistant
    assert(snapshot_export_csv(NULL, "/tmp/test_snap.csv") == -1);
    assert(snapshot_import_csv(NULL, "/tmp/test_snap.csv") == -1);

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
    snprintf(snap.disk_mount_point, sizeof(snap.disk_mount_point), "/");
    snap.disk_total_mb = 100000;
    snap.disk_used_mb = 40000;
    snap.disk_free_mb = 60000;
    snprintf(snap.net_interface, sizeof(snap.net_interface), "eth0");
    snap.net_rx_kbs = 12.5f;
    snap.net_tx_kbs = 3.25f;

    snap.process_count = 1;
    snap.processes[0].pid = 1234;
    snprintf(snap.processes[0].name, sizeof(snap.processes[0].name), "bash");
    snprintf(snap.processes[0].user, sizeof(snap.processes[0].user), "delph");
    snap.processes[0].cpu_percent = 1.5f;
    snap.processes[0].mem_percent = 0.8f;
    snap.processes[0].mem_rss_kb = 4096;
    snprintf(snap.processes[0].status, sizeof(snap.processes[0].status), "Sleeping");

    assert(snapshot_export_csv(&snap, NULL) == -1);
    assert(snapshot_import_csv(&snap, "/tmp/n_existe_pas.csv") == -1);

    // 2. Export nominal vers un fichier temporaire
    const char *path = "/tmp/test_snap.csv";
    assert(snapshot_export_csv(&snap, path) == 0);

    // 3. Import dans une structure vierge et verification champ par champ
    SystemSnapshot loaded = {0};
    assert(snapshot_import_csv(&loaded, path) == 0);
    assert(loaded.timestamp == 1700000000);
    assert(loaded.cpu_total_usage == 42.5f);
    assert(loaded.cpu_core_count == 2);
    assert(loaded.cpu_cores_usage[0] == 30.0f);
    assert(loaded.cpu_cores_usage[1] == 55.0f);
    assert(loaded.mem_total_kb == 8000000);
    assert(loaded.mem_used_pourcentage == 25.0);
    assert(strcmp(loaded.disk_mount_point, "/") == 0);
    assert(strcmp(loaded.net_interface, "eth0") == 0);
    assert(loaded.process_count == 1);
    assert(loaded.processes[0].pid == 1234);
    assert(strcmp(loaded.processes[0].name, "bash") == 0);
    assert(strcmp(loaded.processes[0].status, "Sleeping") == 0);

    remove(path);

    // 4. Fichier vide : doit renvoyer -1 proprement
    FILE *empty = fopen("/tmp/test_empty_snap.csv", "w");
    assert(empty != NULL);
    fclose(empty);
    assert(snapshot_import_csv(&loaded, "/tmp/test_empty_snap.csv") == -1);
    remove("/tmp/test_empty_snap.csv");

    printf("test_snapshot.c : OK\n");
    return 0;
}
