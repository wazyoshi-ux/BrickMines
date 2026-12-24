#define SDL_MAIN_HANDLED
#include <SDL.h>
#define BRICK_MENU_UNIT 2
#include "brick_menu.h"
#include "mines.h"
#include "records.h"
#include "font.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef enum { MENU_SIZE, MENU_BOARD, MENU_PAUSE, MENU_RESULT, MENU_HELP } Screen;
static Screen screen=MENU_SIZE, help_from=MENU_SIZE;
static SDL_Renderer *r;
static MineGame game;
static MineRecords records;
static Uint32 started_at, finished_ms;
static const char *save_path;
static int preset=2, selected=2, help_selected, cursor_x, cursor_y, running=1;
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
/* Unified menu frame. full=1 is the size picker: no game behind it, so it
   fills the screen instead of dimming a board and drawing a small panel.
   Both variants share the same footer rule, and neither draws a top line. */
static void menu_frame(const char *heading,const char *sub,int count,int sel,int full) {
    if(!full) {
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r,10,20,26,190); rect(0,0,640,480);
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
        panel(BM_PANEL_X,BM_PANEL_Y,BM_PANEL_W,BM_PANEL_H);
    }
    color(236,204,130);
    text(full?BM_FULL_TITLE_X:BM_TITLE_X,full?BM_FULL_TITLE_Y:BM_TITLE_Y,
         full?BM_FULL_TITLE_SCALE:BM_TITLE_SCALE,heading);
    color(143,171,174);
    text(full?BM_FULL_SUB_X:BM_SUB_X,full?BM_FULL_SUB_Y:BM_SUB_Y,
         full?BM_FULL_SUB_SCALE:BM_SUB_SCALE,sub);
    for(int i=0;i<count;i++) {
        if(i!=sel) continue;
        int y=full?BM_FULL_ROW_Y(i):BM_ROW_Y(i);
        int h=full?BM_FULL_ROW_H:BM_ROW_H;
        int x=full?BM_FULL_ROW_X:BM_ROW_X;
        int w=full?BM_FULL_ROW_W:BM_ROW_W;
        int bar=full?BM_FULL_BAR_W:BM_ROW_BAR_W;
        int dotx=full?BM_FULL_DOT_X:BM_ROW_DOT_X;
        int dotw=full?BM_FULL_DOT_W:BM_ROW_DOT_W;
        color(48,73,73); rect(x,y,w,h);
        color(240,191,101); rect(x,y,bar,h);
        rect(dotx,y+(h-dotw)/2,dotw,dotw);
    }
    color(49,76,85); rect(full?BM_FULL_LINE_X:BM_LINE_X,full?BM_FULL_LINE_Y:BM_LINE_Y,
                          full?BM_FULL_LINE_W:BM_LINE_W,full?BM_FULL_LINE_H:BM_LINE_H);
    color(151,180,179); text(full?BM_FULL_HINT_X:BM_HINT_X,
                             full?BM_FULL_HINT_Y:BM_HINT_Y,
                             full?BM_FULL_HINT_SCALE:BM_HINT_SCALE,BM_HINT);
}
static int menu_count(void) {
    if(screen==MENU_SIZE) return MINE_PRESET_COUNT+1;
    if(screen==MENU_HELP) return 5;
    if(screen==MENU_PAUSE) return 5;
    if(screen==MENU_RESULT) return 4;
    return 0;
}
static void draw_sizes(void) {
    menu_frame("BRICK MINES","SELECT MAP SIZE",menu_count(),selected,1);
    for(int i=0;i<MINE_PRESET_COUNT;i++) {
        int y=BM_FULL_ROW_Y(i),dy=BM_FULL_ROW_TEXT_DY,ndy=BM_FULL_NOTE_DY;
        char dims[32],bombs[32],best[32];
        color(i==selected?249:196,i==selected?215:220,i==selected?145:210);
        text(BM_FULL_COL_NAME,y+dy,BM_FULL_ROW_SCALE,mine_presets[i].name);
        snprintf(dims,sizeof(dims),"%d X %d",mine_presets[i].width,mine_presets[i].height);
        color(149,176,176); text(BM_FULL_COL_DIMS,y+dy,BM_FULL_ROW_SCALE,dims);
        snprintf(bombs,sizeof(bombs),"%d M",mine_presets[i].mines);
        text(BM_FULL_COL_MINES,y+dy,BM_FULL_ROW_SCALE,bombs);
        if(records.best_ms[i]) format_duration(best,sizeof(best),records.best_ms[i]);
        else strcpy(best,"--:--.-");
        text(BM_FULL_COL_BEST_LABEL,y+ndy,BM_FULL_NOTE_SCALE,"BEST");
        text(BM_FULL_COL_BEST_VALUE,y+ndy,BM_FULL_NOTE_SCALE,best);
    }
    int y=BM_FULL_ROW_Y(MINE_PRESET_COUNT);
    color(MINE_PRESET_COUNT==selected?249:196,MINE_PRESET_COUNT==selected?215:220,
          MINE_PRESET_COUNT==selected?145:210);
    text(BM_FULL_COL_NAME,y+BM_FULL_ROW_TEXT_DY,BM_FULL_ROW_SCALE,BM_LABEL_EXIT);
}
static void draw_menu(void) {
    const char *items[BM_ROW_MAX],*heading,*sub;
    int count=menu_count();
    if(screen==MENU_HELP) {
        const char *help[]={"D PAD MOVES THE CURSOR","A OPENS A CELL","B PLACES A FLAG",
                            "CLEAR ALL SAFE CELLS","B TO RETURN"};
        menu_frame("HOW TO PLAY","FIELD GUIDE",count,-1,0);
        color(196,220,210);
        for(int i=0;i<count;i++)
            text(BM_ROW_TEXT_X,BM_ROW_Y(i)+BM_ROW_TEXT_DY,BM_ROW_SCALE,help[i]);
        return;
    }
    if(screen==MENU_PAUSE) {
        heading="PAUSED"; sub="GAME MENU";
        items[0]=BM_LABEL_RESUME; items[1]=BM_LABEL_RESTART; items[2]="MAP SIZE";
        items[3]="HOW TO PLAY"; items[4]=BM_LABEL_EXIT;
    } else {
        heading=game.status==MINE_WON?"CLEAR":"BOOM"; sub="ROUND ENDED";
        items[0]=BM_LABEL_RETRY; items[1]="MAP SIZE";
        items[2]="HOW TO PLAY"; items[3]=BM_LABEL_EXIT;
    }
    menu_frame(heading,sub,count,selected,0);
    for(int i=0;i<count;i++) {
        color(i==selected?249:196,i==selected?215:220,i==selected?145:210);
        text(BM_ROW_TEXT_X,BM_ROW_Y(i)+BM_ROW_TEXT_DY,BM_ROW_SCALE,items[i]);
    }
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
}
static void draw(void) {
    background();
    if(screen==MENU_SIZE) draw_sizes();
    else {
        draw_board();
        if(screen!=MENU_BOARD) draw_menu();
    }
    SDL_RenderPresent(r);
}
static void title(void) { screen=MENU_SIZE; selected=preset; }
static void open_help(void) {
    help_from=screen; help_selected=selected; screen=MENU_HELP; selected=0;
}
static void new_board(void) {
    if(screen==MENU_SIZE) preset=selected;
    uint64_t counter=SDL_GetPerformanceCounter();
    uint32_t seed=(uint32_t)counter ^ (uint32_t)(counter>>32) ^ (uint32_t)time(NULL) ^ (++round_id*0x9e3779b9u);
    mine_reset(&game,preset,seed);
    started_at=finished_ms=0;
    cursor_x=game.width/2; cursor_y=game.height/2;
    screen=MENU_BOARD; selected=0;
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
        screen=MENU_RESULT; selected=0;
    }
}
static void back(void);
/* Unified menu logic: main action first, EXIT always the last row. */
static void confirm(void) {
    if(screen==MENU_HELP) { back(); return; }
    if(screen==MENU_BOARD) { reveal_at(cursor_x,cursor_y); return; }
    if(screen==MENU_SIZE) {
        if(selected==BM_EXIT_INDEX(menu_count())) { running=0; return; }
        new_board(); return;
    }
    if(selected==BM_EXIT_INDEX(menu_count())) { running=0; return; }
    if(screen==MENU_PAUSE) {
        if(selected==0) screen=MENU_BOARD;
        else if(selected==1) new_board();
        else if(selected==2) title();
        else if(selected==3) open_help();
    } else if(screen==MENU_RESULT) {
        if(selected==0) new_board();
        else if(selected==1) title();
        else if(selected==2) open_help();
    }
}
static void back(void) {
    if(screen==MENU_HELP) { screen=help_from; selected=help_selected; return; }
    if(screen==MENU_BOARD) { screen=MENU_PAUSE; selected=0; return; }
    if(screen==MENU_PAUSE) { screen=MENU_BOARD; return; }
    if(screen==MENU_RESULT) { title(); return; }
    running=0; /* MENU_SIZE: B leaves the game */
}
static void flag(void) {
    if(screen==MENU_BOARD) mine_flag(&game,cursor_x,cursor_y);
    else back();
}
static void menu_move(int d) {
    int n=menu_count();
    if(n<=0 || screen==MENU_HELP) return;
    selected=(selected+n+d)%n;
    if(screen==MENU_SIZE && selected<MINE_PRESET_COUNT) preset=selected;
}
static void move(int dx,int dy) {
    if(screen==MENU_BOARD) {
        int x=cursor_x+dx,y=cursor_y+dy;
        if(x>=0&&x<game.width) cursor_x=x;
        if(y>=0&&y<game.height) cursor_y=y;
    } else if(dy) menu_move(dy); /* unified: up/down moves the menu cursor */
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
                    case SDLK_ESCAPE: case SDLK_TAB: case SDLK_p: back(); break;
                    case SDLK_q: running=0; break;
                    default: break;
                }
            }
            if(e.type==SDL_JOYDEVICEADDED && !joy) open_joy(e.jdevice.which);
            if(e.type==SDL_JOYDEVICEREMOVED && joy && e.jdevice.which==SDL_JoystickInstanceID(joy)) {
                SDL_JoystickClose(joy); joy=NULL;
            }
            if(e.type==SDL_JOYBUTTONDOWN && joy && e.jbutton.which==SDL_JoystickInstanceID(joy)) {
                /* Unified mapping: A / START confirm, B / SELECT / MENU back.
                   B flags a cell during play; START opens the pause menu. */
                if(e.jbutton.button==BM_BTN_START && screen==MENU_BOARD) { screen=MENU_PAUSE; selected=0; }
                else if(e.jbutton.button==BM_BTN_A || e.jbutton.button==BM_BTN_START) confirm();
                else if(e.jbutton.button==BM_BTN_B && screen==MENU_BOARD) mine_flag(&game,cursor_x,cursor_y);
                else if(e.jbutton.button==BM_BTN_B || e.jbutton.button==BM_BTN_SELECT ||
                        e.jbutton.button==BM_BTN_MENU) back();
            }
        }
        const Uint8 *keys=SDL_GetKeyboardState(NULL);
        int dx=(keys[SDL_SCANCODE_RIGHT]||keys[SDL_SCANCODE_D])-(keys[SDL_SCANCODE_LEFT]||keys[SDL_SCANCODE_A]);
        int dy=(keys[SDL_SCANCODE_DOWN]||keys[SDL_SCANCODE_S])-(keys[SDL_SCANCODE_UP]||keys[SDL_SCANCODE_W]);
        if(joy && !dx && !dy) {
            int ax=SDL_JoystickNumAxes(joy)>0?SDL_JoystickGetAxis(joy,0):0;
            int ay=SDL_JoystickNumAxes(joy)>1?SDL_JoystickGetAxis(joy,1):0;
            dx=(ax>BM_AXIS_THRESHOLD)-(ax< -BM_AXIS_THRESHOLD);
            dy=(ay>BM_AXIS_THRESHOLD)-(ay< -BM_AXIS_THRESHOLD);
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
        if(smoke) {
            if(frames==0) { confirm(); if(screen!=MENU_BOARD) return 2; }
            if(frames==1) confirm();
        }
        draw();
        if(smoke && ++frames>=5) running=0;
        SDL_Delay(8);
    }
    if(joy) SDL_JoystickClose(joy);
    SDL_DestroyRenderer(r); SDL_DestroyWindow(win); SDL_Quit(); return 0;
}
