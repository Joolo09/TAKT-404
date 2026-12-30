/* SPDX-License-Identifier: MPL-2.0 */
static void part_screen28(void) {
    if (part28.help) {
        static const char *const tips[][7]={
            {"PART   1 / 2","K1 shift    K2 pitch","K3 velocity    K4 repeats",
             "White keys select step","PLAY listen    SEL apply","ENV reset   HOME exit","GLO next"},
            {"PART   2 / 2","REC copy    FX paste","PRESET pad   ALGO bar",
             "Paste into empty part","EDIT clear    SEL apply","OCT- undo   OCT+ redo","GLO back"}
        };
        for (int j=0;j<7;j++)
            mid_t(120,54+17*j,&FONT_XS,tips[part28.help-1][j],(j&1)?FAINT:PAPER);
        return;
    }
    char info[]="Bar 00   Step 00";
    info[4]=padname[tk.bar][0];info[5]=padname[tk.bar][1];
    cpy_t(info+14,padname[tk.cursor],3);
    mid_t(120,54,&FONT_XS,info,PAPER);
    for (int j=0;j<16;j++) {
        int x=22+12*j+j/4*2,hot=j==tk.cursor;
        unsigned mask=part28.masks[j];
        if (tk.play && tk.playingBar==tk.bar && tk.step==j) cv_rect(x,71,10,3,PAPER);
        if (hot) cv_rect(x-1,77,12,33,PAPER);
        cv_rect(x,78,10,31,hot?INK:j>=G(LENGTH)?gray_t(1):j%4?gray_t(3):gray_t(5));
        if (mask) {
            cv_rect(x+1,80,8,27,PAPER);
            for (int t=1;t<16;t++) if (mask&BIT_T(t))
                cv_rect(x+1,80+t*26/16,8,1,INK);
        } else if (hot) cv_rect(x+3,92,4,4,PAPER);
    }
    const char *state=part28.error?issues28[part28.error]:part28.clear?"CLEAR PART":
        part28.paste?"PASTE":part28.preview?"PREVIEW":tk.play?"PLAYING":"ORIGINAL";
    mid_t(120,114,&FONT_XS,state,PAPER);
    if (part28.copied) {
        char s[]="Copy 00";
        cpy_t(s+5,padname[part28.copyPad],3);
        mid_t(120,131,&FONT_XS,s,FAINT);
    } else {
        char s[]="Undo 0   Redo 0";
        s[5]='0'+sq.pos28;
        s[14]='0'+sq.count28-sq.pos28;
        mid_t(120,131,&FONT_XS,s,FAINT);
    }
    mid_t(120,150,&FONT_T,part28.preview?"SEL apply   ENV reset":
        part28.error?"ENV reset   GLO help":"PLAY listen   GLO help",PAPER);
}
static void part_dials28(void) {
    static const char *const label[]={"Shift","Pitch","Vel","Repeat"};
    int edits[]={part28.rotate,part28.transpose,part28.velocity,part28.repeat};
    for (int k=0;k<4;k++) {
        int x=33+58*k,hot=k==tk.focus;
        char s[10]="-";
        if (k!=3 || edits[k]) {
            s[0]=k==3?'x':'+';
            num_t(s+(edits[k]>0),edits[k]);
        }
        cv_rect(x-23,193,46,2,hot?PAPER:RULE);
        if (hot) cv_rect(x-23,200,46,17,PAPER);
        mid_t(x,201,&FONT_B,s,hot?INK:PAPER);
        mid_t(x,218,&FONT_XS,label[k],hot?PAPER:FAINT);
    }
}
