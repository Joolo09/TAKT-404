/* SPDX-License-Identifier: MPL-2.0 */
static void seconds28(char *s,unsigned frames) {
    unsigned cs=(frames+220)/441;
    char *d=num_t(s,cs/100);
    *d++='.';*d++='0'+cs/10%10;*d++='0'+cs%10;*d=0;
}
static void memory_screen28(void) {
    if (tk.ram28.help) {
        mid_t(120,54,&FONT_XS,"SELECT chooses pad",PAPER);
        mid_t(120,71,&FONT_XS,"A shares C   B shares D",FAINT);
        mid_t(120,88,&FONT_XS,"K1 - K4    adjust space",PAPER);
        mid_t(120,105,&FONT_XS,"OCT+ Max    OCT- Split",FAINT);
        mid_t(120,122,&FONT_XS,"Free sec at 44.1 kHz",PAPER);
        mid_t(120,139,&FONT_XS,"SEL apply   HOME exit",FAINT);
        mid_t(120,155,&FONT_T,"GLO back",PAPER);
        return;
    }
    int lane=LANE(tk.ram28.pad);
    for (int j=0;j<4;j++) {
        int l=(j>>1)+2*(j&1),y=56+18*j,hot=lane==l;
        int size=draft28(l),used=used28(l);
        char s[10];
        seconds28(s,size-used);
        cv_rect(27,y,19,15,hot?PAPER:RULE);
        mid_t(36,y,&FONT_XS,tracks_t[l],hot?INK:PAPER);
        cv_rect(51,y+5,119,5,gray_t(2));
        int end=119*size/PAIR28,fill=119*used/PAIR28;
        if (end) cv_rect(51,y+5,end,5,gray_t(7));
        if (fill) cv_rect(51,y+5,fill,5,PAPER);
        cv_rect(51+end,y+2,1,11,hot?PAPER:FAINT);
        right_t(208,y,&FONT_XS,s,hot?PAPER:FAINT);
    }
    mid_t(120,131,&FONT_XS,"Free sec   /   44.1 kHz",PAPER);
    mid_t(120,150,&FONT_T,"+ Max   - Split   SEL Apply",FAINT);
}
static void memory_dials28(void) {
    for (int k=0;k<LANES;k++) {
        int x=33+58*k,hot=k==LANE(tk.ram28.pad);
        char s[10],label[]="A cap";
        seconds28(s,draft28(k));
        label[0]='A'+k;
        cv_rect(x-23,193,46,2,hot?PAPER:RULE);
        if (hot) cv_rect(x-23,200,46,17,PAPER);
        mid_t(x,201,&FONT_B,s,hot?INK:PAPER);
        mid_t(x,218,&FONT_XS,label,hot?PAPER:FAINT);
    }
}
