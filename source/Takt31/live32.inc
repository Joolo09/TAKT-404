/* SPDX-License-Identifier: MPL-2.0
 * RAM-only performance controls. Audio owns MIDI; panel edits use plat_lock.
 * No extension to the on-disk Session or DiskInfo. */
// Stereo-linked transient boost after the rack. Session only, dry at boot.
static struct {float fast,slow,mix; unsigned depth;} punch32;
static struct {
    uint8_t id, valid, pos, point[2][4];
} morph32;
static struct {
    uint32_t first,last;
    unsigned count;
    uint8_t mode;
    struct {uint8_t msb,source,pad,valid; uint32_t at;} pair[3];
} remote32;
static const char *const modes32[]={"Notes","Notes + CC","CC + USB Clock","CC + TRS Clock"};
static int canMorph32(void) {
    return rack_t.id && morph32.id==rack_t.id && morph32.valid==3;
}
static void blend32(int pos) {
    if (!canMorph32()) return;
    morph32.pos=pos;
    for (int j=0;j<4;j++) {
        int a=morph32.point[0][j],b=morph32.point[1][j];
        rack_t.knob[rack_t.id][j]=(a*(100-pos)+b*pos+50)/100;
    }
    tk.dirty=tk.redraw=1;
}
static void capture32(int end) {
    unsigned irq=plat_lock();
    if (morph32.id!=rack_t.id) morph32.valid=0;
    morph32.id=rack_t.id;
    for (int j=0;j<4;j++) morph32.point[end][j]=rack_t.knob[rack_t.id][j];
    morph32.valid|=1u<<end;
    morph32.pos=end*100;
    plat_unlock(irq);
    app_say(end?"B stored":"A stored",canMorph32()?"SEL morph":"Edit knobs");
}
static void clock32(int status,int port) {
    if (remote32.mode<2 || port!=(remote32.mode==2?PORT_USB:PORT_TRS)) return;
    if (status==0xfa || status==0xfc) {
        remote32.count=0;
        if (status==0xfa || tk.play) transport12(status==0xfa,0,0);
        tk.redraw=1;
        return;
    }
    if (status!=0xf8) return;
#ifdef PLAT_HOST
    // Host tick counter uses wall time, but scripts advance a synthetic timeline.
    uint32_t now=plat_ms()*(1000u*PLAT_TICKS_PER_US);
#else
    uint32_t now=plat_midi_in_t24();
#endif
    if (!remote32.count || now-remote32.last>150000u*PLAT_TICKS_PER_US) {
        remote32.first=remote32.last=now;
        remote32.count=1;
        return;
    }
    remote32.last=now;
    if (++remote32.count<=24) return;
    unsigned period=now-remote32.first;
    remote32.first=now;
    remote32.count=1;
    // One quarter note, reject impossible bursts. Unsigned subtraction wraps.
    if (period<245000u*PLAT_TICKS_PER_US || period>1510000u*PLAT_TICKS_PER_US) return;
    int bpm=clamp((60000000u*PLAT_TICKS_PER_US+period/2)/period,40,240);
    if (G(BPM)!=bpm) {G(BPM)=bpm;tk.redraw=1;}
}
static void cc32(int src,int cc,int value) {
    int id=ID_T, param=-1, scale=127;
    if (cc>=20 && cc<=23 && rack_t.id) {
        rack_t.knob[rack_t.id][cc-20]=(value*100+63)/127;
    } else if (cc==24) {
        blend32((value*100+63)/127);
        return;
    } else if (cc==27) {
        punch32.depth=(value*100+63)/127;
        tk.redraw=1;
        return;
    } else if (cc==25) rack_t.on=value>=64;
    else if (cc==26) tk.fxOff=value>=64;
    else if (cc>=80 && cc<=82) {
        unsigned mask=1u<<(cc-80);
        if (!rack_t.post[cc-80]) return;
        rack_t.enabled=(rack_t.enabled&~mask)|(value>=64?mask:0);
    } else if (cc>=104 && cc<=115) {
        rack_t.params[(cc-104)/4][cc%4]=(value*100+63)/127;
    } else {
        if ((cc>=16 && cc<=18) || (cc>=48 && cc<=50)) {
            int k=cc&3;
            static const uint8_t env[]={ATT,DEC,REL};
            param=env[k];
            __typeof__(remote32.pair[0]) *p=remote32.pair+k;
            uint32_t now=plat_ms();
            if (cc<32) {
                p->msb=value;p->source=src;p->pad=id;p->at=now;p->valid=1;
            } else {
                if (!p->valid || p->source!=src || p->pad!=id || now-p->at>50) return;
                p->valid=0;
                value+=128*p->msb;scale=16383;
            }
        } else switch(cc) {
            case 1:param=DEPTH;break;
            case 7:param=LEVEL;break;
            case 10:param=WIDTH;break;
            case 12:param=TUNE;break;
            case 13:param=TIME;break;
            case 14:param=FEED;break;
            case 19:param=HEAT;break;
            case 15:param=SUS;break;
            case 72:param=REL;break;
            case 73:param=ATT;break;
            case 74:param=TONE;break;
            case 75:param=DEC;break;
            case 76:param=RATE;break;
            case 91:param=ECHO;break;
            default:return;
        }
        const Field *f=patch+param;
        int v=f->lo+((f->hi-f->lo)*value+scale/2)/scale;
        if (param==LEVEL) mix15.level[id]=v;
        if (param==TUNE) mix15.tune[id]=v;
        if (id<4 || (param!=TUNE && param!=LEVEL)) P(param)=v;
    }
    tk.dirty=tk.redraw=1;
}
