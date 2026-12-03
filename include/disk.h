#ifndef DISK_H
#define DISK_H
#include "system_metrics.h"

// Remplit les champs disk_* du snapshot. Retourne 0 si OK, 1 si erreur.
int get_disk_info(SystemSnapshot *snap);

#endif
