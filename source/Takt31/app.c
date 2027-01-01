/* SPDX-License-Identifier: MPL-2.0
 * TAKT for fm1-base. Audio owns the voices. Panel notes cross in a single-producer
 * queue; mass storage and scan conversion run only on the main loop. */
#include "fastmath.h"
#define CAP 44100
#define LANES 4
#define BARS 16
#define PREBUF 6144
#define NUMV 6
#define BIT_T(k) (1u << (k))
typedef struct {
    const int16_t *data;
    int len, hz;
    char name[48];
} Clip;

// Keep the two existing flash pairs. Within each pair, the split may
// move while the audio engine is stopped. Pointers stay stable in play.
#define PAIR28 (2*CAP)
static int16_t pool28[2][PAIR28] PLAT_POOL;
static int split28[2];
static int capacity28(int l) {
    return l<2?split28[l]:PAIR28-split28[l-2];
}
static int16_t *lane28(int l) {
    return pool28[l&1]+(l<2?0:split28[l-2]);
}
static int16_t *end28(int l) {return lane28(l)+capacity28(l);}
#define PADS 16
#define LANE(id) ((id) & 3)
static Clip ramclip[PADS] PLAT_SPARE;
enum { GATE, LOOP, SHOT, BACK, SLICE };
enum {
    TUNE,
    TONE,
    ECHO,
    LEVEL,
    BEGIN,
    END,
    ROOT,
    WIDTH,
    ATT,
    DEC,
    SUS,
    REL,
    HEAT,
    TIME,
    FEED,
    SHAPE,
    RATE,
    DEPTH,
    DEST,
    MODE,
    NP
};
enum { BPM, ORDER, SPEED, LENGTH, INPUT, RX, TX, LOCAL, PORT, MON, FULL, USER, OCT, VEL, LIGHT, HUE, NG };
typedef struct {
    const char *name;
    int lo, hi, def;
} Field;
static const Field patch[NP] = {
    {"Tune", -24, 24, 0},  {"Tone", 0, 100, 86},    {"Echo", 0, 100, 0},     {"Level", 0, 100, 85},
    {"Start", 0, 99, 0},   {"End", 1, 100, 100},    {"Root", 24, 96, 60},    {"Pan", -50, 50, 0},
    {"Attack", 1, 800, 4}, {"Decay", 5, 1600, 320}, {"Sustain", 0, 100, 82}, {"Release", 5, 1500, 160},
    {"Drive", 0, 100, 0},  {"Time", 15, 350, 245},  {"Fdbk", 0, 88, 31},     {"Wave", 0, 3, 0},
    {"Hz", 1, 160, 22},    {"Depth", 0, 100, 0},    {"To", 0, 3, 0},         {"Mode", 0, 4, 0}};
static const Field globalpar[NG] = {
    {"BPM", 40, 240, 120}, {"Order", 0, 2, 0},      {"Rate", 0, 2, 1},   {"Steps", 1, 16, 16},
    {"Input", 0, 3, 0},    {"RX", 0, 16, 0},        {"TX", 0, 16, 1},    {"Local", 0, 1, 1},
    {"Port", 0, 1, 0},     {"Monitor", 0, 100, 75}, {"Send", 0, 1, 0},   {"Track", 0, LANES - 1, 0},
    {"Octave", -3, 3, 0},  {"Touch", 0, 2, 0},      {"Lights", 0, 2, 2}, {"Layout", 0, 1, 0}};
