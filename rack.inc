/* SPDX-License-Identifier: MPL-2.0
 * Parameter order and initial values, independent of the mixer. 0 is
 * the original per-track page. The remaining programs share one insert. */
enum {
    X_TRACK, X_FILTER, X_PITCH, X_SYNC, X_ISO, X_VINYL, X_VERB, X_TAPE, X_CHORUS,
    X_FLANGE, X_PHASE, X_TREM, X_DIST, X_OD, X_FUZZ, X_WAH, X_OCT, X_COMP,
    X_EQ, X_BIT, X_NOISE, X_RADIO, X_SLICE, X_RING, X_DUAL, X_VOICE, X_CENTER,
    X_SUB, X_BPM, X_DJ, X_RESO, X_SCATTER, X_DOWN, X_WAVE, X_SPACE, X_SIDE,
    X_COIL, X_COMB, X_STOP, X_GLIDE, X_SUPER, X_WARM, X_SX, X_CASS, X_LOFI,
    X_ENSEMBLE, X_HYPER, X_AUTO, X_VOC, X_AMP, X_COUNT
};
typedef struct {
    const char *name, *label[3];
    uint8_t init[4];
} FxProgram;
#define PROGRAM(n,x,y,z,a,b,c,d) {n,{x,y,z},{a,b,c,d}}
static const FxProgram fxbook[X_COUNT] = {
    PROGRAM("Track FX","Drive","Time","Fdbk",0,0,0,0),
    PROGRAM("Filter + Drive","Cutoff","Reso","Drive",55,40,22,100),
    PROGRAM("Pitch","Pitch","Fdbk","Window",38,12,52,85),
    PROGRAM("Sync Delay","Time","Fdbk","Tone",40,44,74,38),
    PROGRAM("Isolator","Low","Mid","High",72,26,52,100),
    PROGRAM("Vinyl 303","Comp","Dust","Wow",48,19,29,100),
    PROGRAM("Reverb","Decay","Tone","Space",62,55,73,30),
    PROGRAM("Tape Echo","Rate","Fdbk","Age",46,55,40,44),
    PROGRAM("Chorus","Depth","Rate","Width",60,29,68,50),
    PROGRAM("Flanger","Depth","Rate","Reso",72,25,53,49),
    PROGRAM("Phaser","Depth","Rate","Reso",70,22,50,54),
    PROGRAM("Tremolo Pan","Depth","Rate","Pan",74,45,22,94),
    PROGRAM("Distortion","Drive","Tone","Level",45,50,40,67),
    PROGRAM("Overdrive","Drive","Tone","Level",60,60,55,80),
    PROGRAM("Fuzz","Drive","Tone","Level",56,47,45,66),
    PROGRAM("Wah","Sens","Freq","Reso",66,43,59,80),
    PROGRAM("Octave","-2 oct","-1 oct","Direct",32,70,62,90),
    PROGRAM("Compressor","Amount","Attack","Level",65,28,58,100),
    PROGRAM("Equalizer","Low","Mid","High",64,41,59,100),
    PROGRAM("Bit Crash","Rate","Bits","Tone",29,35,74,75),
    PROGRAM("Noise Gen","Color","Disc","Level",55,28,32,88),
    PROGRAM("Radio","Detune","Noise","Range",40,19,48,100),
    PROGRAM("Slicer","Pattern","Rate","Depth",21,100,100,100),
    PROGRAM("Ring Mod","Freq","Sens","Tone",45,33,83,60),
    PROGRAM("Chromatic","Note 1","Note 2","Blend",79,21,50,52),
    PROGRAM("Voice Trans","Formant","Voice","Direct",69,70,29,100),
    PROGRAM("Center Cut","Balance","Bass","Treble",50,43,25,90),
    PROGRAM("Subsonic","Pitch","Thresh","Level",36,15,37,77),
    PROGRAM("BPM Looper","Length","Timing","Loop",25,0,100,100),
    PROGRAM("DJFX Loop","Length","Speed","Loop",52,16,100,100),
    PROGRAM("Resonator","Note","Decay","Damp",48,71,41,52),
    PROGRAM("Scatter","Type","Depth","Rate",46,75,60,100),
    PROGRAM("Downer","Depth","Rate","Filter",62,50,39,100),
    PROGRAM("Ha-Dou","Mod","Time","Tone",62,60,63,51),
    PROGRAM("Ko-Da-Ma","Time","Fdbk","Damp",40,61,44,46),
    PROGRAM("Zan-Zou","Time","Fdbk","Tone",36,58,60,63),
    PROGRAM("To-Gu-Ro","Depth","Rate","Reso",49,51,59,75),
    PROGRAM("SBF","Space","Width","Tone",48,62,58,75),
    PROGRAM("Stopper","Depth","Rate","Reso",100,50,36,100),
    PROGRAM("Time Ctrl Dly","Time","Fdbk","Glide",39,50,64,43),
    PROGRAM("Super Filter","Cutoff","Rate","Depth",48,32,75,100),
    PROGRAM("Warm Sat","Drive","Bias","Tone",58,30,70,78),
    PROGRAM("Vinyl 404","Range","Dust","Wow",58,25,40,100),
    PROGRAM("Cassette","Tone","Hiss","Flutter",52,26,46,100),
    PROGRAM("Lo-Fi","Pre LP","Rate","Bits",52,40,57,85),
    PROGRAM("J Chorus","Mode","Rate","Width",65,43,89,52),
    PROGRAM("Hyper Reso","Note","Spread","Color",50,53,56,52),
    PROGRAM("Auto Pitch","Pitch","Vowel","Snap",60,60,74,75),
    PROGRAM("Vocoder","Note","Bright","Buzz",47,60,57,96),
    PROGRAM("Guitar Amp","Cab","Drive","Tone",58,54,55,81)
};
#undef PROGRAM
#define RACK_TAG 0x31584654u
typedef struct {
    uint32_t tag;
    uint8_t id, mask, on, motion;
    uint8_t knob[X_COUNT][4], moves[16][4];
    uint16_t steps;
    uint8_t direct[5], safe;
    uint8_t post[3], enabled, parallel, params[3][4];
    // Former alignment padding. Split in units of 441 frames, tagged
    // options in the last byte. Untagged projects retain the 50/50 split.
    uint8_t share28[2], options28;
} Rack;
_Static_assert(sizeof(Rack)==300,"existing rack size");
static int tagged28(const Rack *r) {
    return r->tag==RACK_TAG && (r->options28&0xf0)==0xd0 &&
        r->share28[0]<=200 && r->share28[1]<=200;
}
static int share28(const Rack *r,int pair) {return tagged28(r)?r->share28[pair]:100;}
static void settings28(Rack *r) {
    if (!tagged28(r)) {
        r->share28[0]=r->share28[1]=100;
        r->options28=0xd0;
    }
}
#include "bank.inc"
#define SESSION11 (sizeof(Project)+sizeof(Rack))
// The USB extension fits the former zero padding; older sessions
// inherit the original shared controls before the first edit.
#define MIX15_TAG 0x35314d50u
typedef struct {
    uint32_t tag;
    int8_t tune[16];
    uint8_t level[16];
    uint16_t protect;
    uint8_t roll, options;
} PadMix;
#define SESSION14 (SESSION11+sizeof(Bank))
typedef struct { Project settings; Rack rack; Bank bank; PadMix mix; } Session;
_Static_assert(sizeof(Session)<=PLAT_STORE_MAX,"internal project overflow");
static Session studio;
#define song studio.settings
#define rack_t studio.rack
#define mix15 studio.mix
// The old reserved byte was zero. Keep the session and disk layouts identical.
// Bits 0..3 index two independent 3 dB trims. Zero encodes +6 / +9 dB.
enum { FOLLOW17=16, NEXT17=32, SILENT17=64, WRAP17=128 };
static int hq28(void) {
    return tagged28(&rack_t) && (rack_t.options28&1);
}
static int boost17(int cue) {
    return ((mix15.options>>(cue*2)) + 2 + cue)&3;
}
static float gain17(int cue) {
    static const float ratios[4]={1.f,1.4125375f,1.9952623f,2.8183829f};
    return ratios[boost17(cue)];
}
static int mix_valid(const PadMix *m) {
    if (m->tag!=MIX15_TAG || m->roll>=8) return 0;
    for (int i=0;i<16;i++)
        if (m->level[i]>100 || m->tune[i]<-24 || m->tune[i]>24) return 0;
    return 1;
}
static void inherit_mix(void) {
    mix15=(PadMix){.tag=MIX15_TAG,.roll=4};
    for (int i=0;i<16;i++) {
        mix15.level[i]=song.p[i&3][LEVEL];
        mix15.tune[i]=song.p[i&3][TUNE];
    }
}
static const char *const rolls15[]={"1/4","1/4T","1/8","1/8T","1/16","1/16T","1/32","1/32T"};
static int locked15(int id) { return !!(mix15.protect & BIT_T(id)); }
static struct {
    int parts,part,dst,group,edit,edge;
    int mark[17];
    uint8_t zoom28;
} chop;

