#ifndef SNAPSHOT_H
#define SNAPSHOT_H
#include "system_metrics.h"

int snapshot_export_csv(const SystemSnapshot *snap, const char *filename);

#endif