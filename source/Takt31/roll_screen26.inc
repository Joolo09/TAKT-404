/* SPDX-License-Identifier: MPL-2.0 */
static void name26(char *s,int note) {
    static const char *const names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    cpy_t(s,names[note%12],4);
    num_t(s+len_t(s),note/12-1);
}
static void draw_note26(int j,int n,int v,int tick,int len,int lo) {
    if (!n || j>=G(LENGTH)) return;
    int x=40+11*j+tick*8/16,selected=n==sq.pitch26 && j==tk.cursor;
    if (n<lo || n>lo+11) {
        cv_rect(x+1,n<lo?145:55,5,2,FAINT);
        return;
    }
    int y=59+7*(lo+11-n),end=40+11*clamp(j+(len?len:1),0,G(LENGTH))-1;
    int width=len?end-x:clamp(end-x,1,7);
    if (width<2) width=2;
    uint16_t color=selected?PAPER:gray_t(7+v/16);
    cv_rect(x,y,width,5,color);
    if (len && width>5) cv_rect(x+2,y,1,5,INK);
    if (selected) cv_rect(x+1,y+1,width>2?width-2:1,3,INK);
}
static void roll_screen26(void) {
    if (tk.k29.jump) {
        mid_t(120,56,&FONT_XS,"WHITE KEYS    STEP",PAPER);
        for (int j=0;j<16;j++) {
            int x=30+j*11+(j/4)*2;
            cv_rect(x,76,9,16,j==tk.cursor?PAPER:j>=G(LENGTH)?INK:
                note12(16*EDITBAR+j,ID_T)?FAINT:RULE);
            if (j==tk.cursor) cv_rect(x+3,84,3,6,INK);
        }
        mid_t(120,97,&FONT_T,"BLACK KEYS",FAINT);
        mid_t(120,110,&FONT_XS,"1-2 Bar   3-4 Pad   5 Next",PAPER);
        mid_t(120,127,&FONT_XS,"6 Undo   7 Redo",PAPER);
        mid_t(120,144,&FONT_XS,"8-11 Gate   1  2  4  8",FAINT);
        mid_t(120,158,&FONT_T,"ARP   Back",PAPER);
        return;
    }
    if (sq.help26) {
        mid_t(120,58,&FONT_XS,"SELECT step    ALGO row",PAPER);
        mid_t(120,75,&FONT_XS,"Keys hear    EDIT add / cut",FAINT);
        mid_t(120,92,&FONT_XS,"REC write    ENV undo",PAPER);
        mid_t(120,109,&FONT_XS,"PRESET pad    OCT range",FAINT);
        mid_t(120,126,&FONT_XS,"K2 gate    K4 move",PAPER);
        mid_t(120,146,&FONT_XS,"ARP jump   LFO back",FAINT);
        return;
    }
    int b=EDITBAR,id=ID_T,lo=clamp(sq.pitch26/12*12,0,116);
    // Keep an octave boundary from hiding the rest of a close voicing.
    int low=sq.pitch26,high=low;
    for (int j=0;j<G(LENGTH);j++) if (main12(b*16+j,id)) {
        int n=CELL(j);
        if (n<low) low=n;
        if (n>high) high=n;
    }
    for (int i=0;i<EXTRAS;i++) {
        const Layer *e=bank12.layer+i;
        if (!e->note || e->at/16!=b || (e->padTick&15)!=id || e->at%16>=G(LENGTH)) continue;
        if (e->note<low) low=e->note;
        if (e->note>high) high=e->note;
    }
    lo=high-low<12?clamp(lo,high-11,low):clamp(sq.pitch26-5,0,116);
    int x=40+11*tk.cursor,y=59+7*(lo+11-sq.pitch26);
    for (int r=0;r<12;r++) {
        int row=59+7*r,n=lo+11-r;
        if (row+cv_oy>=24 || row+cv_oy+7<=0) continue;
        int black=0x54a&BIT_T(n%12);
        cv_rect(19,row,18,6,PAPER);
        if (black) cv_rect(19,row,12,6,INK);
        if (n==sq.pitch26) cv_rect(32,row+1,4,4,INK);
        if (!(n%12)) cv_rect(14,row+2,3,2,PAPER);
        cv_rect(39,row,11*G(LENGTH),6,n==sq.pitch26?RULE:black?gray_t(1):gray_t(2));
    }
    cv_rect(x-1,58,11,85,gray_t(4));
    for (int j=0;j<=G(LENGTH);j++)
        cv_rect(39+11*j,58,1,85,j%4?INK:gray_t(5));
    uint8_t gates[16]={0};
    for (int i=0;i<EXTRAS;i++) {
        const Layer *e=bank12.layer+i;
        if (e->at/16==b && (e->padTick&15)==id && gate26(e)) gates[e->at%16]=e->padTick>>4;
    }
    for (int j=0;j<G(LENGTH);j++) if (main12(b*16+j,id)) {
        int v=song.hit[b][song.slot][j]&63;
        draw_note26(j,CELL(j),v?2*v+1:111,0,gates[j],lo);
    }
    for (int i=0;i<EXTRAS;i++) {
        const Layer *e=bank12.layer+i;
        if (e->note && e->at/16==b && (e->padTick&15)==id)
            draw_note26(e->at%16,e->note,e->velocity,e->padTick>>4,gates[e->at%16],lo);
    }
    cv_rect(x-1,y-1,11,1,PAPER);cv_rect(x-1,y+5,11,1,PAPER);
    cv_rect(x-1,y,1,5,PAPER);cv_rect(x+9,y,1,5,PAPER);
    if (tk.play && tk.bar==tk.playingBar) {
        int px=39+11*tk.step;
        cv_rect(px,55,11,2,PAPER);cv_rect(px,58,1,85,PAPER);
    }
    char info[28]="Bar ";
    cpy_t(info+4,padname[tk.bar],3);
    cpy_t(info+6,sq.write26?"   REC step":tk.play?"   Play ":"   ARP Jump",16);
    if (tk.play && !sq.write26) cpy_t(info+len_t(info),padname[tk.playingBar],3);
    mid_t(120,149,&FONT_XS,info,PAPER);
}
