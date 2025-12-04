// connections_level3_fixed.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gfx.h"

#define WIDTH 1000
#define HEIGHT 800

#define NUM_WORDS 16
#define WORDS_PER_GROUP 4

#define BOX_WIDTH 160
#define BOX_HEIGHT 60
#define COL_PADDING 15
#define ROW_PADDING 10

#define BUTTON_WIDTH 150
#define BUTTON_HEIGHT 50
#define BUTTON_Y 620

#define MAX_MISTAKES 4
#define STAT_Y 720
#define FEED_Y 740

// ------------------------------------------------------------------
// Puzzle data
// ------------------------------------------------------------------
static const char puzzle_words[3][NUM_WORDS][20] = {
    { "MONDAY","TUESDAY","WEDNESDAY","THURSDAY", "JANUARY","FEBRUARY","MARCH","APRIL",
      "NORTH","SOUTH","EAST","WEST", "SPRING","SUMMER","AUTUMN","WINTER" },

    { "CAR","BUS","TRAIN","PLANE", "ELECTRONICS","GRAND","PLAYER","UPRIGHT",
      "CONSIDER","COUNT","JUDGE","REGARD", "BROWN","DUKE","HOWARD","SMITH" },

    { "COAT","SCARF","SHOES","TIE", "CHEESE","YOGURT","MILKSHAKE","CHOCOLATE",
      "RIVER","SEA","LAKE","POND", "OYSTER","MUSSEL","CRAB","CLAM" }
};

static const int puzzle_answers[3][WORDS_PER_GROUP][WORDS_PER_GROUP] = {
    { {0,1,2,3}, {4,5,6,7}, {8,9,10,11}, {12,13,14,15} },
    { {0,1,2,3}, {4,5,6,7}, {8,9,10,11}, {12,13,14,15} },
    { {0,1,2,3}, {4,5,6,7}, {8,9,10,11}, {12,13,14,15} }
};

// ------------------------------------------------------------------
// Prototypes
// ------------------------------------------------------------------
void front_menu(void);
void help_screen(void);
void new_game(void);
void load_puzzle(int puzzle_num, char words[NUM_WORDS][20], int correct_group[WORDS_PER_GROUP][WORDS_PER_GROUP]);
void display_grid(char words[NUM_WORDS][20], int selected[NUM_WORDS], int solved[NUM_WORDS], int display_order[NUM_WORDS]);
int get_click(int *special, int solved[NUM_WORDS], int display_order[NUM_WORDS]);
void shuffle_unsolved(int display_order[NUM_WORDS], int solved[NUM_WORDS], int solved_count);
int check_words(int guess[WORDS_PER_GROUP], int correct_group[WORDS_PER_GROUP][WORDS_PER_GROUP]);

// Helper: draw text bold-ish
void draw_big_text_sel(const char *text, int x, int y, int sel) {
    gfx_text((char*)text, x, y, sel);
    gfx_text((char*)text, x+1, y, sel);
    gfx_text((char*)text, x-1, y, sel);
    gfx_text((char*)text, x, y+1, sel);
    gfx_text((char*)text, x, y-1, sel);
}

// Approx text width
int approx_text_width(const char *text, int sel) {
    return (int)strlen(text) * 8 * (sel>0?sel:1) * 1.8;
}

// Draw button
void draw_button(int x, int y, int w, int h, const char *text, int r, int g, int b) {
    gfx_color(r,g,b);
    gfx_fillrectangle(x,y,w,h);
    gfx_color(255,255,255);
    gfx_rectangle(x,y,w,h);
    gfx_color(80,0,40);
    int txtw = strlen(text)*8;
    gfx_text((char*)text, x + (w-txtw)/2, y + 14, 1);
}

// ------------------------------------------------------------------
// main
// ------------------------------------------------------------------
int main(void) {
    srand(123456);
    gfx_open(WIDTH, HEIGHT, "Connections Puzzle - Level 3");
    front_menu();
    return 0;
}

