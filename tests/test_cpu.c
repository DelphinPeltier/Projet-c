#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include "../include/cpu.h"
#include "../include/system_metrics.h"

int main() {
    SystemSnapshot snapshot = {0};
    assert(get_cpu_info(&snapshot) == 0);
    assert(snapshot.cpu_core_count > 0 && snapshot.cpu_core_count <= MAX_CORES);
    assert(snapshot.cpu_frequency_mhz > 0.0f);
    usleep(500000);
    assert(get_cpu_info(&snapshot) == 0);
    assert(snapshot.cpu_total_usage >= 0.0f && snapshot.cpu_total_usage <= 100.0f);
    for (int i = 0; i < snapshot.cpu_core_count; i++) {
        assert(snapshot.cpu_cores_usage[i] >= 0.0f && snapshot.cpu_cores_usage[i] <= 100.0f);
    }
    printf("\ntest_cpu.c : OK\n");
    return 0;
}