#ifndef PROCESS_H
#define PROCESS_H
#include "system_metrics.h"

// Remplit processes[] (trié par CPU puis RAM décroissants) et process_count.
// À appeler après get_memory_info : utilise mem_total_kb pour le % de RAM.
// Retourne 0 si OK, 1 si erreur.
int get_process_info(SystemSnapshot *snap);

#endif