// ------------------------------------------------------------------
// FRONT MENU
// ------------------------------------------------------------------
void front_menu(void) {
    while (1) {
        gfx_clear();
        gfx_color(255,224,236);
        gfx_fillrectangle(0,0,WIDTH,HEIGHT);

        const char *title = "CONNECTION GAME";
        float sel_title = 1.5; //makin kecik, ke kanan
        float tx = (WIDTH - approx_text_width(title, sel_title)) /1.85;
        int ty = 120;
        gfx_color(0,0,0);
        draw_big_text_sel(title, tx, ty, sel_title);

        int btn_x = (WIDTH - BUTTON_WIDTH)/2;  //bigger number shidft to left
        int btn_y_new = 300;
        int btn_y_help = btn_y_new + 80;
        int btn_y_exit = btn_y_help + 80;

        draw_button(btn_x, btn_y_new, BUTTON_WIDTH, BUTTON_HEIGHT, " NEW GAME  ", 255,182,193);  //adjust spacing sendiri
        draw_button(btn_x, btn_y_help, BUTTON_WIDTH, BUTTON_HEIGHT, "HELP", 255,182,193);
        draw_button(btn_x, btn_y_exit, BUTTON_WIDTH, BUTTON_HEIGHT, "EXIT", 255,120,150);

        gfx_flush();
        gfx_wait();
        int x = gfx_xpos(), y = gfx_ypos();

        if (x >= btn_x && x <= btn_x + BUTTON_WIDTH) {
            if (y >= btn_y_new && y <= btn_y_new + BUTTON_HEIGHT) new_game();
            else if (y >= btn_y_help && y <= btn_y_help + BUTTON_HEIGHT) help_screen();
            else if (y >= btn_y_exit && y <= btn_y_exit + BUTTON_HEIGHT) exit(0);
        }
    }
}

// ------------------------------------------------------------------
// HELP SCREEN
// ------------------------------------------------------------------
void help_screen(void) {
    gfx_clear();
    gfx_color(255,224,236);
    gfx_fillrectangle(0,0,WIDTH,HEIGHT);
    char title[] = "HOW TO PLAY";
    int tx = (WIDTH - strlen(title)*8)/2;
    gfx_color(255,105,180);
    gfx_text(title, tx, 100, 0);
    gfx_text(title, tx, 100, 0);
    gfx_text(title, tx, 100, 0);
    gfx_color(80,0,40);
    gfx_text("1. 16 words in 4x4 grid.", 80, 160, 0);
    gfx_text("2. Identify 4 groups of 4 words.", 80, 190, 0);
    gfx_text("3. Click words to select/deselect.", 80, 220, 0);
    gfx_text("4. Correct groups move to top row.", 80, 250, 0);
    gfx_text("5. Shuffle rearranges unsolved words.", 80, 280, 0);
    gfx_text("6. You have 4 mistakes total.", 80, 310, 0);
    gfx_text("7. Each correct group = +5 points.", 80, 340, 0);
    char ret[] = "Click anywhere to return.";
    gfx_text(ret, (WIDTH - strlen(ret)*8)/2, 520, 0);
    gfx_flush();
    gfx_wait();
}

// ------------------------------------------------------------------
// load_puzzle
// ------------------------------------------------------------------
void load_puzzle(int puzzle_num, char words[NUM_WORDS][20], int correct_group[WORDS_PER_GROUP][WORDS_PER_GROUP]) {
    for (int i=0;i<NUM_WORDS;i++) strcpy(words[i], puzzle_words[puzzle_num][i]);
    for (int g=0; g<WORDS_PER_GROUP; g++)
        for (int j=0; j<WORDS_PER_GROUP; j++)
            correct_group[g][j] = puzzle_answers[puzzle_num][g][j];
}

// ------------------------------------------------------------------
// display_grid
// ------------------------------------------------------------------
void display_grid(char words[NUM_WORDS][20], int selected[NUM_WORDS], int solved[NUM_WORDS], int display_order[NUM_WORDS]) {
    gfx_clear();
    gfx_color(255,224,236);
    gfx_fillrectangle(0,0,WIDTH,HEIGHT);

    const char *title = "CONNECTION GAME";
    gfx_color(80,0,40);
    draw_big_text_sel(title, (WIDTH - approx_text_width(title,1))/1.8, 50, 10);
 
    
    int x_s = 150, y_s = 170;
    for (int slot=0; slot<NUM_WORDS; slot++) {
        int idx = display_order[slot];
        int r = slot / WORDS_PER_GROUP;
        int c = slot % WORDS_PER_GROUP;
        int x = x_s + c*(BOX_WIDTH + COL_PADDING);
        int y = y_s + r*(BOX_HEIGHT + ROW_PADDING);

        if (solved[idx]) gfx_color(255,192,203);
        else if (selected[idx]) gfx_color(255,153,204);
        else gfx_color(255,204,229);

        gfx_fillrectangle(x,y,BOX_WIDTH,BOX_HEIGHT);
        gfx_color(255,255,255);
        gfx_rectangle(x,y,BOX_WIDTH,BOX_HEIGHT);
        gfx_color(80,0,40);
        int txtw = strlen(words[idx])*8;
        gfx_text(words[idx], x + (BOX_WIDTH - txtw)/2, y + BOX_HEIGHT/2, 1);
    }

    int gap = 50;
    int total_width = 3*BUTTON_WIDTH + 2*gap;
    int start_x = (WIDTH - total_width)/2;
    const char *btn_labels[3] = {"SHUFFLE","DESELECT","SUBMIT"};
    for (int i=0;i<3;i++)
        draw_button(start_x + i*(BUTTON_WIDTH + gap), BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, btn_labels[i], 255,170,200);

    gfx_flush();
}

