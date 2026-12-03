#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/statvfs.h>
#include "../include/disk.h"
#include "../include/system_metrics.h"

int main(void) {
    static SystemSnapshot snap;

    // 1. Lecture normale
    assert(get_disk_info(&snap) == 0);
    assert(strcmp(snap.disk_mount_point, "/") == 0);

    // 2. Valeurs coherentes entre elles
    assert(snap.disk_total_mb > 0);
    assert(snap.disk_used_mb <= snap.disk_total_mb);
    assert(snap.disk_free_mb <= snap.disk_total_mb);
    // Pas == : les blocs reserves a root ne sont ni utilises ni disponibles
    assert(snap.disk_used_mb + snap.disk_free_mb <= snap.disk_total_mb);

    // 3. Comparaison avec un statvfs direct
    struct statvfs st;
    assert(statvfs("/", &st) == 0);
    unsigned long long bloc = st.f_frsize;
    long long total = st.f_blocks * bloc / (1024 * 1024);
    long long utilise = (st.f_blocks - st.f_bfree) * bloc / (1024 * 1024);
    long long libre = st.f_bavail * bloc / (1024 * 1024);
    assert((long long)snap.disk_total_mb == total);
    // Tolerance de 100 Mo : un autre programme peut ecrire entre les deux mesures
    long long ecart_utilise = (long long)snap.disk_used_mb - utilise;
    long long ecart_libre = (long long)snap.disk_free_mb - libre;
    assert(ecart_utilise >= -100 && ecart_utilise <= 100);
    assert(ecart_libre >= -100 && ecart_libre <= 100);

    printf("test_disk.c : OK\n");
    return 0;
}
