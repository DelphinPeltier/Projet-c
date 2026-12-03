#include <stdio.h>
#include <sys/statvfs.h>
#include "../../include/disk.h"
#include "../../include/system_metrics.h"

#define POINT_MONTAGE "/"
#define OCTETS_PAR_MO (1024ULL * 1024ULL)

int get_disk_info(SystemSnapshot *snap){
    struct statvfs stat;

    if (statvfs(POINT_MONTAGE, &stat) != 0){
        perror("statvfs");
        return 1;
    }

    // f_frsize : taille d'un bloc en octets (l'unité des compteurs f_blocks, f_bfree et f_bavail).
    // Le type unsigned long long évite un dépassement si unsigned long fait 32 bits.
    unsigned long long taille_bloc = stat.f_frsize;
    unsigned long long total = stat.f_blocks * taille_bloc;
    unsigned long long utilise = (stat.f_blocks - stat.f_bfree) * taille_bloc;

    // f_bavail exclut les blocs réservés à root, contrairement à f_bfree :
    // c'est l'espace réellement disponible, comme la colonne "Avail" de df.
    unsigned long long libre = stat.f_bavail * taille_bloc;

    snprintf(snap->disk_mount_point, sizeof(snap->disk_mount_point), "%s", POINT_MONTAGE);
    snap->disk_total_mb = total / OCTETS_PAR_MO;
    snap->disk_used_mb = utilise / OCTETS_PAR_MO;
    snap->disk_free_mb = libre / OCTETS_PAR_MO;

    return 0;
}
