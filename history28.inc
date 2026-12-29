/* SPDX-License-Identifier: MPL-2.0
 * Every edit changes at most one physical bar and the shared layer array.
 * Swapping rather than copying on undo gives redo at no additional RAM cost.
 * Allocating or dropping bars invalidates history, including their layer IDs.
 */
typedef struct {
    uint8_t notes[LANES][16], hits[LANES][16];
    Layer layers[EXTRAS];
} Bar28;
_Static_assert(sizeof(Bar28)==384,"undo memory budget");
static Bar28 history28[HIST28];
static void read_bar28(Bar28 *f,int b) {
    __builtin_memcpy(f->notes,song.grid[b],sizeof f->notes);
    __builtin_memcpy(f->hits,song.hit[b],sizeof f->hits);
    __builtin_memcpy(f->layers,bank12.layer,sizeof f->layers);
}
static void snapshot12(int b) {
    sq.redo=0;
    sq.undoPass=0;
    sq.undoBar=b;
    if (sq.pos28==HIST28) {
        sq.first28=(sq.first28+1)%HIST28;
        --sq.pos28;
    }
    int i=(sq.first28+sq.pos28)%HIST28;
    sq.bars28[i]=b;
    read_bar28(&history28[i],b);
    // A new edit after Undo discards only the redo branch.
    sq.count28=++sq.pos28;
}
static void exchange15(void *a,void *b,unsigned n) {
    uint8_t *x=a,*y=b;
    while (n--) { uint8_t temp=*x; *x++=*y; *y++=temp; }
}
static int travel28(int forward,int follow) {
    unsigned irq=plat_lock();
    if (forward?sq.pos28==sq.count28:!sq.pos28) {
        plat_unlock(irq);
        app_say(forward?"Nothing to redo":"Nothing to undo","");
        return 0;
    }
    int i=(sq.first28+sq.pos28-!forward)%HIST28,b=sq.bars28[i],found=-1;
    for (int j=0;j<song.bars;j++) if (bar12(bank12.selected,j)==b) found=j;
    if (found<0) {
        plat_unlock(irq);
        app_say("Other pattern","");
        return 0;
    }
    Bar28 *f=history28+i;
    exchange15(song.grid[b],f->notes,sizeof f->notes);
    exchange15(song.hit[b],f->hits,sizeof f->hits);
    exchange15(bank12.layer,f->layers,sizeof f->layers);
    sq.pos28+=forward?1:-1;
    sq.undoBar=b;
    sq.undoPass=sq.skip=0;
    sq.redo=!forward;
    if (follow) tk.bar=found;
    tk.dirty=tk.redraw=1;
    plat_unlock(irq);
    char label[]="Bar 00";
    cpy_t(label+4,padname[found],3);
    app_say(forward?"Redo":"Undo",label);
    return 1;
}
static void restore12(void) {
    // Preserve the single-button undo/redo toggle from earlier projects.
    travel28(sq.redo,0);
}
