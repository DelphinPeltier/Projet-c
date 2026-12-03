#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <dirent.h>
#include <pwd.h>
#include <time.h>
#include <unistd.h>
#include "../../include/process.h"
#include "../../include/system_metrics.h"

// Compteurs CPU d'un processus. Un PID peut être réutilisé après la mort d'un
// processus : le couple (pid, demarrage) l'identifie sans ambiguïté.
typedef struct {
    int pid;
    unsigned long long ticks;       // utime + stime
    unsigned long long demarrage;   // instant de création du processus
} proc_stats;

static proc_stats anciens[MAX_PROCESSES];
static int nb_anciens = 0;
static struct timespec ancien_instant;

// Vrai si le nom est entièrement numérique (donc un PID)
static bool est_un_pid(const char *nom){
    for (const char *p = nom; *p != '\0'; p++) {
        if (!isdigit((unsigned char)*p)) return false;
    }
    return nom[0] != '\0';
}

static const char *nom_etat(char lettre){
    switch (lettre) {
        case 'R': return "Running";
        case 'S': return "Sleeping";
        case 'D': return "Disk sleep";
        case 'I': return "Idle";
        case 'T': return "Stopped";
        case 't': return "Traced";
        case 'Z': return "Zombie";
        default:  return "Unknown";
    }
}

// Nom, état, utilisateur et RAM depuis /proc/[PID]/status
static int lire_status(int pid, ProcessInfo *proc){
    char chemin[64];
    snprintf(chemin, sizeof(chemin), "/proc/%d/status", pid);
    FILE *f = fopen(chemin, "r");
    if (f == NULL) return 1;   // processus terminé entre-temps : cas normal

    char ligne[256];
    char lettre = '?';
    unsigned int uid = 0;

    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        // Chaque ligne ne correspond qu'à un seul de ces formats
        if (sscanf(ligne, "Name: %63[^\n]", proc->name) == 1) continue;
        if (sscanf(ligne, "State: %c", &lettre) == 1) continue;
        if (sscanf(ligne, "Uid: %u", &uid) == 1) continue;
        if (sscanf(ligne, "VmRSS: %lu", &proc->mem_rss_kb) == 1) break;
    }
    fclose(f);

    snprintf(proc->status, sizeof(proc->status), "%s", nom_etat(lettre));

    struct passwd *pw = getpwuid(uid);
    if (pw != NULL) {
        snprintf(proc->user, sizeof(proc->user), "%s", pw->pw_name);
    } else {
        snprintf(proc->user, sizeof(proc->user), "%u", uid);
    }
    return 0;
}

// Temps CPU et instant de création depuis /proc/[PID]/stat
static int lire_stat(int pid, proc_stats *stats){
    char chemin[64];
    snprintf(chemin, sizeof(chemin), "/proc/%d/stat", pid);
    FILE *f = fopen(chemin, "r");
    if (f == NULL) return 1;

    char contenu[1024];
    size_t lus = fread(contenu, 1, sizeof(contenu) - 1, f);
    fclose(f);
    contenu[lus] = '\0';

    // Le nom (2e champ) peut contenir des espaces et des parenthèses :
    // on reprend la lecture après la DERNIÈRE parenthèse fermante.
    char *p = strrchr(contenu, ')');
    if (p == NULL) return 1;

    unsigned long long utime, stime;
    // Champ 3 = état, 4 à 13 sautés, 14 = utime, 15 = stime, 16 à 21 sautés, 22 = démarrage
    if (sscanf(p + 1, " %*c %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s"
                      " %llu %llu %*s %*s %*s %*s %*s %*s %llu",
               &utime, &stime, &stats->demarrage) != 3) {
        return 1;
    }
    stats->pid = pid;
    stats->ticks = utime + stime;
    return 0;
}

// % du CPU total de la machine (100 % = tous les coeurs occupés)
static float calculer_cpu(const proc_stats *actuel, double ticks_disponibles){
    if (ticks_disponibles <= 0) return 0;
    for (int i = 0; i < nb_anciens; i++) {
        if (anciens[i].pid == actuel->pid && anciens[i].demarrage == actuel->demarrage) {
            if (actuel->ticks < anciens[i].ticks) return 0;
            float cpu = (actuel->ticks - anciens[i].ticks) / ticks_disponibles * 100;
            return cpu > 100 ? 100 : cpu;
        }
    }
    return 0;   // nouveau processus : pas encore de mesure précédente
}

// Ordre pour qsort : CPU décroissant, puis RAM décroissante, puis PID croissant
static int comparer(const void *a, const void *b){
    const ProcessInfo *pa = a;
    const ProcessInfo *pb = b;
    if (pa->cpu_percent != pb->cpu_percent) return pa->cpu_percent < pb->cpu_percent ? 1 : -1;
    if (pa->mem_rss_kb != pb->mem_rss_kb) return pa->mem_rss_kb < pb->mem_rss_kb ? 1 : -1;
    return (pa->pid > pb->pid) - (pa->pid < pb->pid);
}

int get_process_info(SystemSnapshot *snap){
    snap->process_count = 0;

    DIR *dossier = opendir("/proc");
    if (dossier == NULL){
        perror("/proc");
        return 1;
    }

    struct timespec instant;
    clock_gettime(CLOCK_MONOTONIC, &instant);
    double ticks_disponibles = 0;   // reste à 0 au premier appel
    if (nb_anciens > 0) {
        double secondes = (instant.tv_sec - ancien_instant.tv_sec)
                        + (instant.tv_nsec - ancien_instant.tv_nsec) / 1e9;
        ticks_disponibles = secondes * sysconf(_SC_CLK_TCK) * sysconf(_SC_NPROCESSORS_ONLN);
    }

    static proc_stats actuels[MAX_PROCESSES];
    int nb = 0;
    struct dirent *entree;

    while (nb < MAX_PROCESSES && (entree = readdir(dossier)) != NULL) {
        if (!est_un_pid(entree->d_name)) continue;

        int pid = atoi(entree->d_name);
        ProcessInfo *proc = &snap->processes[nb];
        memset(proc, 0, sizeof(*proc));
        if (lire_stat(pid, &actuels[nb]) != 0 || lire_status(pid, proc) != 0) continue;

        proc->pid = pid;
        proc->cpu_percent = calculer_cpu(&actuels[nb], ticks_disponibles);
        if (snap->mem_total_kb > 0) {
            proc->mem_percent = (float)proc->mem_rss_kb / snap->mem_total_kb * 100;
        }
        nb++;
    }
    closedir(dossier);

    memcpy(anciens, actuels, nb * sizeof(proc_stats));
    nb_anciens = nb;
    ancien_instant = instant;

    snap->process_count = nb;
    qsort(snap->processes, nb, sizeof(ProcessInfo), comparer);
    return 0;
}
