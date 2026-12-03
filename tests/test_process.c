#include <assert.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../include/memory.h"
#include "../include/process.h"
#include "../include/system_metrics.h"

static SystemSnapshot snap;

static const ProcessInfo *chercher(int pid) {
    for (int i = 0; i < snap.process_count; i++) {
        if (snap.processes[i].pid == pid) return &snap.processes[i];
    }
    return NULL;
}

int main(void) {
    // Enfant actif au nom piege (parenthese et espace) : boucle infinie. alarm(10) le tue si le test echoue avant kill
    pid_t actif = fork();
    assert(actif >= 0);
    if (actif == 0) {
        prctl(PR_SET_NAME, "a) b (c");
        alarm(10);
        for (;;) {
        }
    }

    // Enfant zombie : termine, mais pas encore recupere par waitpid
    pid_t zombie = fork();
    assert(zombie >= 0);
    if (zombie == 0) _exit(0);

    // 1. Premier appel : aucune mesure precedente, donc CPU nul partout
    assert(get_memory_info(&snap) == 0);
    assert(get_process_info(&snap) == 0);
    assert(snap.process_count > 0 && snap.process_count <= MAX_PROCESSES);
    for (int i = 0; i < snap.process_count; i++) {
        assert(snap.processes[i].cpu_percent == 0.0f);
    }

    // 2. Deuxieme appel : valeurs dans les bornes et liste triee
    usleep(500000);
    assert(get_process_info(&snap) == 0);
    for (int i = 0; i < snap.process_count; i++) {
        const ProcessInfo *p = &snap.processes[i];
        assert(p->pid > 0);
        assert(p->user[0] != '\0');
        assert(p->cpu_percent >= 0.0f && p->cpu_percent <= 100.0f);
        assert(p->mem_percent >= 0.0f && p->mem_percent <= 100.0f);
        if (i > 0) {
            const ProcessInfo *avant = &snap.processes[i - 1];
            assert(avant->cpu_percent >= p->cpu_percent);
            if (avant->cpu_percent == p->cpu_percent) {
                assert(avant->mem_rss_kb >= p->mem_rss_kb);
            }
        }
    }

    // 3. Notre propre processus
    const ProcessInfo *moi = chercher(getpid());
    assert(moi != NULL);
    assert(strcmp(moi->name, "test_process") == 0);
    assert(strcmp(moi->status, "Running") == 0);
    assert(moi->mem_rss_kb > 0);
    assert(moi->mem_percent > 0.0f);

    // 4. L'enfant actif consomme du CPU, sans depasser un coeur (marge de 50 %)
    const ProcessInfo *p_actif = chercher(actif);
    assert(p_actif != NULL);
    assert(strcmp(p_actif->name, "a) b (c") == 0);
    assert(p_actif->cpu_percent > 0.0f);
    assert(p_actif->cpu_percent <= 150.0f / sysconf(_SC_NPROCESSORS_ONLN));

    // 5. L'enfant termine est un zombie, sans RAM
    const ProcessInfo *p_zombie = chercher(zombie);
    assert(p_zombie != NULL);
    assert(strcmp(p_zombie->status, "Zombie") == 0);
    assert(p_zombie->mem_rss_kb == 0);

    // 6. Une fois recuperes, les enfants disparaissent de la liste
    kill(actif, SIGKILL);
    waitpid(actif, NULL, 0);
    waitpid(zombie, NULL, 0);
    assert(get_process_info(&snap) == 0);
    assert(chercher(actif) == NULL);
    assert(chercher(zombie) == NULL);

    printf("test_process.c : OK\n");
    return 0;
}
