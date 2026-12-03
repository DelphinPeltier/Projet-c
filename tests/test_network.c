#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../include/network.h"
#include "../include/system_metrics.h"

int main(void) {
    static SystemSnapshot snap;
    // Valeurs fausses : le premier appel doit les remettre a 0
    snap.net_rx_kbs = 999.0f;
    snap.net_tx_kbs = 999.0f;

    int retour = get_network_info(&snap);

    // 1. Premier appel : pas de mesure precedente, donc debit nul
    assert(snap.net_rx_kbs == 0.0f);
    assert(snap.net_tx_kbs == 0.0f);

    // 2. Machine sans interface autre que lo : erreur et nom vide
    if (retour != 0) {
        assert(retour == 1);
        assert(snap.net_interface[0] == '\0');
        printf("test_network.c : OK (aucune interface)\n");
        return 0;
    }

    // 3. Interface trouvee
    assert(snap.net_interface[0] != '\0');
    assert(strcmp(snap.net_interface, "lo") != 0);

    // 4. Deuxieme appel : meme interface, debits plausibles
    char interface[STRING_SHORT];
    snprintf(interface, sizeof(interface), "%s", snap.net_interface);
    usleep(500000);
    assert(get_network_info(&snap) == 0);
    assert(strcmp(snap.net_interface, interface) == 0);
    // 100 Go/s max : attrape un depassement de la soustraction non signee
    assert(snap.net_rx_kbs >= 0.0f && snap.net_rx_kbs < 1e8f);
    assert(snap.net_tx_kbs >= 0.0f && snap.net_tx_kbs < 1e8f);

    printf("test_network.c : OK\n");
    return 0;
}
