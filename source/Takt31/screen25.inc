/* SPDX-License-Identifier: MPL-2.0 */
static void play_screen25(void) {
    char text[24];
    int scale=tk.perf25==SCALE25, last=tk.last25-1;
    if (scale) {
        mid_t(120,58,&FONT_M,names25[tk.scale25],PAPER);
        cpy_t(text,"Oct ",5);
        num_t(text+4,tk.oct25);
    } else {
        if (last<0) cpy_t(text,"7 - 127",sizeof text);
        else num_t(text,7+8*last);
        mid_t(120,58,&FONT_M,text,PAPER);
        cpy_t(text,"Velocity",sizeof text);
    }
    mid_t(120,85,&FONT_XS,text,FAINT);
    for (int j=0;j<16;j++) {
        int x=25+j*12,h=scale?13+10*(pitch25(j)%12==P(ROOT)%12):5+2*j;
        int on=tk.keys&BIT_T(whites[j]);
        cv_rect(x,137-h,9,h,on || j==last?PAPER:FAINT);
        if (j==last) cv_rect(x,139,9,2,PAPER);
        if (tk.play && j==tk.step) cv_rect(x,99,9,2,PAPER);
    }
    mid_t(120,143,&FONT_XS,sq.pre?"Count in":tk.padRec?"REC   /   Overdub":
          (song.mute&BIT_T(song.slot))?"Track muted":scale?"ALGO   /   Scale":"REC   /   Record",PAPER);
    mid_t(120,157,&FONT_T,"HOME to pads",FAINT);
}
static void gen_screen25(void) {
    char text[32]="Pad ";
    cpy_t(text+4,padname[ID_T],3);
    cpy_t(text+6,"    /    Bar ",14);
    num_t(text+len_t(text),tk.bar+1);
    mid_t(120,58,&FONT_B,text,PAPER);
    unsigned old=step_lights15(EDITBAR,ID_T);
    for (int i=0;i<16;i++) {
        int x=25+12*i,hot=tk.play && i==tk.step;
        if (i>=G(LENGTH)) continue;
        int h=(tk.strong25&BIT_T(i))?37:(tk.mask25&BIT_T(i))?26:(old&BIT_T(i))?19:5;
        cv_rect(x,121-h,9,h,(tk.mask25&BIT_T(i))?PAPER:(old&BIT_T(i))?FAINT:RULE);
        cv_rect(x,125,9,hot?5:2,hot?PAPER:i%4?RULE:FAINT);
    }
    mid_t(120,139,&FONT_XS,(song.mute&BIT_T(song.slot))?"Track muted":
          tk.mask25?"PLAY hear   EDIT add":"No new hits",PAPER);
    mid_t(120,156,&FONT_T,"HOME cancel",FAINT);
}
