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
    if (tk.nav30.open==RESET33) {
        mid_t(120,64,&FONT_B,"Reset settings?",PAPER);
        mid_t(120,90,&FONT_XS,"System + Controls",PAPER);
        mid_t(120,116,&FONT_XS,"Keep projects",FAINT);
        mid_t(120,134,&FONT_XS,"and samples",FAINT);
        return;
    }
    if (tk.nav30.open==LAUNCH30) {
        for (int j=0;j<12;j++) {
            int x=j<6?23:123,y=54+j%6*15;
            if (y+cv_oy>=24 || y+cv_oy+15<=0) continue;
            if (j==sel) cv_rect(x,y,95,15,PAPER);
            mid_t(x+10,y,&FONT_XS,padname[j],j==sel?INK:FAINT);
            fit_t(x+22,y,73,&FONT_XS,entries30[j],j==sel?INK:PAPER);
        }
        mid_t(120,146,&FONT_XS,"WHITE KEYS   1-12",FAINT);
    } else if (tk.nav30.open==INFO31) {
        if (!tk.nav30.tip) {
            char code[9]={0};
            for (int j=0;j<8;j++) code[j]="0123456789ABCDEF"[(FM1B_BUILD>>(28-4*j))&15];
            mid_t(120,58,&FONT_B,"TAKT-404   Alpha 33",PAPER);
            mid_t(120,77,&FONT_XS,"M-VAVE   FM-1",FAINT);
            mid_t(120,95,&FONT_XS,"FM-1_90100",PAPER);
            mid_t(73,114,&FONT_XS,"Build",FAINT);
            mid_t(150,114,&FONT_XS,code,PAPER);
            mid_t(120,131,&FONT_T,"44.1 kHz    128 frames",FAINT);
        } else {
            const char *const label[]={"CPU %","Cores","Xruns","USB drive","Pads used"};
            int pads=0;
            for (int j=0;j<16;j++) pads+=ramclip[j].len!=0;
            int value[]={plat_cpu_pct(),1+plat_cpu2_on(),clamp((int)plat_xruns(),0,999999),0,pads};
            for (int j=0;j<5;j++) {
                char s[14];num_t(s,value[j]);
                mid_t(83,56+18*j,&FONT_XS,label[j],FAINT);
                mid_t(167,56+18*j,&FONT_XS,j==3?(tk.connected?"Yes":"No"):s,PAPER);
            }
        }
        mid_t(120,149,&FONT_T,"01   About     02   Status",FAINT);
    } else if (tk.nav30.open==GUIDE30) {
        for (int j=0;j<5;j++)
            mid_t(120,57+j*18,&FONT_XS,tips30[tk.nav30.tip][j+1],j%2?FAINT:PAPER);
        mid_t(120,148,&FONT_T,"White 1-6   Topics",FAINT);
    } else {
        const char *const opts[]={"SEQ","FX","Hold ms","Hints"};
        const char *const times[]={"380","250","600","900"};
        const char *const vals[]={tk.nav30.seq?"Piano Roll":"Steps",tk.nav30.fx?"FX Keys":"Bus 1",
            times[tk.nav30.delay],tk.nav30.full?"Off":"On"};
        static const char *const names[]={"Light","Start","Logo","FX boot"};
        static const char *const light[]={"100%","75%","50%","25%"};
        const char *const sys[]={light[tk.nav30.dim],tk.nav30.start?"Menu":"Home",
            tk.nav30.fast?"Short":"Normal",tk.nav30.hold?"Hold":"Latch"};
        int system=tk.nav30.open==SYSTEM31;
        for (int j=0;j<4;j++) {
            int y=59+j*20;
            if (sel==j) cv_rect(39,y,162,16,PAPER);
            mid_t(53,y,&FONT_XS,padname[j],sel==j?INK:FAINT);
            mid_t(96,y,&FONT_XS,system?names[j]:opts[j],sel==j?INK:PAPER);
            mid_t(161,y,&FONT_XS,system?sys[j]:vals[j],sel==j?INK:PAPER);
        }
        if (system) {
            if (sel==4) cv_rect(48,139,144,16,PAPER);
            mid_t(120,139,&FONT_XS,"05   Reset settings",sel==4?INK:PAPER);
        } else mid_t(120,146,&FONT_T,"White 1-4   Change",FAINT);
    }
}
