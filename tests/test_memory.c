#include <assert.h>
#include <stdio.h>
#include "../include/memory.h"
#include "../include/system_metrics.h"

int main() {
    SystemSnapshot snapshot = {0};
    assert(get_memory_info(&snapshot) == 0);
    assert(snapshot.mem_total_kb > 0);
    assert(snapshot.mem_used_kb <= snapshot.mem_total_kb);
    assert(snapshot.mem_free_kb <= snapshot.mem_total_kb);
    assert(snapshot.mem_used_kb + snapshot.mem_free_kb == snapshot.mem_total_kb);
    assert(snapshot.mem_used_pourcentage >= 0.0 && snapshot.mem_used_pourcentage <= 100.0);
    printf("\ntest_memory.c : OK\n");
    return 0;
}