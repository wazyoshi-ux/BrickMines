#include "records.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

void records_load(MineRecords *records, const char *path) {
    memset(records,0,sizeof(*records));
    FILE *f=fopen(path,"r");
    if(!f) return;
    for(int i=0;i<MINE_PRESET_COUNT;i++) {
        uint32_t ms;
        if(fscanf(f,"%" SCNu32,&ms)!=1) break;
        records->best_ms[i]=ms;
    }
    fclose(f);
}
int records_improve(MineRecords *records, int preset, uint32_t elapsed_ms) {
    if(preset<0 || preset>=MINE_PRESET_COUNT) return 0;
    if(!elapsed_ms) elapsed_ms=1;
    if(records->best_ms[preset] && records->best_ms[preset]<=elapsed_ms) return 0;
    records->best_ms[preset]=elapsed_ms;
    return 1;
}
int records_save(const MineRecords *records, const char *path) {
    char tmp[1024];
    int n=snprintf(tmp,sizeof(tmp),"%s.tmp",path);
    if(n<0 || (size_t)n>=sizeof(tmp)) return 0;
    FILE *f=fopen(tmp,"w");
    if(!f) return 0;
    int ok=1;
    for(int i=0;i<MINE_PRESET_COUNT;i++)
        if(fprintf(f,"%" PRIu32 "\n",records->best_ms[i])<0) ok=0;
    if(fclose(f)!=0) ok=0;
    if(ok && rename(tmp,path)==0) return 1;
    remove(tmp);
    return 0;
}
void format_duration(char *out, unsigned capacity, uint32_t ms) {
    uint32_t tenths=ms/100;
    snprintf(out,capacity,"%02" PRIu32 ":%02" PRIu32 ".%" PRIu32,
        tenths/600,(tenths/10)%60,tenths%10);
}
