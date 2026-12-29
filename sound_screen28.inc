/* SPDX-License-Identifier: MPL-2.0 */
static int level28(unsigned raw) {
    if (!raw) return -72;
    return clamp((int)fm_floorf(6.0206f*fm_log2f(raw*(1.f/8350000.f))+.5f),-72,0);
}
static void sound_screen28(void) {
    if (tk.sound28.help) {
        mid_t(120,54,&FONT_XS,"K1 Pads    K2 Cue gain",PAPER);
        mid_t(120,71,&FONT_XS,"K3 Cue level    K4 HQ",FAINT);
        mid_t(120,88,&FONT_XS,"FX compare HQ / Classic",PAPER);
        mid_t(120,105,&FONT_XS,"PRESET pad    SEL listen",FAINT);
        mid_t(120,122,&FONT_XS,tk.page==FILES?"SELECT file   REC cue":"SELECT BPM   PLAY run",PAPER);
        mid_t(120,139,&FONT_XS,"LIM = peak reduction",FAINT);
        mid_t(120,155,&FONT_T,"GLO back    HOME exit",PAPER);
        return;
    }
    for (int c=0;c<2;c++) {
        int db=level28(meter28.peak[c]),y=64+20*c;
        char s[9]="- -";
        if (db>-72) num_t(s,db);
        mid_t(29,y,&FONT_XS,c?"R":"L",FAINT);
        for (int i=0;i<24;i++)
            cv_rect(40+6*i,y+3,5,9,i<(db+48+1)/2?(i>20?FAINT:PAPER):RULE);
        right_t(216,y,&FONT_XS,s,PAPER);
    }
    mid_t(51,99,&FONT_T,"-48",FAINT);
    mid_t(112,99,&FONT_T,"-24",FAINT);
    mid_t(165,99,&FONT_T,"-6",FAINT);
    mid_t(201,99,&FONT_T,"dBFS",FAINT);
    int lim=meter28.limit!=0;
    cv_rect(39,118,43,16,lim?PAPER:RULE);
    mid_t(60,118,&FONT_XS,"LIM",lim?INK:FAINT);
    mid_t(144,118,&FONT_XS,hq28()?(pressure_t?"CPU safe":"HQ pitch"):"Classic",PAPER);
    if (tk.page==FILES && tk.count && !seeking_t()) {
        char name[44];
        display_name(name,sizeof name,leaf_t(row_t(tk.file)));
        int w=text_w(&FONT_XS,name);
        fit_t(w<146?120-w/2:47,138,146,&FONT_XS,name,PAPER);
    } else mid_t(120,138,&FONT_XS,"SEL listen    FX compare",PAPER);
    mid_t(120,155,&FONT_T,tk.page==FILES?"REC cue   GLO help":"White keys play    GLO help",FAINT);
}
static void sound_dials28(void) {
    static const char *const labels[]={"Pad dB","Cue dB","Cue %","Pitch"};
    for (int k=0;k<4;k++) {
        int x=33+58*k;
        char s[10];
        if (k<2) {s[0]='+';num_t(s+1,3*boost17(k));}
        else if (k==2) num_t(s,song.previewGain);
        else cpy_t(s,hq28()?"HQ":"STD",sizeof s);
        int width=k<2?46*boost17(k)/3:k==2?46*song.previewGain/100:hq28()?46:0;
        cv_rect(x-23,193,46,2,RULE);
        if (width) cv_rect(x-23,193,width,2,PAPER);
        mid_t(x,201,&FONT_B,s,PAPER);
        mid_t(x,218,&FONT_XS,labels[k],FAINT);
    }
}
