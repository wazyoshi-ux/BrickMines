#ifndef BRICK_RECORDS_H
#define BRICK_RECORDS_H
#include "mines.h"
typedef struct { uint32_t best_ms[MINE_PRESET_COUNT]; } MineRecords;
void records_load(MineRecords *records, const char *path);
int records_improve(MineRecords *records, int preset, uint32_t elapsed_ms);
int records_save(const MineRecords *records, const char *path);
void format_duration(char *out, unsigned capacity, uint32_t ms);
#endif
