/* SPDX-License-Identifier: MPL-2.0
 * Pad part editor. The panel prepares an entire bar privately. The ISR
 * sees either the published draft or the original pattern, never a partial
 * transpose, a half-cleared chord, or the scratch frame being rebuilt.
 */
typedef struct {Layer e[16+EXTRAS];} Phrase28;
static Phrase28 clipboard28 PLAT_SPARE;
static Bar28 auditions28[2] PLAT_SPARE;
#define part28 sq.part
static const Bar28 *playing28(int bar) {
    unsigned n=part28.preview;
    return n && part28.bar==bar ? &auditions28[n-1] : 0;
}
static int audio_gate28(int at,int id) {
    const Bar28 *f=playing28(at/16);
    if (!f) return length26(at,id);
    for (int i=0;i<EXTRAS;i++) {
        const Layer *e=f->layers+i;
        if (e->at==at && (e->padTick&15)==id && gate26(e)) return e->padTick>>4;
    }
    return 0;
}
static int pending28(void) {
    return part28.rotate || part28.transpose || part28.velocity ||
        part28.repeat || part28.paste || part28.clear;
}
static int collect28(Phrase28 *p,int b,int id) {
    int n=0;
    for (int j=0;j<G(LENGTH);j++) {
        int at=16*b+j;
        if (main12(at,id))
            p->e[n++]=(Layer){j,id,song.grid[b][LANE(id)][j],vel12(at,id)};
    }
    for (int i=0;i<EXTRAS;i++) {
        Layer e=bank12.layer[i];
        if (!used26(&e) || e.at/16!=b || (e.padTick&15)!=id || e.at%16>=G(LENGTH)) continue;
        e.at%=16;
        p->e[n++]=e;
    }
    return n;
}
static void erase_part28(Bar28 *f,int b,int id) {
    for (int j=0;j<G(LENGTH);j++)
        if (main12(b*16+j,id)) f->notes[LANE(id)][j]=f->hits[LANE(id)][j]=0;
    for (int i=0;i<EXTRAS;i++) {
        Layer *e=f->layers+i;
        if (e->at/16==b && e->at%16<G(LENGTH) && (e->padTick&15)==id)
            *e=(Layer){0};
    }
}
enum { READY28, EMPTY28, TAKEN28, NOTES28, RANGE28, LATE28, SHORT28, SKIP28 };
static const char *const issues28[]={
    "", "Part empty", "Pad in use", "Layer memory full", "Pitch out of range",
    "Hit too late", "Bar too short", "Pick a hit"
};
static int insert28(Bar28 *f,Layer e,int *slot) {
    int id=e.padTick&15,l=LANE(id),j=e.at%16;
    // The main grid stores odd velocities only. Preserve even velocities
    // and fine timing in a layer instead of silently rounding them.
    if (e.note && e.padTick<16 && !f->notes[l][j] && (e.velocity&1) && e.velocity>=3) {
        f->notes[l][j]=e.note;
        f->hits[l][j]=(id/4<<6)|(e.velocity>>1);
        return 1;
    }
    while (*slot<EXTRAS && used26(&f->layers[*slot])) ++*slot;
    if (*slot==EXTRAS) return 0;
    f->layers[(*slot)++]=e;
    return 1;
}
static int turn_step28(int j) {
    return (j+G(LENGTH)+part28.rotate)%G(LENGTH);
}
static int arrange28(Bar28 *f,int b,int id) {
    Phrase28 source;
    int count=collect28(&source,b,id),slot=0,ratcheted=0;
    if (part28.paste && count) return TAKEN28;
    if (!part28.paste && !count) return EMPTY28;
    read_bar28(f,b);
    erase_part28(f,b,id);
    if (part28.clear) return READY28;
    const Phrase28 *p=part28.paste?&clipboard28:&source;
    if (part28.paste) count=part28.copied;
    for (int i=0;i<count;i++) {
        Layer e=p->e[i];
        if (e.at>=G(LENGTH)) return SHORT28;
        int j=turn_step28(e.at),tick=e.padTick>>4,repeat=1;
        if (e.note) {
            if (j==tk.cursor && part28.repeat) {
                // Keep one initial hit per unique pitch, then subdivide
                // the remaining ticks. Applying "x3" twice stays x3.
                int later=0;
                for (int k=0;k<count;k++) {
                    Layer a=p->e[k];
                    if (a.at==e.at && a.note==e.note &&
                        ((a.padTick>>4)<tick || ((a.padTick>>4)==tick && k<i))) later=1;
                }
                if (later) continue;
                ratcheted=1;
                repeat=part28.repeat;
                if (16-tick<repeat) return LATE28;
            }
            int note=e.note+part28.transpose;
            if (note<1 || note>127) return RANGE28;
            e.note=note;
            if (part28.velocity)
                e.velocity=clamp(e.velocity+part28.velocity,3,127);
        }
        e.at=b*16+j;
        for (int r=0;r<repeat;r++) {
            int t=tick+(r*(16-tick)+repeat/2)/repeat;
            e.padTick=(t<<4)|id;
            if (!insert28(f,e,&slot)) return NOTES28;
        }
    }
    if (part28.repeat && !ratcheted) return SKIP28;
    return READY28;
}
static int partmask28(int step);
static void prepare_part28(void) {
    int b=EDITBAR,slot=part28.preview==1?2:1,err=0;
    if (pending28()) err=arrange28(auditions28+slot-1,b,ID_T);
    else slot=0;
    unsigned irq=plat_lock();
    part28.bar=b;
    part28.preview=err?0:slot;
    plat_unlock(irq);
    part28.error=err;
    for (int j=0;j<16;j++) part28.masks[j]=j<G(LENGTH)?partmask28(j):0;
    tk.redraw=1;
}
static void reset_part28(void) {
    part28.rotate=part28.transpose=part28.velocity=0;
    part28.repeat=part28.clear=part28.paste=part28.help=0;
    prepare_part28();
}
static void apply_part28(void) {
    int b=EDITBAR;
    const Bar28 *f=playing28(b);
    if (!f) {app_say(part28.error?issues28[part28.error]:"Turn K1 - K4","");return;}
    unsigned irq=plat_lock();
    snapshot12(b);
    __builtin_memcpy(song.grid[b],f->notes,sizeof f->notes);
    __builtin_memcpy(song.hit[b],f->hits,sizeof f->hits);
    __builtin_memcpy(bank12.layer,f->layers,sizeof f->layers);
    sq.skip=part28.preview=0;
    tk.dirty=1;
    plat_unlock(irq);
    reset_part28();
    app_say("Applied to pad",padname[ID_T]);
}
static int partmask28(int step) {
    const Bar28 *f=playing28(EDITBAR);
    int id=ID_T,l=LANE(id),at=16*EDITBAR+step;
    int direct=f?f->notes[l][step] && (f->hits[l][step]>>6)==id/4:main12(at,id);
    unsigned mask=direct?1:0;
    const Layer *layers=f?f->layers:bank12.layer;
    for (int i=0;i<EXTRAS;i++) {
        const Layer *e=layers+i;
        if (e->note && e->at==at && (e->padTick&15)==id) mask|=1u<<(e->padTick>>4);
    }
    return mask;
}
