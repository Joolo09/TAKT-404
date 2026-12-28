/* SPDX-License-Identifier: MPL-2.0 */
static int start12(int p) {
    int n=0;
    for (int i=0;i<p;i++) n+=bank12.len[i];
    return n;
}
static int bar12(int p,int local) { return bank12.map[start12(p)+local]; }
#define EDITBAR bar12(bank12.selected,tk.bar)
#define CELL(j) song.grid[EDITBAR][song.slot][j]
static void bank_init(void) {
    bank12=(Bank){.tag=BANK_TAG,.grid=2,.strength=100};
    bank12.len[0]=song.bars;
    for (int i=0;i<16;i++) bank12.map[i]=i;
}
static void reset12(void) {
    sq=(__typeof__(sq)){.vel=111,.current=bank12.selected,.queued=-1,.undoBar=16};
}
static int extra12(int at,int id) {
    int first=-1;
    for (int i=0;i<EXTRAS;i++) {
        Layer *e=bank12.layer+i;
        if (e->note && e->at==at && (e->padTick&15)==id &&
            (first<0 || e->padTick<bank12.layer[first].padTick)) first=i;
    }
    return first;
}
static int main12(int at,int id) {
    return song.grid[at/16][LANE(id)][at%16] && song.hit[at/16][LANE(id)][at%16]>>6==id/4;
}
static int note12(int at,int id) {
    if (main12(at,id)) return song.grid[at/16][LANE(id)][at%16];
    int i=extra12(at,id);
    return i<0?0:bank12.layer[i].note;
}
static int vel12(int at,int id) {
    if (main12(at,id)) {
        int v=song.hit[at/16][LANE(id)][at%16]&63;
        return v?2*v+1:111;
    }
    int i=extra12(at,id);
    return i<0?sq.vel:bank12.layer[i].velocity;
}
static int tick12(int at,int id) {
    if (main12(at,id)) return 0;
    int i=extra12(at,id);
    return i<0?0:bank12.layer[i].padTick>>4;
}
// Spare layer with zero pitch AND velocity: high nibble is a 1..15 step
// gate for the pad at this cell. Normal notes always have nonzero pitch.
// An all-zero layer is free. Older readers ignore metadata as a silent event.
static int gate26(const Layer *e) {
    return !e->note && !e->velocity && (e->padTick>>4);
}
static int used26(const Layer *e) { return e->note || gate26(e); }
static int gate_index26(int at,int id) {
    for (int i=0;i<EXTRAS;i++) {
        const Layer *e=bank12.layer+i;
        if (e->at==at && (e->padTick&15)==id && gate26(e)) return i;
    }
    return -1;
}
static int length26(int at,int id) {
    int i=gate_index26(at,id);
    return i<0?0:bank12.layer[i].padTick>>4;
}
static void snapshot12(int b) {
    sq.redo=0;
    sq.undoBar=b;
    __builtin_memcpy(sq.notes,song.grid[b],64);
    __builtin_memcpy(sq.hits,song.hit[b],64);
    __builtin_memcpy(sq.layers,bank12.layer,sizeof sq.layers);
}
static void exchange15(void *a,void *b,unsigned n) {
    uint8_t *x=a,*y=b;
    while (n--) { uint8_t temp=*x; *x++=*y; *y++=temp; }
}
static void restore12(void) {
    unsigned irq=plat_lock();
    int b=sq.undoBar,found=0;
    for (int j=0;j<song.bars;j++) if (bar12(bank12.selected,j)==b) found=1;
    if (!found) {
        plat_unlock(irq);
        app_say(b>=16?"Nothing to undo":"Other pattern","");
        return;
    }
    exchange15(song.grid[b],sq.notes,sizeof sq.notes);
    exchange15(song.hit[b],sq.hits,sizeof sq.hits);
    exchange15(bank12.layer,sq.layers,sizeof sq.layers);
    sq.undoPass=sq.skip=0;
    int undone=sq.redo^=1;
    tk.dirty=tk.redraw=1;
    plat_unlock(irq);
    app_say(undone?"Undo":"Redo","Last bar edit");
}
// Called with interrupts locked or by the audio ISR. The old note is kept
// until there is room for the replacement. No allocation in the renderer.
static int put12(int at,int id,int note,int vel,int tick,int take) {
    int b=at/16,j=at%16,l=LANE(id),isMain=main12(at,id);
    uint8_t *n=&song.grid[b][l][j],*h=&song.hit[b][l][j];
    int i=extra12(at,id);
    if (!note && !isMain && i<0) return 0;
    int side=note && (tick || (*n && !isMain));
    if (side && i<0) {
        for (i=0;i<EXTRAS && used26(bank12.layer+i);i++) {}
        if (i==EXTRAS) { sq.full=1; return 0; }
    }
    if (!take || sq.undoPass!=(unsigned)take || sq.undoBar!=(unsigned)b) snapshot12(b);
    sq.undoPass=take;
    if (isMain) *n=*h=0;
    // A shifted hit must keep its tick. A simultaneous hit can move to
    // a vacant lane cell and give one of the shared layer slots back.
    if (isMain && (!note || tick)) {
        for (int k=0;k<EXTRAS;k++) {
            Layer *e=bank12.layer+k;
            if (e->note && e->at==at && e->padTick<16 && e->padTick!=id && LANE(e->padTick)==l) {
                *h=(e->padTick/4<<6)|clamp(e->velocity/2,1,63);
                *n=e->note;
                *e=(Layer){0};
                break;
            }
        }
    }
    // A TR cell can hold a burst. Erase or replace the entire group.
    if (i>=0 || !note) for (int k=0;k<EXTRAS;k++) {
        Layer *e=bank12.layer+k;
        if (e->at==at && (e->padTick&15)==id && (e->note || !note)) *e=(Layer){0};
    }
    if (side) bank12.layer[i]=(Layer){at,id+16*tick,note,vel};
    else if (note) {
        *h=(id/4<<6)|clamp(vel/2,1,63);
        *n=note;
    }
    tk.dirty=tk.redraw=1;
    return 1;
}
static int populated12(int b) {
    for (int l=0;l<4;l++)
        for (int j=0;j<16;j++) if (song.grid[b][l][j]) return 1;
    for (int i=0;i<EXTRAS;i++)
        if (bank12.layer[i].note && bank12.layer[i].at/16==b) return 1;
    return 0;
}
static void blank12(int b) {
    __builtin_memset(song.grid[b],0,64);
    __builtin_memset(song.hit[b],0,64);
    for (int i=0;i<EXTRAS;i++)
        if (bank12.layer[i].at/16==b) bank12.layer[i]=(Layer){0};
}
static int layercount12(int b) {
    int n=0;
    for (int i=0;i<EXTRAS;i++)
        if (used26(bank12.layer+i) && (b<0 || bank12.layer[i].at/16==b)) n++;
    return n;
}
static void clone12(int src,int dst) {
    __builtin_memcpy(song.grid[dst],song.grid[src],64);
    __builtin_memcpy(song.hit[dst],song.hit[src],64);
    for (int i=0;i<EXTRAS;i++) {
        Layer e=bank12.layer[i];
        if (!used26(&e) || e.at/16!=src) continue;
        e.at=dst*16+e.at%16;
        for (int j=0;j<EXTRAS;j++)
            if (!used26(bank12.layer+j)) { bank12.layer[j]=e; break; }
    }
}
static void select12(int p) {
    bank12.selected=p;
    tk.bar=0;
    song.bars=bank12.len[p];
    if (!tk.play) { sq.current=p; tk.playingBar=0; }
    tk.dirty=tk.redraw=1;
}
static int resize12(int p,int size,int drop) {
    int old=bank12.len[p],base=start12(p);
    if (size-old+start12(16)>16) { app_say("16 bars in use",""); return 0; }
    if (!drop)
        for (int i=size;i<old;i++)
            if (populated12(bank12.map[base+i])) { app_say("Clear last bar",""); return 0; }
    unsigned irq=plat_lock();
    while (old<size) {
        int v=bank12.map[15];
        for (int i=15;i>base+old;i--) bank12.map[i]=bank12.map[i-1];
        bank12.map[base+old++]=v;
        blank12(v);
    }
    while (old>size) {
        int v=bank12.map[base+ --old];
        blank12(v);
        for (int i=base+old;i<15;i++) bank12.map[i]=bank12.map[i+1];
        bank12.map[15]=v;
    }
    bank12.len[p]=size;
    if (p==bank12.selected) { song.bars=size; tk.bar=clamp(tk.bar,0,size-1); }
    if (p==sq.current && tk.playingBar>=size) tk.playingBar=0;
    sq.undoBar=16; sq.redo=sq.undoPass=0;
    tk.dirty=tk.redraw=1;
    plat_unlock(irq);
    return 1;
}
