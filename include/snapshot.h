#ifndef SNAPSHOT_H
#define SNAPSHOT_H
#include "system_metrics.h"

int snapshot_export_csv(const SystemSnapshot *snap, const char *filename);
int snapshot_import_csv(SystemSnapshot *snap, const char *filename);

#endif
