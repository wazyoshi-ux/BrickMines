#include "mines.h"
#include <string.h>

const MinePreset mine_presets[MINE_PRESET_COUNT] = {
    {"TINY",10,6,8}, {"SMALL",14,9,18}, {"MEDIUM",18,12,32},
    {"LARGE",22,14,52}, {"XL",26,17,76}, {"XXL",30,19,104}, {"MAX",32,21,132}
};
static int valid(const MineGame *g,int x,int y) {
    return x>=0 && y>=0 && x<g->width && y<g->height;
}
static uint32_t next_random(MineGame *g) {
    uint32_t x=g->seed;
    x^=x<<13; x^=x>>17; x^=x<<5;
    return g->seed=x;
}
void mine_reset(MineGame *g,int preset,uint32_t seed) {
    if(preset<0 || preset>=MINE_PRESET_COUNT) preset=0;
    memset(g,0,sizeof(*g));
    g->width=mine_presets[preset].width;
    g->height=mine_presets[preset].height;
    g->mines=mine_presets[preset].mines;
    g->seed=seed?seed:1;
    g->status=MINE_READY;
}
/* Generate on the first reveal, excluding that cell and its neighbors. */
static void generate(MineGame *g,int first_x,int first_y) {
    int candidates[MINE_MAX_CELLS], n=0;
    for(int y=0;y<g->height;y++) for(int x=0;x<g->width;x++) {
        if(x>=first_x-1 && x<=first_x+1 && y>=first_y-1 && y<=first_y+1) continue;
        candidates[n++]=y*g->width+x;
    }
    for(int i=0;i<g->mines;i++) {
        int pick=i+(int)(next_random(g)%(uint32_t)(n-i));
        int index=candidates[pick]; candidates[pick]=candidates[i]; candidates[i]=index;
        g->cells[index].mine=1;
    }
    for(int y=0;y<g->height;y++) for(int x=0;x<g->width;x++) {
        MineCell *cell=&g->cells[y*g->width+x];
        if(cell->mine) continue;
        for(int dy=-1;dy<=1;dy++) for(int dx=-1;dx<=1;dx++)
            if(valid(g,x+dx,y+dy) && g->cells[(y+dy)*g->width+x+dx].mine) cell->adjacent++;
    }
    g->status=MINE_PLAYING;
}
void mine_flag(MineGame *g,int x,int y) {
    if(!valid(g,x,y) || (g->status!=MINE_READY && g->status!=MINE_PLAYING)) return;
    MineCell *cell=&g->cells[y*g->width+x];
    if(cell->open) return;
    if(cell->flag) { cell->flag=0; g->flags--; }
    else if(g->flags<g->mines) { cell->flag=1; g->flags++; }
}
void mine_reveal(MineGame *g,int x,int y) {
    if(!valid(g,x,y) || (g->status!=MINE_READY && g->status!=MINE_PLAYING)) return;
    MineCell *cell=&g->cells[y*g->width+x];
    if(cell->open || cell->flag) return;
    if(g->status==MINE_READY) generate(g,x,y);
    if(cell->mine) { cell->open=1; g->status=MINE_LOST; return; }
    /* Mark cells when enqueued so each cell enters the bounded queue once. */
    int queue[MINE_MAX_CELLS], head=0, tail=0;
    cell->open=1; g->opened++; queue[tail++]=y*g->width+x;
    while(head<tail) {
        int index=queue[head++], cx=index%g->width, cy=index/g->width;
        if(g->cells[index].adjacent) continue;
        for(int dy=-1;dy<=1;dy++) for(int dx=-1;dx<=1;dx++) {
            int nx=cx+dx, ny=cy+dy;
            if(!valid(g,nx,ny)) continue;
            int ni=ny*g->width+nx; MineCell *next=&g->cells[ni];
            if(next->open || next->flag || next->mine) continue;
            next->open=1; g->opened++; queue[tail++]=ni;
        }
    }
    if(g->opened==g->width*g->height-g->mines) g->status=MINE_WON;
}
