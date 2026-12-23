#include "../src/mines.h"
#include "../src/records.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    MineRecords records,loaded;
    const char *path="build/test-mine-records.txt";
    records_load(&records,"build/nonexistent-mine-records.txt");
    assert(!records.best_ms[0]);
    assert(records_improve(&records,0,12345));
    assert(!records_improve(&records,0,15000));
    assert(records_improve(&records,0,10000));
    assert(records_improve(&records,6,62540));
    assert(records_save(&records,path));
    records_load(&loaded,path);
    assert(memcmp(&records,&loaded,sizeof(records))==0);
    remove(path);
    char duration[32]; format_duration(duration,sizeof(duration),62540);
    assert(strcmp(duration,"01:02.5")==0);
    MineGame g,other;
    for(int p=0;p<MINE_PRESET_COUNT;p++) for(uint32_t seed=1;seed<=100;seed++) {
        mine_reset(&g,p,seed);
        assert(g.status==MINE_READY && g.opened==0 && g.flags==0);
        int x=(int)(seed%(uint32_t)g.width), y=(int)((seed*7)%(uint32_t)g.height);
        mine_flag(&g,x,y);
        mine_reveal(&g,x,y);
        assert(g.status==MINE_READY && g.flags==1);
        mine_flag(&g,x,y);
        mine_reveal(&g,x,y);
        assert(g.status==MINE_PLAYING || g.status==MINE_WON);
        int mines=0,opened=0;
        for(int j=0;j<g.height;j++) for(int i=0;i<g.width;i++) {
            MineCell c=g.cells[j*g.width+i];
            mines+=c.mine; opened+=c.open;
            if(i>=x-1 && i<=x+1 && j>=y-1 && j<=y+1) assert(!c.mine);
            if(!c.mine) {
                int adjacent=0;
                for(int yy=j-1;yy<=j+1;yy++) for(int xx=i-1;xx<=i+1;xx++)
                    if(xx>=0&&yy>=0&&xx<g.width&&yy<g.height)
                        adjacent+=g.cells[yy*g.width+xx].mine;
                assert(c.adjacent==adjacent);
            }
        }
        assert(mines==g.mines && opened==g.opened);
        mine_reset(&other,p,seed); mine_reveal(&other,x,y);
        assert(memcmp(g.cells,other.cells,sizeof(g.cells))==0);
        for(int j=0;j<g.height;j++) for(int i=0;i<g.width;i++)
            if(!g.cells[j*g.width+i].mine) mine_reveal(&g,i,j);
        assert(g.status==MINE_WON && g.opened==g.width*g.height-g.mines);
    }
    mine_reset(&g,0,123); mine_reveal(&g,4,4);
    for(int i=0;i<g.width*g.height;i++) if(g.cells[i].mine) {
        mine_reveal(&g,i%g.width,i/g.width); break;
    }
    assert(g.status==MINE_LOST);
    mine_reset(&g,0,1);
    mine_reveal(&g,-1,0); mine_flag(&g,g.width,0);
    assert(g.status==MINE_READY && g.flags==0);
    for(int i=0;i<g.mines+1;i++) mine_flag(&g,i%g.width,i/g.width);
    assert(g.flags==g.mines);
    puts("All mine rules tests passed.");
    return 0;
}