// Editor settings are transient and never stored in the project header.
static struct {
    uint8_t open, part, dst, ready, reverse, trim, help, fine;
    uint8_t ratio, grid, norm, loop28, dc28, refresh28;
    uint32_t due28;
    uint16_t fade[2];
    int first, frames;
    volatile uint8_t saving;
    char path[20],tmp[20];
} lab27;

static const uint8_t bus2list[]={0,X_FILTER,X_ISO,X_PHASE,X_TREM,X_WARM,X_OD,X_DIST,X_EQ,X_COMP};
// BUS 2 remembers the edits for this session. Only the selected program is on disk.
static struct { uint8_t knob[10][4]; unsigned valid; } second19;
static int second_index(int id) {
    for (int i=0;i<10;i++) if (bus2list[i]==id) return i;
    return -1;
}
static int rack_ok(const Rack *r) {
    if (r->tag != RACK_TAG || r->id >= X_COUNT || r->motion >= X_COUNT || r->mask > 15 ||
        r->on > 1 || r->safe > 1)
        return 0;
    if (r->enabled>7 || r->parallel>1 || second_index(r->post[0])<0 ||
        (r->post[1] && r->post[1]!=X_EQ) || (r->post[2] && r->post[2]!=X_COMP))
        return 0;
    for (int i=0;i<3;i++)
        for (int j=0;j<4;j++)
            if (r->params[i][j]>100) return 0;
    for (int i = 0; i < 5; i++)
        if (!r->direct[i] || r->direct[i] >= X_COUNT)
            return 0;
    for (int i = 0; i < X_COUNT; i++)
        for (int j = 0; j < 4; j++)
            if (r->knob[i][j] > 100 || (i < 16 && r->moves[i][j] > 100))
                return 0;
    return 1;
}
static void rack_init(void) {
    second19.valid=0;
    rack_t = (Rack){.tag=RACK_TAG,.mask=15,.on=1,.safe=1,.direct={X_FILTER,X_RESO,X_SYNC,X_ISO,X_DJ}};
    rack_t.post[1]=X_EQ;
    rack_t.post[2]=X_COMP;
    for (int i=0;i<4;i++) {
        rack_t.params[1][i]=i==3?100:50;
        rack_t.params[2][i]=fxbook[X_COMP].init[i];
    }
    for (int i = 1; i < X_COUNT; i++)
        for (int j = 0; j < 4; j++)
            rack_t.knob[i][j] = fxbook[i].init[j];
}