typedef struct {
    uint32_t magic;
    int16_t p[8][NP], g[NG];
    // After grid migration this space is no longer used for sequencer notes.
    union { uint8_t step[16], group[PADS]; };
    uint8_t slot, pad[3]; // Legacy project ends here (376 bytes).
    uint8_t bars, mute, quiet, previewGain;
    uint8_t grid[BARS][LANES][16];
    uint8_t hit[BARS][LANES][16]; // high 2 bits: row, low 6 bits: hit velocity
    uint8_t pick[4], mode[PADS], start[PADS], end[PADS], choke[PADS];
} Project;
#define MAGIC_PAD 0x544B4106u
#define GRID_SIZE 1404
#define MAGIC_GRID 0x544B4105u
#define LEGACY_T 376
#define MAGIC_T 0x544B4103u
#include "rack.inc"
#define USB_SLOTS 32
#define USB_TAG 0x31504b54u  /* TKP1 */
typedef struct {
    uint32_t len, rate;
    char name[48];
} PadEntry;
typedef struct {
    uint32_t tag, version, slot, sequence, bytes, pcm_crc;
    char name[13];
    uint8_t reserved;
    Project settings;
    PadEntry pads[PADS];
    Rack fx; // Appended inside the previously zeroed tail of the 4 KiB header.
    Bank bank;
    PadMix mix;
} DiskInfo;
typedef union {
    struct {
        uint32_t crc;
        DiskInfo info;
    } h;
    uint8_t raw[4096];
} DiskHead;
_Static_assert(sizeof(DiskHead) == 4096 && sizeof(Project) == 2496, "project layout");
static struct {
    int open, slot, last, connected, refresh, valid, active, pads, confirm, naming, cursor;
    unsigned used, generation;
    uint32_t until;
    char name[13], edit[13];
    int result, recovered, previous, pair;
} pr;
#define GROUPS_T 8
// Alpha 7 accepts all these bytes as legal legacy notes. Keep the original
// boolean for Group 1 and hide the independent groups from the old player.
static void assign_group(int id, int group) {
    song.group[id] = group;
    song.choke[id] = group == 1;
}
static void restore_groups(void) {
    int tagged = song.pad[0] == 'M' && song.pad[1] == 'G' && song.pad[2] == '8';
    for (int i = 0; i < PADS; i++) {
        unsigned g = song.group[i];
        if (!tagged || g < 2 || g > GROUPS_T || song.choke[i])
            g = song.choke[i];
        assign_group(i, g);
    }
    song.pad[0] = 'M';
    song.pad[1] = 'G';
    song.pad[2] = '8';
}
#define G(i) song.g[i]
#define P(i) song.p[song.slot][i]
#define PICK(l) ((l) + 4 * song.pick[l])
#define ID_T PICK(song.slot)
#define TARGET_T (tk.target)
#define IS_PADS (G(HUE) == 0)
#define CURRENT_MODE song.mode[ID_T]
static const Clip *clip_at(int l) {
    return ramclip + PICK(l);
}
static int room_t(int id) {
    int n = capacity28(LANE(id));
    for (int p = LANE(id); p < PADS; p += 4)
        if (p != id)
            n -= ramclip[p].len;
    return n;
}
static int used28(int l) {
    int n=0;
    for (int p=l;p<PADS;p+=LANES) n+=ramclip[p].len;
    return n;
}
static int divider28(int low,int high,int share) {
    return clamp(share*441,low,PAIR28-high);
}
static const char *const padname[] = {"01", "02", "03", "04", "05", "06", "07", "08",
                                      "09", "10", "11", "12", "13", "14", "15", "16"};
static const char *const modes[] = {"Gate", "Loop", "One shot", "Reverse", "Slice"};
static const char *const waves[] = {"Sine", "Tri", "Saw", "Pulse"};
static const char *const dests[] = {"Pitch", "Amp", "Tone", "Pan"};
static const uint8_t whites[16] = PLAT_WHITE_KEYS;
enum { MAIN, TRIM, ADSR, FXPAGE, MOD, ARPSET, STEPS, MIDISET, USBSET, PANEL, FILES };
static struct {
    struct {
        uint32_t due;
        uint8_t arm,open,bank,hold,help,jump;
        uint8_t count,id,on,dry,order[15],fx[15];
    } k29;
    struct {uint8_t open,pick,tip,seq,fx,delay,full,dim,start,fast,hold; uint32_t saved;} nav30;
    struct { uint8_t open, pad, help, share[2]; } ram28;
    struct { uint8_t open, help; } sound28;
    int page, focus, dirty, redraw, rec, arp, cursor, arpindex, bar;
    volatile int play, step, playingBar, clockDirty;
    uint32_t pads, padHeld, intro;
    int bouncing, roll, fxOff, padRec, clearPad, target, replace;
    int dj, deckPad, motionRec, fxGrab, fxAssign, bus, fxMute;
    uint32_t tempoUntil;
    int groupPad; // 1..16 in the editor, 0 outside. Independent of the performance pad.
    uint32_t keys, btn, nextarp, offarp, notice, drawn;
    uint8_t held[NKEYS], outch[NKEYS], volume[NKEYS];
    char info[36];
    int count, file, connected, loading, capSlot, showpct;

