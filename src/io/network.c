#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include "../../include/network.h"
#include "../../include/system_metrics.h"

// Une mesure : les compteurs cumulés d'une interface à un instant donné
typedef struct {
    char interface[STRING_SHORT];
    unsigned long long rx_octets;
    unsigned long long tx_octets;
    struct timespec instant;
} net_stats;

static net_stats ancien = {0};
static bool premier_appel = true;

// Lit les compteurs de la première interface différente de "lo".
// Retourne 0 si OK, 1 si erreur ou si aucune interface n'est trouvée.
static int lire_compteurs(net_stats *stats){
    FILE *f = fopen("/proc/net/dev", "r");
    if (f == NULL){
        perror("/proc/net/dev");
        return 1;
    }

    char ligne[512];
    bool trouve = false;

    while (!trouve && fgets(ligne, sizeof(ligne), f) != NULL) {
        // 1er nombre = octets recus, 9e = octets envoyes : on saute les 7 du milieu.
        // Les deux lignes d'en-tête n'ont pas de ':' donc sscanf ne renvoie pas 3.
        if (sscanf(ligne, " %31[^:]: %llu %*u %*u %*u %*u %*u %*u %*u %llu",
                   stats->interface, &stats->rx_octets, &stats->tx_octets) == 3) {
            trouve = strcmp(stats->interface, "lo") != 0;
        }
    }

    fclose(f);

    if (!trouve){
        return 1;
    }
    clock_gettime(CLOCK_MONOTONIC, &stats->instant);
    return 0;
}

int get_network_info(SystemSnapshot *snap){
    net_stats actuel = {0};

    // Par défaut 0 : premier appel, interface absente ou changée
    snap->net_rx_kbs = 0;
    snap->net_tx_kbs = 0;

    if (lire_compteurs(&actuel) != 0){
        snap->net_interface[0] = '\0';
        premier_appel = true;
        return 1;
    }
    snprintf(snap->net_interface, sizeof(snap->net_interface), "%s", actuel.interface);

    // Un débit n'a de sens qu'entre deux mesures de la même interface
    if (!premier_appel && strcmp(actuel.interface, ancien.interface) == 0) {
        double secondes = (actuel.instant.tv_sec - ancien.instant.tv_sec)
                        + (actuel.instant.tv_nsec - ancien.instant.tv_nsec) / 1e9;

        // Si un compteur a diminué (interface réinitialisée), la soustraction
        // non signée donnerait un nombre énorme : on garde 0.
        if (secondes > 0) {
            if (actuel.rx_octets >= ancien.rx_octets) {
                snap->net_rx_kbs = (actuel.rx_octets - ancien.rx_octets) / 1024.0 / secondes;
            }
            if (actuel.tx_octets >= ancien.tx_octets) {
                snap->net_tx_kbs = (actuel.tx_octets - ancien.tx_octets) / 1024.0 / secondes;
            }
        }
    }

    ancien = actuel;
    premier_appel = false;
    return 0;
}
