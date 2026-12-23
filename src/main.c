#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "mines.h"
#include "records.h"
#include "font.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static SDL_Renderer *r;
static MineGame game;
static MineRecords records;
static Uint32 started_at, finished_ms;
static const char *save_path;
static int preset=2, choosing=1, cursor_x, cursor_y, running=1;
static uint32_t round_id;
static SDL_Joystick *joy;
static void color(int red,int green,int blue) { SDL_SetRenderDrawColor(r,red,green,blue,255); }
static void rect(int x,int y,int w,int h) {
    if(w<=0 || h<=0) return;
    SDL_Rect q={x,y,w,h}; SDL_RenderFillRect(r,&q);
}
static int text_width(const char *s,int scale) { return (int)strlen(s)*6*scale-scale; }
static void text(int x,int y,int scale,const char *s) {
    for(;*s;++s,x+=6*scale) {
        int n=-1;
        if(*s>='0'&&*s<='9') n=*s-'0';
        if(*s>='A'&&*s<='Z') n=10+*s-'A';
        if(*s=='-') { rect(x,y+3*scale,5*scale,scale); continue; }
        if(*s=='+') { rect(x,y+3*scale,5*scale,scale); rect(x+2*scale,y+scale,scale,5*scale); continue; }
        if(*s==':') { rect(x+2*scale,y+2*scale,scale,scale); rect(x+2*scale,y+5*scale,scale,scale); continue; }
        if(*s=='.') { rect(x+2*scale,y+6*scale,scale,scale); continue; }
        if(n<0) continue;
        for(int j=0;j<7;j++) for(int i=0;i<5;i++)
            if(glyphs[n][j]&(1<<(4-i))) rect(x+i*scale,y+j*scale,scale,scale);
    }
}
static void centered(int center,int y,int scale,const char *s) {
    text(center-text_width(s,scale)/2,y,scale,s);
}
static void panel(int x,int y,int w,int h) {
    color(49,76,85); rect(x,y,w,h);
    color(24,40,49); rect(x+2,y+2,w-4,h-4);
    color(72,101,108); rect(x+4,y+4,w-8,1);
}
/* Draw a 16 by 16 pixel symbol at any tile size. */
static void pixel(int x,int y,int size,int px,int py,int w,int h) {
    int a=px*size/16,b=py*size/16;
    rect(x+a,y+b,(px+w)*size/16-a,(py+h)*size/16-b);
}
static void mine_icon(int x,int y,int size,int exploded) {
    color(81,102,107);
    pixel(x,y,size,2,7,12,2); pixel(x,y,size,7,2,2,12);
    for(int i=0;i<4;i++) {
        pixel(x,y,size,3+i,3+i,2,2); pixel(x,y,size,10+i,3+i,2,2);
        pixel(x,y,size,3+i,11-i,2,2); pixel(x,y,size,10+i,11-i,2,2);
    }
    for(int py=3;py<=12;py++) for(int px=3;px<=12;px++) {
        int dx=px*2-15,dy=py*2-15;
        if(dx*dx+dy*dy<=100) {
            if(exploded) color(199,63,57); else color(27,40,49);
            pixel(x,y,size,px,py,1,1);
        }
    }
    color(155,184,180); pixel(x,y,size,5,5,3,2);
    color(83,112,116); pixel(x,y,size,5,7,1,2);
}
static void flag_icon(int x,int y,int size) {
    color(32,48,55); pixel(x,y,size,4,12,9,2); pixel(x,y,size,7,3,2,10);
    color(218,73,65);
    for(int row=0;row<5;row++) pixel(x,y,size,8,3+row,6-row,1);
    color(255,149,105); pixel(x,y,size,8,3,3,1);
}
static void background(void) {
    color(15,26,33); SDL_RenderClear(r);
    color(20,33,41);
    for(int y=36;y<456;y+=24) for(int x=0;x<640;x+=24) {
        rect(x,y,2,2);
        if((x/24+y/24)%5==0) { rect(x+9,y+10,3,1); rect(x+10,y+9,1,3); }
    }
}
static void draw_sizes(void) {
    mine_icon(308,3,24,0);
    color(236,204,130); centered(320,30,4,"BRICK MINES");
    color(143,171,174); centered(320,66,2,"SELECT MAP SIZE");
    for(int i=0;i<MINE_PRESET_COUNT;i++) {
        int y=96+i*49;
        if(i==preset) {
            color(240,191,101); rect(60,y,520,44);
            color(48,73,73); rect(63,y+3,514,38);
        } else panel(60,y,520,44);
        mine_icon(75,y+8,28,0);
        color(i==preset?249:196,i==preset?215:220,i==preset?145:210);
        text(120,y+15,2,mine_presets[i].name);
        char dims[32]; snprintf(dims,sizeof(dims),"%d X %d",mine_presets[i].width,mine_presets[i].height);
        color(149,176,176); text(220,y+15,2,dims);
        char bombs[32]; snprintf(bombs,sizeof(bombs),"%d M",mine_presets[i].mines);
        color(149,176,176); text(332,y+15,2,bombs);
        char best[32];
        if(records.best_ms[i]) format_duration(best,sizeof(best),records.best_ms[i]);
        else strcpy(best,"--:--.-");
        color(149,176,176); text(415,y+15,1,"BEST");
        text(451,y+15,2,best);
    }
    color(49,76,85); rect(60,438,520,2);
    color(151,180,179); centered(320,458,2,"A SELECT   B EXIT");
}
static void tile(int x,int y,int width,int height,const MineCell *cell,int cursor) {
    int size=width<height?width:height;
    int icon_x=x+(width-size)/2, icon_y=y+(height-size)/2;
    int show_mine=cell->mine && (cell->open || game.status==MINE_LOST || game.status==MINE_WON);
    int wrong_flag=cell->flag && !cell->mine && game.status==MINE_LOST;
    if(cell->open || (show_mine && !cell->flag)) {
        color(79,105,109); rect(x,y,width,height);
        if(cell->mine && cell->open) color(216,100,79);
        else color(164,187,179);
        rect(x+1,y+1,width-2,height-2);
        color(188,205,193); rect(x+2,y+2,width-4,1);
    } else {
        color(24,41,49); rect(x,y,width,height);
        color(66,91,101); rect(x+1,y+1,width-2,height-2);
        color(102,132,138); rect(x+2,y+2,width-4,3); rect(x+2,y+2,3,height-4);
        color(38,61,71); rect(x+3,y+height-5,width-5,3); rect(x+width-5,y+3,3,height-5);
        color(76,103,110); rect(x+6,y+6,width-12,height-12);
    }
    if(show_mine && !cell->flag) mine_icon(icon_x+2,icon_y+2,size-4,cell->open);
    else if(cell->flag) flag_icon(icon_x+2,icon_y+2,size-4);
    else if(cell->open && cell->adjacent) {
        static const int colors[9][3]={{0,0,0},{37,80,166},{32,115,76},{171,57,51},
            {91,61,143},{133,54,46},{25,111,117},{39,48,57},{85,96,100}};
        int n=cell->adjacent, scale=size/10;
        color(colors[n][0],colors[n][1],colors[n][2]);
        char s[2]={(char)('0'+n),0};
        centered(x+width/2,y+(height-7*scale)/2,scale,s);
    }
    if(wrong_flag) {
        color(245,83,65);
        for(int i=0;i<10;i++) {
            pixel(icon_x,icon_y,size,3+i,3+i,2,2); pixel(icon_x,icon_y,size,12-i,3+i,2,2);
        }
    }
    if(cursor) {
        color(255,202,100);
        rect(x,y,width,2); rect(x,y+height-2,width,2);
        rect(x,y,2,height); rect(x+width-2,y,2,height);
    }
}
static Uint32 current_ms(void) {
    return game.status==MINE_PLAYING ? (Uint32)(SDL_GetTicks()-started_at) : finished_ms;
}
static void draw_board(void) {
    color(24,40,49); rect(0,0,640,40);
    color(58,83,91); rect(0,38,640,2); rect(210,5,1,30); rect(424,5,1,30);
    char current[32],best[32],remaining[32];
    format_duration(current,sizeof(current),current_ms());
    if(records.best_ms[preset]) format_duration(best,sizeof(best),records.best_ms[preset]);
    else strcpy(best,"--:--.-");
    snprintf(remaining,sizeof(remaining),"%d",game.mines-game.flags);
    color(149,176,176); text(12,4,1,"TIME"); text(224,4,1,"BEST"); text(438,4,1,"MINES");
    color(249,204,120); text(12,17,2,current);
    color(160,209,176); text(224,17,2,best);
    color(249,204,120); text(438,17,2,remaining);
    for(int y=0;y<game.height;y++) for(int x=0;x<game.width;x++) {
        int left=x*640/game.width, right=(x+1)*640/game.width;
        int top=40+y*440/game.height, bottom=40+(y+1)*440/game.height;
        tile(left,top,right-left,bottom-top,&game.cells[y*game.width+x],x==cursor_x&&y==cursor_y);
    }
    if(game.status==MINE_WON || game.status==MINE_LOST) {
        panel(140,195,360,90);
        if(game.status==MINE_WON) {
            color(135,218,155); centered(320,207,3,"CLEAR");
        } else {
            color(255,151,107); centered(320,207,3,"BOOM");
        }
        color(148,173,173); centered(320,250,2,"A NEW   MENU SIZE");
    }
}
static void draw(void) {
    background();
    if(choosing) draw_sizes(); else draw_board();
    SDL_RenderPresent(r);
}
static void new_board(void) {
    uint64_t counter=SDL_GetPerformanceCounter();
    uint32_t seed=(uint32_t)counter ^ (uint32_t)(counter>>32) ^ (uint32_t)time(NULL) ^ (++round_id*0x9e3779b9u);
    mine_reset(&game,preset,seed);
    started_at=finished_ms=0;
    cursor_x=game.width/2; cursor_y=game.height/2; choosing=0;
}
static void reveal_at(int x,int y) {
    MineStatus before=game.status;
    Uint32 now=SDL_GetTicks();
    mine_reveal(&game,x,y);
    if(before==MINE_READY && game.status!=MINE_READY) started_at=now;
    if((before==MINE_READY || before==MINE_PLAYING) &&
       (game.status==MINE_WON || game.status==MINE_LOST)) {
        finished_ms=(Uint32)(SDL_GetTicks()-started_at);
        if(game.status==MINE_WON && records_improve(&records,preset,finished_ms)) {
            if(!records_save(&records,save_path)) fprintf(stderr,"Could not save mine records: %s\n",save_path);
        }
    }
}
static void confirm(void) {
    if(choosing || game.status==MINE_WON || game.status==MINE_LOST) new_board();
    else reveal_at(cursor_x,cursor_y);
}
static void back(void) {
    if(choosing) running=0;
    else choosing=1;
}
static void flag(void) {
    if(choosing) running=0;
    else mine_flag(&game,cursor_x,cursor_y);
}
static void move(int dx,int dy) {
    if(choosing) {
        int delta=dy?dy:dx;
        if(delta) preset=(preset+delta+MINE_PRESET_COUNT)%MINE_PRESET_COUNT;
    } else {
        int x=cursor_x+dx,y=cursor_y+dy;
        if(x>=0&&x<game.width) cursor_x=x;
        if(y>=0&&y<game.height) cursor_y=y;
    }
}
static void open_joy(int index) { if(!joy) joy=SDL_JoystickOpen(index); }
int main(int argc,char **argv) {
    int smoke=argc>1 && strcmp(argv[1],"--smoke-test")==0;
    SDL_SetMainReady();
    save_path=getenv("MINES_SAVE_PATH");
    if(!save_path || !*save_path) save_path="brick-mines-records.txt";
    records_load(&records,save_path);
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_TIMER)<0) {
        fprintf(stderr,"SDL: %s\n",SDL_GetError()); return 1;
    }
    Uint32 flags=SDL_WINDOW_ALLOW_HIGHDPI;
    if(getenv("MINES_FULLSCREEN")) flags|=SDL_WINDOW_FULLSCREEN_DESKTOP;
    SDL_Window *win=SDL_CreateWindow("Brick Mines",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,960,720,flags);
    if(!win) { fprintf(stderr,"Window: %s\n",SDL_GetError()); SDL_Quit(); return 1; }
    r=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!r) r=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
    if(!r) { fprintf(stderr,"Renderer: %s\n",SDL_GetError()); SDL_DestroyWindow(win); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(r,640,480);
    SDL_JoystickEventState(SDL_ENABLE);
    if(SDL_NumJoysticks()>0) open_joy(0);
    int old_dx=0,old_dy=0,frames=0;
    Uint32 repeat_at=0;
    while(running) {
        SDL_Event e;
        while(SDL_PollEvent(&e)) {
            if(e.type==SDL_QUIT) running=0;
            if(e.type==SDL_KEYDOWN && !e.key.repeat) {
                switch(e.key.keysym.sym) {
                    case SDLK_RETURN: case SDLK_SPACE: confirm(); break;
                    case SDLK_f: case SDLK_x: flag(); break;
                    case SDLK_ESCAPE: case SDLK_TAB: back(); break;
                    case SDLK_q: running=0; break;
                    default: break;
                }
            }
            if(e.type==SDL_JOYDEVICEADDED && !joy) open_joy(e.jdevice.which);
            if(e.type==SDL_JOYDEVICEREMOVED && joy && e.jdevice.which==SDL_JoystickInstanceID(joy)) {
                SDL_JoystickClose(joy); joy=NULL;
            }
            if(e.type==SDL_JOYBUTTONDOWN && joy && e.jbutton.which==SDL_JoystickInstanceID(joy)) {
                if(e.jbutton.button==1 || e.jbutton.button==7) confirm();
                else if(e.jbutton.button==0) flag();
                else if(e.jbutton.button==6 || e.jbutton.button==8) back();
            }
        }
        const Uint8 *keys=SDL_GetKeyboardState(NULL);
        int dx=(keys[SDL_SCANCODE_RIGHT]||keys[SDL_SCANCODE_D])-(keys[SDL_SCANCODE_LEFT]||keys[SDL_SCANCODE_A]);
        int dy=(keys[SDL_SCANCODE_DOWN]||keys[SDL_SCANCODE_S])-(keys[SDL_SCANCODE_UP]||keys[SDL_SCANCODE_W]);
        if(joy && !dx && !dy) {
            int ax=SDL_JoystickNumAxes(joy)>0?SDL_JoystickGetAxis(joy,0):0;
            int ay=SDL_JoystickNumAxes(joy)>1?SDL_JoystickGetAxis(joy,1):0;
            dx=(ax>18000)-(ax< -18000); dy=(ay>18000)-(ay< -18000);
            if(SDL_JoystickNumHats(joy)>0) {
                Uint8 hat=SDL_JoystickGetHat(joy,0);
                dx+=(hat&SDL_HAT_RIGHT?1:0)-(hat&SDL_HAT_LEFT?1:0);
                dy+=(hat&SDL_HAT_DOWN?1:0)-(hat&SDL_HAT_UP?1:0);
            }
        }
        dx=(dx>0)-(dx<0); dy=(dy>0)-(dy<0);
        /* One axis per step keeps diagonal input predictable. */
        if(dx && dy) dx=0;
        Uint32 now=SDL_GetTicks();
        if(dx!=old_dx || dy!=old_dy) {
            if(dx||dy) move(dx,dy);
            old_dx=dx; old_dy=dy; repeat_at=now+250;
        } else if((dx||dy) && (Sint32)(now-repeat_at)>=0) {
            move(dx,dy); repeat_at=now+85;
        }
        if(smoke && frames==0) confirm();
        if(smoke && frames==1) reveal_at(cursor_x,cursor_y);
        draw();
        if(smoke && ++frames>=5) running=0;
        SDL_Delay(8);
    }
    if(joy) SDL_JoystickClose(joy);
    SDL_DestroyRenderer(r); SDL_DestroyWindow(win); SDL_Quit(); return 0;
}
