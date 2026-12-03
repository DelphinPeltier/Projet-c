#include <stdio.h>
    #include "../include/snapshot.h"

    int snapshot_export_csv(const SystemSnapshot *snap, const
    char *filename) {
        if (snap == NULL || filename == NULL) {
            return -1;
        }

        FILE *f = fopen(filename, "w");
        if (f == NULL) {
            perror("Erreur ouverture fichier CSV");
            return -1;
        }

        fprintf(f,"TIMESTAMP,CPU_GLOBAL,CPU_FREQ_MHZ,CPU_CORES,MEM_TOTAL_KB,MEM_USED_KB,MEM_FREE_KB,MEM_PERCENT,DISK_MOUNT,DISK_TOTAL_MB,DISK_USED_MB,DISK_FREE_MB,NET_IFACE,NET_RX_KBS,NET_TX_KBS\n");
        fprintf(f,"%ld,%.2f,%.1f,%d,%lu,%lu,%lu,%.2f,%s,%llu,%llu,%llu,%s,%.2f,%.2f\n",
                (long)snap->timestamp,
                snap->cpu_total_usage,
                snap->cpu_frequency_mhz,
                snap->cpu_core_count,
                snap->mem_total_kb,
                snap->mem_used_kb,
                snap->mem_free_kb,
                snap->mem_used_pourcentage,
                snap->disk_mount_point[0] ?
                snap->disk_mount_point : "/",
                snap->disk_total_mb,
                snap->disk_used_mb,
                snap->disk_free_mb,
                snap->net_interface[0] ? snap->net_interface :
                "none",
                snap->net_rx_kbs,
                snap->net_tx_kbs);

        fprintf(f, "\nCPU_CORES_USAGE\n");
        for (int i = 0; i < snap->cpu_core_count; i++) {
            fprintf(f, "%.2f%s", snap->cpu_cores_usage[i], (i < snap->cpu_core_count - 1) ? "," : "\n");
        }

        fprintf(f,"\nPID,NAME,USER,CPU_PERCENT,MEM_PERCENT,MEM_KB,STATUS\n");
        for (int i = 0; i < snap->process_count; i++) {
            const ProcessInfo *p = &snap->processes[i];
            fprintf(f, "%d,%s,%s,%.2f,%.2f,%lu,%s\n",
                    p->pid,
                    p->name,
                    p->user,
                    p->cpu_percent,
                    p->mem_percent,
                    p->mem_rss_kb,
                    p->status);
        }

        fclose(f);
        return 0;
    }