// ------------------------------------------------------------------
// shuffle_unsolved
// ------------------------------------------------------------------
void shuffle_unsolved(int display_order[NUM_WORDS], int solved[NUM_WORDS], int solved_count) {
    int start = solved_count*WORDS_PER_GROUP;
    int buffer[NUM_WORDS], bcount=0;
    for (int i=start;i<NUM_WORDS;i++)
        if (!solved[display_order[i]]) buffer[bcount++] = display_order[i];

    for (int i=bcount-1;i>0;i--) {
        int j = rand()%(i+1);
        int t = buffer[i]; buffer[i]=buffer[j]; buffer[j]=t;
    }
    int bi=0;
    for (int i=start;i<NUM_WORDS;i++)
        if (!solved[display_order[i]]) display_order[i]=buffer[bi++];
}

// ------------------------------------------------------------------
// check_words
// ------------------------------------------------------------------
int check_words(int guess[WORDS_PER_GROUP], int correct_group[WORDS_PER_GROUP][WORDS_PER_GROUP]) {
    for (int g=0; g<WORDS_PER_GROUP; g++) {
        int match=0;
        for (int i=0;i<WORDS_PER_GROUP;i++)
            for (int j=0;j<WORDS_PER_GROUP;j++)
                if (guess[i]==correct_group[g][j]) match++;
        if (match==WORDS_PER_GROUP) return g;
    }
    return -1;
}

// ------------------------------------------------------------------
// get_click
// ------------------------------------------------------------------
int get_click(int *special, int solved[NUM_WORDS], int display_order[NUM_WORDS]) {
    *special = 0;
    gfx_wait();
    int x = gfx_xpos(), y = gfx_ypos();

    // Buttons
    int gap=50;
    int total_width = 3*BUTTON_WIDTH + 2*gap;
    int start_x = (WIDTH - total_width)/2;
    int bx0=start_x, bx1=start_x+(BUTTON_WIDTH+gap), bx2=start_x+2*(BUTTON_WIDTH+gap);

    if (y>=BUTTON_Y && y<=BUTTON_Y+BUTTON_HEIGHT) {
        if (x>=bx0 && x<=bx0+BUTTON_WIDTH){ *special=1; return -1; }
        if (x>=bx1 && x<=bx1+BUTTON_WIDTH){ *special=1; return -2; }
        if (x>=bx2 && x<=bx2+BUTTON_WIDTH){ *special=1; return -3; }
    }

    // Grid
    int x_s=150, y_s=150;
    for (int slot=0;slot<NUM_WORDS;slot++){
        int idx=display_order[slot];
        int r=slot/WORDS_PER_GROUP, c=slot%WORDS_PER_GROUP;
        int bx = x_s + c*(BOX_WIDTH+COL_PADDING);
        int by = y_s + r*(BOX_HEIGHT+ROW_PADDING);
        if (x>=bx && x<=bx+BOX_WIDTH && y>=by && y<=by+BOX_HEIGHT && !solved[idx])
            return slot+1;
    }

    return 0;
}

