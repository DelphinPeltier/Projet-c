#ifndef HISTORY_H
#define HISTORY_H

#include <time.h>

typedef struct HistoryNode {
        time_t timestamp;
        float cpu_usage;
        float ram_usage;
        struct HistoryNode *next;
    } HistoryNode;

typedef struct {
        HistoryNode *head; 
        HistoryNode *tail;  
        int count;  
        int max_size;
    } HistoryList;

    void history_init(HistoryList *history, int max_size);
    int history_push(HistoryList *history, time_t timestamp, float cpu_usage, float ram_usage);
    void history_free(HistoryList *history);

#endif