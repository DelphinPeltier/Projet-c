#include <assert.h>
#include <stdio.h>
#include <time.h>
#include "../include/history.h"
int main(void) {
    HistoryList h;
    history_init(&h,3);
    history_push(&h, time(NULL),   10.0f, 2.0f);
    history_push(&h, time(NULL)+1, 20.0f, 3.0f);
    history_push(&h, time(NULL)+2, 30.0f, 4.0f);
    history_push(&h, time(NULL)+3, 40.0f, 5.0f);
    assert(h.count == 3);
    assert(h.head->ram_usage ==3.0f);
    assert(h.tail->ram_usage == 5.0f);
    assert(h.tail->next == NULL);
    assert(h.head->next->next->next == NULL);
    history_free(&h);
    assert(h.head == NULL);
    assert(h.tail == NULL);
    assert(h.count == 0);
    printf("test history OK ! \n");
    return 0;
}