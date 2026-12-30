/* SPDX-License-Identifier: MPL-2.0 */
static const char *const tips30[6][6]={
    {"PADS","White 1-16   Play","Black 1-4   Mode","6 FX    7 Roll","8-11 Mute A-D","SEL   Samples"},
    {"PIANO ROLL","Keys   Play note","EDIT   Add / cut","REC   Step write","ARP + white   Jump","LFO   More help"},
    {"FX KEYS","White 1-10   FX","11-15   Bank","16   Hear pad","ENV   Hold / latch","GLO   More help"},
    {"STEPS","White   Step","SELECT   Move","LFO   Piano Roll","GLO   Settings","PLAY   Start / stop"},
    {"SAMPLES","White   Target pad","Black 1-2   List","3 Cue    4 Cut","5 Sound    6 RAM","SEL   Open / load"},
    {"PROJECTS","SAVE   Projects","K1   USB / internal","SELECT   Slot","EDIT   Name","SEL Load   SAVE Write"}
};
static void menu_body30(void) {
    int sel=tk.nav30.pick;
    if (tk.nav30.open==LAUNCH30) {
        for (int j=0;j<10;j++) {
            int x=j<5?23:123,y=56+j%5*17;
            if (y+cv_oy>=24 || y+cv_oy+15<=0) continue;
            if (j==sel) cv_rect(x,y,95,15,PAPER);
            mid_t(x+10,y,&FONT_XS,padname[j],j==sel?INK:FAINT);
            fit_t(x+22,y,73,&FONT_XS,entries30[j],j==sel?INK:PAPER);
        }
        mid_t(120,145,&FONT_XS,"WHITE KEYS   1-10",FAINT);
    } else if (tk.nav30.open==GUIDE30) {
        for (int j=0;j<5;j++)
            mid_t(120,57+j*18,&FONT_XS,tips30[tk.nav30.tip][j+1],j%2?FAINT:PAPER);
        mid_t(120,148,&FONT_T,"White 1-6   Topics",FAINT);
    } else {
        const char *const opts[]={"SEQ","FX","Hold ms","Hints"};
        const char *const times[]={"380","250","600","900"};
        const char *const vals[]={tk.nav30.seq?"Piano Roll":"Steps",tk.nav30.fx?"FX Keys":"Bus 1",
            times[tk.nav30.delay],tk.nav30.full?"Off":"On"};
        for (int j=0;j<4;j++) {
            int y=59+j*20;
            if (sel==j) cv_rect(39,y,162,16,PAPER);
            mid_t(53,y,&FONT_XS,padname[j],sel==j?INK:FAINT);
            mid_t(96,y,&FONT_XS,opts[j],sel==j?INK:PAPER);
            mid_t(161,y,&FONT_XS,vals[j],sel==j?INK:PAPER);
        }
        mid_t(120,146,&FONT_T,"White 1-4   Change",FAINT);
    }
}
