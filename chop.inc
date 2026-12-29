/* SPDX-License-Identifier: MPL-2.0
 * Pad copy and adjustable chops share the trim range. Copy only into an
 * unused tail; the audio thread may still be reading every other pad. */
static int chop_width(void) {
    int id=ID_T, n=ramclip[id].len;
    return n*song.end[id]/100-n*song.start[id]/100;
}
static int chop_length(void) {
    return chop.mark[chop.part+1]-chop.mark[chop.part];
}
static int origin16(void) {
    return ramclip[ID_T].len*song.start[ID_T]/100;
}
static void grid16(void) {
    int start=origin16(),w=chop_width();
    for (int j=0;j<=chop.parts;j++) chop.mark[j]=start+w*j/chop.parts;
}
// Find the steepest short-time level rise near each nominal division.
// Two adjacent sliding windows take constant time per candidate sample.
// Always leave room for every subsequent part, even in a tiny selection.
static int magnitude16(int v) { return v<0?-v:v; }
static void snap16(void) {
    const Clip *c=ramclip+ID_T;
    int window=clamp(c->hz/1000,8,64);
    int end=chop.mark[chop.parts], width=end-chop.mark[0];
    int radius=width/(3*chop.parts);
    for (int j=1;j<chop.parts;j++) {
        int nominal=chop.mark[0]+width*j/chop.parts;
        int low=chop.mark[j-1]+256,high=end-(chop.parts-j)*256;
        int a=clamp(nominal-radius,low,high),b=clamp(nominal+radius,a,high);
        int score=window*220, best=clamp(nominal,a,b),diff=0;
        const int16_t *p=c->data;
        for (int k=0;k<window;k++)
            diff+=magnitude16(p[a+k])-magnitude16(p[a-window+k]);
        for (int i=a;i<=b;i++) {
            if (diff>score) { score=diff;best=i; }
            diff+=magnitude16(p[i+window])+magnitude16(p[i-window])-2*magnitude16(p[i]);
        }
        chop.mark[j]=best;
    }
}
static int chop_vacant(int id) {
    return !ramclip[id].len && !locked15(id) && end28(LANE(id))-pad_tail(id)>=chop_length();
}
static void suggest_chop(int start) {
    for (int j=0;j<PADS;j++) {
        int id=(start+j)%PADS;
        if (chop_vacant(id)) { chop.dst=id; return; }
    }
    chop.dst=start%PADS;
}
static void hear_chop(int part,int vel) {
    if (part<0 || part>=chop.parts) return;
    chop.part=part;
    tk.notice=0;
    tk.redraw=1;
    // Snapshot bounds into the event. The panel may move a marker before
    // the audio callback gets to it. Two 17-bit bounds fit in the
    // note word plus two unused high bits of the 16-bit velocity field.
    unsigned a=chop.mark[part],b=chop.mark[part+1];
    unsigned range=(a<<16)|(b&65535u);
    int flags=((a>>16)<<8)|((b>>16)<<9);
    if (G(LOCAL)) queue_pad(CHOPSRC,(int)range,vel|flags,ID_T);
}
#include "lab27.inc"
static void chop_turn(int role,int d) {
    if (lab27.open) { turn27(role,d);return; }
    if (chop.edit && (role==EN_K1 || role==EN_K2 || role==EN_ALGO)) {
        if (role!=EN_ALGO) chop.edge=role==EN_K2;
        int j=chop.part+chop.edge;
        int low=j ? chop.mark[j-1]+256 : origin16();
        int high=j==chop.parts ? origin16()+chop_width() : chop.mark[j+1]-256;
        int unit=role==EN_ALGO?1:(ramclip[ID_T].hz+500)/1000;
        chop.mark[j]=clamp(chop.mark[j]+d*unit,low,high);
        tk.focus=chop.edge;
        return;
    }
    if (role==EN_K1 || role==EN_ALGO) {
        int parts=chop.parts;
        if (lab27.fine) parts=clamp(parts+d,1,clamp(chop_width()/256,1,16));
        else {
            while (d>0 && parts<16 && chop_width()>=512*parts) { parts*=2; d--; }
            while (d<0 && parts>1) { parts/=2; d++; }
        }
        if (parts==chop.parts) return;
        chop.part=chop.part*parts/chop.parts;
        chop.parts=parts;
        grid16();
        tk.focus=0;
        if (!chop_vacant(chop.dst)) suggest_chop(ID_T+1);
    } else if (role==EN_SELECT || role==EN_K2) {
        tk.focus=chop.edit?chop.edge:1;
        hear_chop(clamp(chop.part+d,0,chop.parts-1),110);
    } else if (role==EN_K3) {
        tk.focus=2;
        chop.group=clamp(chop.group+d,0,GROUPS_T);
    } else {
        tk.focus=3;
        chop.dst=clamp(chop.dst+d,0,15);
    }
}
static void copy_chop27(int src,int dst,int part) {
    int n=chop.mark[part+1]-chop.mark[part];
    const Clip *c=ramclip+src;
    int first=chop.mark[part];
    int16_t *samples=pad_tail(dst);
    __builtin_memcpy(samples,c->data+first,2*n);
    Clip *p=ramclip+dst;
    p->data=samples;
    p->hz=c->hz;
    cpy_t(p->name,c->name,38);
    char *suffix=p->name+len_t(p->name);
    *suffix++=' ';
    cpy_t(suffix,chop.parts==1?"Copy":padname[part],8);
    unsigned irq=plat_lock();
    mix15.level[dst]=mix15.level[src];
    mix15.tune[dst]=mix15.tune[src];
    song.start[dst]=0;
    song.end[dst]=100;
    song.mode[dst]=SHOT;
    assign_group(dst,chop.group);
    p->len=n;
    changed_t[LANE(dst)]=tk.dirty=1;
    plat_unlock(irq);
}
static void put_chop(void) {
    int src=ID_T, dst=chop.dst, n=chop_length();
    if (locked15(dst)) { app_say("Pad protected",padname[dst]); return; }
    if (ramclip[dst].len) { app_say("Pad in use",padname[dst]); return; }
    if (n<256 || !chop_vacant(dst)) { app_say("Not enough room",padname[dst]); return; }
    copy_chop27(src,dst,chop.part);
    app_say("Added to pad",padname[dst]);
    tk.notice=plat_ms()+580;
    if (chop.part+1<chop.parts) chop.part++;
    suggest_chop(dst+1);
}
// Start at PRESET and scan in pad order, wrapping once. Reserve room for
// all slices before copying a single frame, including shared lane tails.
static void spread27(int confirmed) {
    int room[LANES],part=0;
    uint8_t pads[PADS];
    for (int l=0;l<LANES;l++) room[l]=tail27(l);
    for (int j=0;j<PADS && part<chop.parts;j++) {
        int id=(chop.dst+j)%PADS,l=LANE(id);
        int n=chop.mark[part+1]-chop.mark[part];
        if (!free27(id) || n>room[l]) continue;
        room[l]-=n;
        pads[part++]=id;
    }
    if (part!=chop.parts) {app_say("Fewer slices","OCT- fine");return;}
    if (!confirmed) {
        char label[22]="SEQ again  x";
        num_t(label+12,part);
        app_say(label,"");
        tk.replace=B_SEQ+1;
        tk.notice=plat_ms()+3000;
        return;
    }
    queue_pad(CHOPSRC,-1,0,ID_T);
    for (int j=0;j<part;j++) copy_chop27(ID_T,pads[j],j);
    chop.parts=0;
    commit_pad(pads[0]);
    app_say("First slice",padname[pads[0]]);
}
#include "zero28.inc"
static void chop_button(int b,int confirmed) {
    if (lab27.open) {button27(b,confirmed);return;}
    if (b==B_GLO) snap_zero28();
    else if (b==B_ARP) {
        chop.edit=1;
        chop.zoom28^=1;
        tk.focus=chop.edge;
    }
    else if (b==B_LFO) open27();
    else if (b==B_SEQ) spread27(confirmed);
    else if (b==B_OCTDN) {
        chop.zoom28=chop.edit=tk.focus=0;
        lab27.fine^=1;
        app_say(lab27.fine?"K1  +1 slice":"K1  x2 slices","");
    }
    else if (b==B_SEL) put_chop();
    else if (b==B_PLAY) hear_chop(chop.part,110);
    else if (b==B_ENV) {
        chop.zoom28=0;
        chop.edit=!chop.edit;
        tk.focus=chop.edit?chop.edge:0;
    } else if (b==B_FX && chop.parts>1) {
        grid16();
        snap16();
        chop.edit=1;
        tk.focus=chop.edge=0;
        if (!chop_vacant(chop.dst)) suggest_chop(chop.dst);
    } else if (b==B_REC) {
        grid16();
        chop.zoom28=chop.edit=chop.edge=tk.focus=0;
        if (!chop_vacant(chop.dst)) suggest_chop(chop.dst);
    }
    else if (b==B_HOME || b==B_EDIT || b==B_OCTUP) {
        queue_pad(CHOPSRC,-1,0,ID_T);
        chop.parts=tk.focus=0;
        if (b==B_HOME) page_t(MAIN);
    } else app_say("EDIT to return","");
}
