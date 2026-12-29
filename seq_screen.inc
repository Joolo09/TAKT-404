/* SPDX-License-Identifier: MPL-2.0 */
static void title12(void) {
    if (part28.open) {
        mid_t(102,35,&FONT_B,"PART EDIT",PAPER);
        cv_rect(156,35,25,16,PAPER);
        mid_t(168,35,&FONT_B,padname[ID_T],INK);
        return;
    }
    if (sq.view==PIANO26) {
        mid_t(104,35,&FONT_B,sq.write26?"STEP WRITE":"PIANO ROLL",PAPER);
        cv_rect(158,35,25,16,PAPER);
        mid_t(170,35,&FONT_B,padname[ID_T],INK);
        return;
    }
    const char *name=tk.gen25?"EUCLID":sq.setup?"SEQ SET":sq.view==LIVE12?sq.pre?"COUNT IN":sq.erase?"ERASE":tk.rec?"OVERDUB":"REHEARSE":
        sq.view==PAT12?"PATTERNS":sq.view==CHAIN12?"CHAIN":sq.view==DETAIL12?"STEP EDIT":tk.rec?"KEY REC":"TR-REC";
    int p=tk.play?sq.current:bank12.selected;
    int x=(240-text_w(&FONT_B,name)-44)/2;
    TXT(x,35,B,name,PAPER);
    x+=text_w(&FONT_B,name)+7;
    cv_rect(x,35,37,16,PAPER);
    char id[]="P00";
    cpy_t(id+1,padname[p],3);
    mid_t(x+18,35,&FONT_B,id,INK);
}
static void screen12(void) {
    if (part28.open) {part_screen28();return;}
    char label[32],*d;
    if (sq.view==PIANO26) {roll_screen26();return;}
    if (tk.gen25) {gen_screen25();return;}
    if (sq.setup) {
        static const char *const labels[]={"Follow bar","Auto next","Step sound","Wrap bars"};
        for (int i=0;i<4;i++) {
            int y=55+i*20,hot=sq.row==i;
            if (hot) cv_rect(39,y-2,162,20,PAPER);
            TXT(45,y,B,labels[i],hot?INK:PAPER);
            mid_t(177,y,&FONT_B,enabled17(i)?"ON":"OFF",hot?INK:FAINT);
        }
        mid_t(120,135,&FONT_XS,"ENV Piano   LFO Euclid",PAPER);
        mid_t(120,152,&FONT_T,"FX Part    OCT- / + History",FAINT);
        return;
    }
    if (sq.view==PAT12) {
        for (int i=0;i<16;i++) {
            int x=24+(i&3)*25,y=62+(i>>2)*21;
            int hot=(tk.play?sq.current:bank12.selected)==i;
            if (i==sq.focus) cv_rect(x-2,y-2,26,21,PAPER);
            cv_rect(x-1,y-1,24,19,INK);
            cv_rect(x,y,22,17,hot?PAPER:bank12.len[i]?SKY:RULE);
            mid_t(x+11,y+1,&FONT_XS,padname[i],bank12.len[i]?INK:FAINT);
            if (i==sq.queued) cv_rect(x,y+14,22,3,PAPER);
        }
        int p=sq.queued>=0?sq.queued:sq.focus;
        mid_t(171,62,&FONT_XS,sq.queued>=0?"NEXT":sq.copy?"COPY TO":"SELECT",FAINT);
        mid_t(171,77,&FONT_L,padname[p],PAPER);
        d=num_t(label,bank12.len[p]);
        cpy_t(d,bank12.len[p]==1?" bar":" bars",8);
        mid_t(171,109,&FONT_S,bank12.len[p]?label:"Empty",PAPER);
        d=num_t(label,16-start12(16));
        cpy_t(d," free",8);
        mid_t(171,128,&FONT_XS,label,FAINT);
        mid_t(120,151,&FONT_XS,sq.copy?"White key to copy":tk.play?"Pad to queue":"SEL edit   /   REC copy",PAPER);
        return;
    }
    if (sq.view==CHAIN12) {
        mid_t(120,55,&FONT_XS,tk.play?"PLAYBACK":"WHITE KEYS ADD",FAINT);
        for (int i=0;i<16;i++) {
            int x=20+(i%8)*25,y=77+(i/8)*28;
            int hot=sq.chain?i==sq.index:i==sq.pos;
            if (hot) cv_rect(x-2,y-2,26,26,PAPER);
            cv_rect(x-1,y-1,24,24,INK);
            cv_rect(x,y,22,22,hot?PAPER:i<bank12.used?SKY:RULE);
            mid_t(x+11,y+4,&FONT_XS,i<bank12.used?padname[bank12.order[i]]:hot?"+":"-",hot||i<bank12.used?INK:FAINT);
        }
        d=num_t(label,bank12.used);
        cpy_t(d," / 16",8);
        mid_t(120,133,&FONT_S,label,PAPER);
        mid_t(120,151,&FONT_XS,sq.chain?"K2   /   Repeat":"EDIT removes",FAINT);
        return;
    }
    if (sq.view==LIVE12) {
        int b=tk.play?tk.playingBar:tk.bar;
        mid_t(57,62,&FONT_XS,"CLICK",FAINT);
        mid_t(183,62,&FONT_XS,"COUNT",FAINT);
        num_t(label,bank12.click);
        mid_t(57,79,&FONT_B,bank12.click?label:"Off",PAPER);
        num_t(label,bank12.count);
        mid_t(183,79,&FONT_B,bank12.count?label:"Off",PAPER);
        if (sq.pre) num_t(label,(sq.pre+3)/4);
        else {
            d=num_t(label,b+1); *d++='.';
            num_t(d,1+tk.step/4);
        }
        mid_t(120,64,&FONT_L,label,PAPER);
        mid_t(120,99,&FONT_XS,sq.pre?"GET READY":"BAR   /   BEAT",FAINT);
        for (int j=0;j<16;j++) {
            int x=28+j*11+3*(j/4);
            int hot=tk.play && j==(sq.pre?(16-sq.pre%16)%16:tk.step);
            int h=hot?20:j%4?7:13;
            cv_rect(x,136-h,8,h,hot?PAPER:j<G(LENGTH)?SKY:RULE);
        }
        mid_t(120,148,&FONT_XS,sq.pre?"REC cancels":sq.erase?"EDIT to exit":tk.rec?"REC to rehearse":"REC to overdub",PAPER);
        return;
    }
    int b=EDITBAR;
    // Build the lane overview once per strip. The white markers show the
    // selected pad. Other pads in that lane remain visible underneath.
    uint16_t masks[16]={0},rolls[16]={0};
    if (cv_oy+60<24 && cv_oy+136>0) {
        for (int j=0;j<16;j++) for (int l=0;l<4;l++)
            if (song.grid[b][l][j]) masks[j]|=BIT_T(l+4*(song.hit[b][l][j]>>6));
        for (int i=0;i<EXTRAS;i++) {
            const Layer *e=bank12.layer+i;
            if (e->note && e->at/16==b) {
                unsigned bit=BIT_T(e->padTick&15);
                rolls[e->at%16]|=masks[e->at%16]&bit;
                masks[e->at%16]|=bit;
            }
        }
        for (int l=0;l<4;l++) {
            int y=66+l*18,on=l==song.slot,mute=song.mute&BIT_T(l);
            if (y+cv_oy-6>=24 || y+cv_oy+16<=0) continue;
            if (on) cv_rect(17,y,15,15,PAPER);
            mid_t(24,y,&FONT_XS,tracks_t[l],on?INK:PAPER);
            if (mute) cv_rect(17,y+7,15,2,on?INK:PAPER);
            for (int j=0;j<16;j++) {
                int x=36+j*11+3*(j/4),active=masks[j]&(0x1111<<l);
                int hit=masks[j]&BIT_T(PICK(l));
                if (on && j==tk.cursor) cv_rect(x-1,y-1,12,17,PAPER);
                cv_rect(x,y,10,15,INK);
                cv_rect(x+1,y+1,8,13,j>=G(LENGTH)?RGB(16,16,16):j%4?RULE:RGB(83,83,83));
                if (active && j<G(LENGTH)) {
                    int h=hit?12:5;
                    if (hit && on && sq.view==DETAIL12) h=2+vel12(b*16+j,ID_T)*11/127;
                    cv_rect(x+1,y+14-h,8,h,mute?RGB(106,106,106):hit?PAPER:SKY);
                    if (rolls[j]&BIT_T(PICK(l))) cv_rect(x+4,y+14-h,2,h,INK);
                }
                if (!l && tk.play && j==tk.step) cv_rect(x,y-6,10,3,PAPER);
            }
        }
    }
    cpy_t(label,"Pad ",5); cpy_t(label+4,padname[ID_T],3);
    cpy_t(label+6,"   Step ",9); num_t(label+14,tk.cursor+1);
    mid_t(120,137,&FONT_XS,label,PAPER);
    if (tk.play) {
        cpy_t(label,"Edit ",6); d=num_t(label+5,tk.bar+1);
        cpy_t(d,"   Play ",9); num_t(d+8,tk.playingBar+1);
    } else cpy_t(label,sq.view==DETAIL12?(sq.redo?"EDIT +/-    6 Redo":"EDIT +/-    6 Undo"):"ENV Edit   /   GLO Set",32);
    mid_t(120,152,&FONT_XS,label,FAINT);
}
