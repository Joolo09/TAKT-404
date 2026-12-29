/* SPDX-License-Identifier: MPL-2.0 */
#define SIXTEENTH (15u*44100u)
static unsigned duration12(int j) {
    // Stretch each even step, shorten its partner. Preserve the bar length
    // even when an odd number of steps leaves an unpaired final sixteenth.
    if (!(j&1) && j+1>=G(LENGTH)) return SIXTEENTH;
    int offset=6615*bank12.swing;
    return (j&1)?SIXTEENTH-offset:SIXTEENTH+offset;
}
static void transport12(int run,int chain,int count) {
    unsigned irq=plat_lock();
    if (!run && tk.play && !sq.chain && sq.current!=bank12.selected) select12(sq.current);
    sq.chain=run && chain && bank12.used;
    sq.index=0;
    sq.current=sq.chain?bank12.order[0]:bank12.selected;
    sq.queued=-1;
    sq.pre=run?count*16:0;
    sq.erasing=sq.undoPass=sq.skip=sq.clickLeft=0;
    tk.step=0;
    tk.playingBar=(run && (tk.gen25 || part28.open))?tk.bar:0;
    tk.play=run;
    if (!run) tk.padRec=tk.rec=tk.motionRec=0;
    reset_seq=1;
    plat_unlock(irq);
}
// Advance real voices at musical boundaries (also follows tempo and swing
// edits). One-shots without a gate never take this release path.
static void gates26(int finish) {
    for (int i=0;i<NUMV;i++) {
        VoiceT *v=voices+i;
        if (!v->on || !v->gate || v->stage>=3) continue;
        if (finish || !--v->gate) {
            v->gate=0;
            v->stage=3;
            v->release=v->amp*(1.f/128.f);
        }
    }
}
static int next12(void) {
    if (sq.pre) { --sq.pre; return 1; }
    gates26(0);
    if (++tk.step<G(LENGTH)) return 1;
    tk.step=0;
    if (part28.open) {tk.playingBar=tk.bar;return 1;}
    if (tk.gen25) return 1;
    if (++tk.playingBar<bank12.len[sq.current]) return 1;
    tk.playingBar=0;
    if (sq.queued>=0) {
        sq.current=sq.queued;
        sq.queued=-1;
        sq.chain=0;
    } else if (sq.chain && (offline24 || bank12.repeat!=1)) {
        if (++sq.index>=bank12.used) {
            sq.index=0;
            if (offline24 || bank12.repeat==2) {
                gates26(1);
                sq.chain=tk.play=tk.rec=tk.padRec=tk.motionRec=0;
                sq.current=bank12.selected;
                sq.clickLeft=0;
                tk.clockDirty=1;
                return 0;
            }
        }
        sq.current=bank12.order[sq.index];
    }
    return 1;
}
static int velocity25(int j) {
    return clamp(tk.vel25+((tk.strong25&BIT_T(j))?24:0),3,127);
}
static void play12(int at,int tick) {
    int b=at/16,j=at%16;
    const Bar28 *draft=playing28(b);
    if (!tick) {
        if (tk.gen25 && (tk.mask25&BIT_T(j)) && !(song.mute&BIT_T(song.slot)))
            fire_t(SEQSRC,P(ROOT),velocity25(j),ID_T);
        if (sq.erasing && sq.erase && sq.view==LIVE12 && !sq.chain) {
            for (int id=0;id<16;id++)
                if (sq.erasing&BIT_T(id)) put12(at,id,0,0,0,1);
        }
        for (int l=0;l<4;l++) {
            int note=draft?draft->notes[l][j]:song.grid[b][l][j];
            int hit=draft?draft->hits[l][j]:song.hit[b][l][j],id=l+4*(hit>>6);
            if (note && !(song.mute&BIT_T(l)) && !(sq.skipAt==(unsigned)at && (sq.skip&BIT_T(id))))
                fire_t(SEQSRC,note,(hit&63)?(hit&63)*2+1:111,id);
        }
    }
    sq.tick=16;
    for (int i=0;i<EXTRAS;i++) {
        const Layer *e=(draft?draft->layers:bank12.layer)+i;
        if (!e->note || e->at!=at) continue;
        int id=e->padTick&15,t=e->padTick>>4;
        if (t==tick && !(song.mute&BIT_T(LANE(id))) && !(sq.skipAt==(unsigned)at && (sq.skip&BIT_T(id))))
            fire_t(SEQSRC,e->note,e->velocity,id);
        if (t>tick && (unsigned)t<sq.tick) sq.tick=t;
    }
    if (sq.skipAt==(unsigned)at && sq.tick==16) sq.skip=0;
}
// Split at sample-accurate event boundaries only, not at every subdivision.
static unsigned frames12(unsigned frames) {
    unsigned span=sq.pre?SIXTEENTH:duration12(tk.step);
    if (!beat_t || beat_t>span) {
        if (beat_t) {
            beat_t-=span;
            if (!next12()) return frames;
        } else beat_t=1;
        span=sq.pre?SIXTEENTH:duration12(tk.step);
        tk.clockDirty=1;
        if ((sq.pre && !(sq.pre%4)) || (!sq.pre && bank12.click && !(tk.step%4))) {
            sq.clickLeft=990;
            sq.clickStrong=sq.pre?!(sq.pre%16):!tk.step;
        }
        sq.tick=16;
        if (!sq.pre) play12(16*bar12(sq.current,tk.playingBar)+tk.step,0);
    }
    unsigned deadline=span*sq.tick/16;
    while (sq.tick<16 && beat_t>deadline) {
        play12(16*bar12(sq.current,tk.playingBar)+tk.step,sq.tick);
        deadline=span*sq.tick/16;
    }
    // A live swing or step-count edit can shorten two deadlines at once.
    // Never let an expired deadline wrap to a multi-second unsigned wait.
    unsigned until=deadline>=beat_t?(deadline-beat_t)/G(BPM)+1:1;
    if (frames>until) frames=until;
    beat_t+=frames*G(BPM);
    return frames;
}
static float click12(void) {
    unsigned t=990-sq.clickLeft--;
    float g=sq.clickLeft*(1.f/990.f);
    unsigned period=sq.clickStrong?28:42;
    float x=(t%period)*(2.f/period)-1.f;
    float gain=bank12.click?bank12.click:2;
    return 4*x*(1-fm_fabsf(x))*g*g*gain*.032f;
}
// REC and a monitored note can leave the panel queue in the same pass,
// before the first render clears reset_seq. Record it at zero, then skip
// just that attack on the first pass, without skipping the following loop.
static int first_attack16(int id,int note,int vel) {
    if (!reset_seq) return 0;
    int at=16*bar12(sq.current,0);
    if (put12(at,id,note,vel,0,1)) {
        sq.skipAt=at;
        sq.skip|=BIT_T(id);
    }
    return 1;
}
static void record12(int id,int note,int vel) {
    if (!tk.play || sq.pre || sq.chain || sq.queued>=0 || sq.erase) return;
    if (first_attack16(id,note,vel)) return;
    unsigned span=duration12(tk.step);
    int phase=clamp((int)((beat_t?beat_t-1:0)*16/span),0,15);
    int position=tk.step*16+phase;
    int length=G(LENGTH)*16;
    int target=position;
    if (bank12.grid) {
        int unit=4<<bank12.grid;
        int low=position/unit*unit,high=clamp(low+unit,0,length);
        target=position-low<high-position?low:high;
        target=(position*(100-bank12.strength)+target*bank12.strength+50)/100;
    }
    int b=tk.playingBar;
    if (target>=length) b=(b+1)%bank12.len[sq.current];
    int at=16*bar12(sq.current,b)+(target%length)/16;
    if (put12(at,id,note,vel,target%16,1) && target>position &&
        (target/16!=tk.step || (target%16)>=(int)sq.tick)) {
        if (sq.skipAt!=(unsigned)at) sq.skip=0;
        sq.skipAt=at;
        sq.skip|=BIT_T(id);
    }
}

