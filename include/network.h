#ifndef NETWORK_H
#define NETWORK_H
#include "system_metrics.h"

// Remplit les champs net_* du snapshot. Retourne 0 si OK, 1 si erreur.
int get_network_info(SystemSnapshot *snap);

#endif
