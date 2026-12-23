#ifndef BRICK_MINES_H
#define BRICK_MINES_H
#include <stdint.h>
#define MINE_MAX_W 32
#define MINE_MAX_H 21
#define MINE_PRESET_COUNT 7
#define MINE_MAX_CELLS (MINE_MAX_W * MINE_MAX_H)
typedef struct { uint8_t mine, adjacent, open, flag; } MineCell;
typedef enum { MINE_READY, MINE_PLAYING, MINE_WON, MINE_LOST } MineStatus;
typedef struct { const char *name; int width, height, mines; } MinePreset;
typedef struct {
    MineCell cells[MINE_MAX_CELLS];
    int width, height, mines, flags, opened;
    uint32_t seed;
    MineStatus status;
} MineGame;
extern const MinePreset mine_presets[MINE_PRESET_COUNT];
void mine_reset(MineGame *g, int preset, uint32_t seed);
void mine_reveal(MineGame *g, int x, int y);
void mine_flag(MineGame *g, int x, int y);
#endif