// Called with panel interrupts locked or by the audio callback.
static void key_record16(int note,int vel) {
    if (tk.play) record12(ID_T,note,vel);
    else if (put12(16*EDITBAR+tk.cursor,ID_T,note,vel,0,0))
        tk.cursor=(tk.cursor+1)%G(LENGTH);
}

// Preserve retriggers inside one TR step. Multiple passes update the
// matching sub-step in place. Quantizing the individual repeats to the
// main grid would collapse e.g. three hits of a 1/32T into one.
static void capture_roll15(int id,int note,int vel) {
    if (!tk.play || sq.pre || sq.chain || sq.queued>=0 || sq.erase) return;
    if (first_attack16(id,note,vel)) return;
    int b=bar12(sq.current,tk.playingBar),j=tk.step,at=b*16+j,l=LANE(id);
    int tick=clamp((int)((beat_t?beat_t-1:0)*16/duration12(j)),0,15);
    int direct=!tick && (!song.grid[b][l][j] || main12(at,id));
    int pos=-1;
    if (!direct) {
        for (int i=0;i<EXTRAS;i++) {
            Layer *e=bank12.layer+i;
            if (!e->note) { if (!gate26(e) && pos<0) pos=i; }
            else if (e->at==at && e->padTick==id+16*tick) { pos=i; break; }
        }
        if (pos<0) { sq.full=1; return; }
    }
    if (sq.undoPass!=1 || sq.undoBar!=(unsigned)b) snapshot12(b);
    sq.undoPass=1;
    if (direct) {
        song.hit[b][l][j]=(id/4<<6)|clamp(vel/2,1,63);
        song.grid[b][l][j]=note;
    } else bank12.layer[pos]=(Layer){at,id+16*tick,note,vel};
    tk.dirty=tk.redraw=1;
}

// One clock for all held pads. Keep fractional frames across repeats.
// Limiting the block to the earlier boundary also handles a simultaneous
// pattern step, without submitting any work to the display/input loop.
static unsigned roll_phase,roll_mask,roll_rate;
static unsigned performance15(unsigned frames) {
    const unsigned div[8]={2,3,4,6,8,12,16,24};
    unsigned mask=(tk.roll && IS_PADS && tk.page==MAIN)?tk.padHeld:0;
    int due=0;
    if (mask) {
        if (!(mask&roll_mask) || roll_rate!=mix15.roll) roll_phase=0;
        roll_rate=mix15.roll;
        unsigned span=120u*44100u/div[roll_rate];
        if (roll_phase>=span) { roll_phase-=span; due=1; }
        unsigned until=(span-roll_phase+G(BPM)-1)/G(BPM);
        if (until<frames) frames=until;
    }
    roll_mask=mask;
    if (tk.play) frames=frames12(frames);
    if (mask) roll_phase+=frames*G(BPM);
    if (due) for (int id=0;id<PADS;id++) if ((mask&BIT_T(id)) && ramclip[id].len) {
        int vel=tk.volume[whites[id]],note=song.p[LANE(id)][ROOT];
        if (G(LOCAL)) fire_t(ROLLSRC,note,vel,id);
        if (tk.padRec) capture_roll15(id,note,vel);
    }
    return frames;
}
