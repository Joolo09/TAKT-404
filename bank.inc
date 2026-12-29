/* SPDX-License-Identifier: MPL-2.0
 * A 16-slot bank shares the existing 16 bars of PCM-independent note memory.
 * A permutation maps logical bars to their physical index. The spare bytes
 * in the USB header hold timing and layers without reducing sample RAM. */
#define BANK_TAG 0x32315153u
#define EXTRAS 64
enum { HIST28=6 };
typedef struct { uint8_t at, padTick, note, velocity; } Layer;
typedef struct {
    uint32_t tag;
    uint8_t len[16], map[16], order[16], selected, used, repeat;
    int8_t swing;
    uint8_t grid, strength, click, count;
    Layer layer[EXTRAS];
} Bank;
#define bank12 studio.bank
enum { TR12, LIVE12, PAT12, CHAIN12, DETAIL12, PIANO26 };
static struct {
    int setup, row, view, focus, pos, copy, confirm, erase, vel;
    volatile int current, queued, chain, index, pre, full;
    volatile unsigned erasing;
    unsigned skip, skipAt, tick, clickLeft, clickStrong;
    unsigned undoBar, undoPass, knobTime, redo;
    uint8_t first28,pos28,count28,bars28[HIST28];
    struct {
        volatile uint8_t open,preview,bar;
        uint8_t help,paste,clear,copied,copyPad,repeat,error;
        int8_t rotate,transpose,velocity;
        uint16_t masks[16];
    } part;
    uint8_t pitch26, len26, write26, advance26, help26;
    int8_t oct26;
} sq;
static int bank_ok(const Bank *b,const Project *p) {
    if (b->tag!=BANK_TAG || b->selected>=16 || b->used>16 || b->repeat>2 ||
        b->swing< -50 || b->swing>50 || b->grid>4 || b->strength>100 || b->click>5 || b->count>2 ||
        b->len[b->selected]!=p->bars) return 0;
    unsigned mask=0,total=0;
    for (int j=0;j<16;j++) {
        if (b->map[j]>=16 || (mask&BIT_T(b->map[j]))) return 0;
        mask|=BIT_T(b->map[j]);
        total+=b->len[j];
        if (j<b->used && (b->order[j]>=16 || !b->len[b->order[j]])) return 0;
    }
    for (int i=0;i<EXTRAS;i++)
        if (b->layer[i].note>127 || b->layer[i].velocity>127) return 0;
    return total<=16;
}