// ------------------------------------------------------------------
// new_game
// ------------------------------------------------------------------
void new_game(void) {
    char words[NUM_WORDS][20];
    int correct_group[WORDS_PER_GROUP][WORDS_PER_GROUP];
    int solved[NUM_WORDS]={0}, selected[NUM_WORDS]={0}, display_order[NUM_WORDS];
    int guess[WORDS_PER_GROUP], guess_count=0, total_found=0, score=0, mistakes=MAX_MISTAKES;
    char feedback[128]="";
    int solved_groups[WORDS_PER_GROUP], solved_count=0;

    load_puzzle(rand()%3, words, correct_group);
    for (int i=0;i<NUM_WORDS;i++) display_order[i]=i;

    for (int i=NUM_WORDS-1;i>0;i--){
        int j=rand()%(i+1);
        int t=display_order[i]; display_order[i]=display_order[j]; display_order[j]=t;
    }

    while(total_found<WORDS_PER_GROUP && mistakes>0){
        if (solved_count>0){
            int new_order[NUM_WORDS], pos=0;
            for(int s=0;s<solved_count;s++)
                for(int k=0;k<WORDS_PER_GROUP;k++)
                    new_order[pos++]=correct_group[solved_groups[s]][k];
            for(int i=0;i<NUM_WORDS;i++){
                int w=display_order[i];
                if(!solved[w]) new_order[pos++]=w;
            }
            memcpy(display_order,new_order,sizeof(new_order));
        }

        display_grid(words, selected, solved, display_order);

        char buf[128];
        sprintf(buf,"Score: %d    Mistakes used: %d/%d",score,MAX_MISTAKES-mistakes,MAX_MISTAKES);
        gfx_color(80,0,40); gfx_text(buf, 40, STAT_Y,0);
        sprintf(buf,"Select %d words",WORDS_PER_GROUP-guess_count);
        gfx_text(buf,40,FEED_Y,0);
        gfx_color(0,0,0); gfx_text(feedback,40,FEED_Y+24,0);
        gfx_flush();

        int special=0;
        int click=get_click(&special, solved, display_order);

        if(click!=0){
            if(special==1){
                if(click==-1){ shuffle_unsolved(display_order,solved,solved_count); strcpy(feedback,"Board shuffled!"); for(int i=0;i<NUM_WORDS;i++) selected[i]=0; guess_count=0; }
                else if(click==-2){ for(int i=0;i<NUM_WORDS;i++) selected[i]=0; guess_count=0; strcpy(feedback,"Selection cleared!"); }
                else if(click==-3){
                    if(guess_count==WORDS_PER_GROUP){
                        int gi=0;
                        for(int w=0;w<NUM_WORDS && gi<WORDS_PER_GROUP;w++)
                            if(selected[w]) guess[gi++]=w;
                        int gnum=check_words(guess,correct_group);
                        if(gnum>=0){
                            score+=5; total_found++;
                            strcpy(feedback,"Group correct! +5 points!");
                            for(int k=0;k<WORDS_PER_GROUP;k++) solved[correct_group[gnum][k]]=1;
                            int already=0;
                            for(int s=0;s<solved_count;s++) if(solved_groups[s]==gnum) already=1;
                            if(!already && solved_count<WORDS_PER_GROUP) solved_groups[solved_count++]=gnum;
                        }else{ mistakes--; strcpy(feedback,"Incorrect group!"); }
                        for(int i=0;i<NUM_WORDS;i++) selected[i]=0; guess_count=0;
                    }else strcpy(feedback,"Select 4 words before submitting!");
                }
            }else{
                if(click>=1 && click<=NUM_WORDS){
                    int word_idx=display_order[click-1];
                    if(!solved[word_idx]){
                        if(selected[word_idx]){ selected[word_idx]=0; if(guess_count>0) guess_count--; }
                        else if(guess_count<WORDS_PER_GROUP){ selected[word_idx]=1; guess_count++; }
                    }
                }
            }
        }
    }

    // End screen
    gfx_clear(); gfx_color(255,224,236); gfx_fillrectangle(0,0,WIDTH,HEIGHT);
    gfx_color(80,0,40);
    const char *msg=(total_found==WORDS_PER_GROUP)?"CONGRATULATIONS! YOU SOLVED ALL GROUPS!":"GAME OVER!";
    int scale=(total_found==WORDS_PER_GROUP)?1:0;  //less nisbah shift to right
    draw_big_text_sel(msg,(WIDTH-approx_text_width(msg,scale))/40,HEIGHT/2-20,scale); ///the y axis gap  (bigger number, shit to right) ,Height
    char sb[80]; sprintf(sb,"FINAL SCORE: %d",score);
    draw_big_text_sel(sb,(WIDTH-approx_text_width(sb,4))/5,HEIGHT/2+30,2);
    gfx_flush(); gfx_wait();  //no plus2 ke atas
}   //sb(lower))/higher