    uint16_t link25;
    uint8_t perf25,scale25,last25;
    int8_t oct25;
    volatile uint8_t gen25,vel25;
    uint8_t hits25,shift25,accent25;
    volatile uint16_t mask25,strong25;
    uint32_t lastTap27;
    uint16_t beat27[4];
    uint8_t count27;
    uint8_t peaks[208];
} tk;
static void cpy_t(char *d, const char *s, int size) {
    while (s && *s && --size > 0)
        *d++ = *s++;
    *d = 0;
}
static char *num_t(char *d, int v) {
    char a[12];
    int n = 0;
    if (v < 0) {
        *d++ = '-';
        v = -v;
    }
    do {
        a[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        *d++ = a[--n];
    *d = 0;
    return d;
}
void app_say(const char *a, const char *b) {
    int n = 0;
    cpy_t(tk.info, a, 22);
    while (tk.info[n])
        n++;
    if (b && *b) {
        tk.info[n++] = ' ';
        cpy_t(tk.info + n, b, 36 - n);
    }
    tk.notice = plat_ms() + 1450;
    tk.redraw = 1;
}
static void default_pad(int id) {
    song.start[id]=patch[BEGIN].def;
    song.end[id]=patch[END].def;
    song.mode[id]=SHOT;
    mix15.level[id]=patch[LEVEL].def;
    mix15.tune[id]=patch[TUNE].def;
    assign_group(id,0);
}
static void reset_patch(int s) {
    for (int i = 0; i < NP; i++)
        song.p[s][i] = patch[i].def;
}
static void bank_init(void);
static void factory_session(void) {
    song=(Project){.magic=MAGIC_PAD,.bars=1,.previewGain=60};
    for (int i=0;i<NG;i++) G(i)=globalpar[i].def;
    for (int s=0;s<8;s++) reset_patch(s);
    rack_init();
    bank_init();
    inherit_mix();
    for (int i=0;i<PADS;i++) default_pad(i);
}
// Keep the previous settings layout so the two user slots from Alpha 1 can migrate.
#define MAGIC_FOLDERS 0x544B4104u
static int valid_project(const Project *candidate) {
    if ((candidate->magic != MAGIC_T && candidate->magic != MAGIC_FOLDERS && candidate->magic != MAGIC_GRID &&
         candidate->magic != MAGIC_PAD) ||
        candidate->slot >= (candidate->magic == MAGIC_T                                 ? 8
                      : candidate->magic == MAGIC_GRID || candidate->magic == MAGIC_PAD ? LANES
                                                                            : 2))
        return 0;
    for (int s = 0; s < 8; s++) {
        for (int i = 0; i < NP; i++)
            if (candidate->p[s][i] < patch[i].lo || candidate->p[s][i] > patch[i].hi)
                return 0;
        if (candidate->p[s][BEGIN] >= candidate->p[s][END])
            return 0;
    }
    for (int i = 0; i < NG; i++)
        if (candidate->g[i] < globalpar[i].lo || candidate->g[i] > globalpar[i].hi)
            return 0;
    for (int i = 0; i < 16; i++)
        if (candidate->step[i] > 127)
            return 0;
    if (candidate->magic == MAGIC_GRID || candidate->magic == MAGIC_PAD) {
        if (!candidate->bars || candidate->bars > BARS || candidate->mute > 15 || candidate->quiet > 1 || candidate->previewGain > 100)
            return 0;
        for (int b = 0; b < BARS; b++)
            for (int l = 0; l < LANES; l++)
                for (int j = 0; j < 16; j++)
                    if (candidate->grid[b][l][j] > 127)
                        return 0;
    }
    if (candidate->magic == MAGIC_PAD) {
        for (int i = 0; i < 4; i++)
            if (candidate->pick[i] >= 4)
                return 0;
        for (int i = 0; i < PADS; i++)
            if (candidate->mode[i] > SLICE || candidate->start[i] >= candidate->end[i] || candidate->end[i] > 100 ||
                candidate->choke[i] > 1)
                return 0;
    }
    return 1;
}
static int valid_song(void) { return valid_project(&song); }
#include "seq.inc"
static int param_t(int i) {
    if (i==TUNE) return mix15.tune[ID_T];
    if (i==LEVEL) return mix15.level[ID_T];
    return i == BEGIN ? song.start[ID_T] : i == END ? song.end[ID_T] : i == MODE ? CURRENT_MODE : P(i);
}
static const char *const tracks_t[] = {"A", "B", "C", "D"};
#include "audio.inc"
static unsigned le16_t(const uint8_t *b);
static uint32_t le32_t(const uint8_t *b);
static void activity_t(const char *text);
#include "storage.inc"
#include "controls.inc"
#include "display.inc"
