#include <stdio.h>
#include <stdlib.h>
#include "../include/history.h"


void history_init(HistoryList *list, int max_size){
    if (list == NULL || max_size <= 0){
        return;
    }
    list->head = NULL;
    list->tail = NULL;
    list->count = 0;
    list->max_size = max_size;
}

int history_push(HistoryList *list, time_t timestamp, float cpu_usage, float ram_usage){
    if (list == NULL || list->max_size <= 0){
        return -1;
    }
    HistoryNode *node = malloc(sizeof(HistoryNode));
    if (node == NULL){
        return -1;
    }
    node->timestamp = timestamp;
    node->cpu_usage = cpu_usage;
    node->ram_usage = ram_usage;
    node->next = NULL;

    if (list->head == NULL){
        list->head = node;
        list->tail = node;
    } else {
        list->tail->next = node;
        list->tail = node;
    }
    list->count++;
    if (list->count > list->max_size){
        HistoryNode *temp = list->head;
        list->head = list->head->next;
        free(temp);
        list->count--;
    }
    return 0;
}

void history_free(HistoryList *list){
    if (list == NULL){
        return;
    }
    HistoryNode *current = list->head;
    while (current != NULL){
        HistoryNode *temp = current;
        current = current->next;
        free(temp);
    }
    list->head = NULL;
    list->tail = NULL;
    list->count = 0;
}
