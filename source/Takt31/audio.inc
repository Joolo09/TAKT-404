/* SPDX-License-Identifier: MPL-2.0 */
enum { KEYSRC = 32, SEQSRC = 33, ARPSRC = 34, HOLDSRC = 35, DJSRC = 36, CHOPSRC=37, ROLLSRC=38, PERFSRC=39, PADSRC = 40 };
typedef struct {
    int on, note, source, mode, stage, lo, hi;
    uint8_t lane, pad, held, gate;
    float last,level;
    float pos, fraction, step, amp, vel, release;
    uint32_t birth;
} VoiceT;
static VoiceT voices[NUMV];
typedef struct {
    int note;           // also carries the full 16-bit HOLD mask
    int16_t vel;        // signed DJ jog, clamped to +/-1024
    uint8_t src, lane;
} NoteT;
static volatile NoteT queue_t[64];
static volatile uint32_t qr, qw, flush_t;
static volatile int busy_t, capture, recorded, playhead, voices_on;
static uint32_t serial_t;
static int16_t delay_t[LANES*4096] PLAT_POOL;
static float lastTone32[LANES],lastDrive32[LANES];
static unsigned delaypos, validdelay[LANES];
static float lfo_t[LANES], lp_t[LANES], gain_t[LANES], echo_t[LANES], sum_t[LANES];
// Only one mode owns this RAM. The project manager closes the preview
// before using its buffer, including before a flash verification.
static union {
    int16_t pcm[PREBUF];
    DiskHead disk[3];
} work_t PLAT_POOL;
#define audition work_t.pcm
_Static_assert(sizeof(work_t) == 2 * PREBUF, "preview buffer budget");
#include "filters.h"
// Writer publishes the decoded prefix only after each read completes.
// All spans and the final length stay fixed while either CPU is reading.
static struct {
    volatile unsigned read, limit, ready;
    volatile int playing,loop28;
    unsigned hz, phase, spans;
    int16_t *buf[LANES + 1];
    unsigned end[LANES + 1];
} ear;
static struct {
    unsigned active, first, length, hz, total;
    uint8_t mode28,loop28,help28,short28;
} region;
static unsigned beat_t;
static volatile int reset_seq;
static volatile unsigned lane_mask;
static float tail_cue, cue_level;
static volatile unsigned pad_mask, hold_mask, pressure_t;
static unsigned limit_t = NUMV;
static volatile uint32_t gatePanic13;
static volatile uint32_t attackStamp13[PADS];
#ifdef PLAT_HOST
static unsigned audible13,queueFull13,starves14;
#endif
static float declick[LANES], lastEcho[LANES];
#define LOOK14 32u
_Static_assert(APP_BLOCK % LOOK14 == 0,"limiter segments must fill the audio block");
static int32_t ahead[2 * LOOK14] PLAT_POOL;
static float prev_limit = 1.f, smoothed = 1.f;
static unsigned ahead_valid, hold17;
static float padGain17=3.9905246f;
#ifdef PLAT_HOST
#include <stdlib.h>
static int drop_test;
#endif
static volatile int bounce_t, bounce_id, bounce_n, bounce_max;
static int16_t *rec_dest;
static int rec_room;
void app_overload(void) {
    // Called by fm1-base above 90% render time. Reduce polyphony for the next 800 blocks.
    pressure_t = 800;
}
static void protect_t(int32_t *lr, unsigned n, float peak) {
    // One segment lookahead. Both endpoints of the ramp are safe for the block being emitted.
    // The computer monitor is mixed by fm1-base AFTER this limiter.
    // Leave room for it at full scale, including a full-level USB tap.
    float ceiling=G(PORT) ? .87f : fm_minf(.87f,.98f-.0033f*G(MON));
    float limit=peak>ceiling ? ceiling/peak : 1.f;
    // Hold attenuation over waveform troughs (about 18 ms at 44.1 kHz).
    if (limit<=smoothed && limit<1.f) hold17=25;
    else if (hold17) --hold17;
    float target = smoothed + (hold17 ? 0.f : .016f * (LOOK14 / (float)APP_BLOCK));
    if (target > prev_limit)
        target = prev_limit;
    if (target > limit)
        target = limit;
    float slope = (target - smoothed) / n;
    for (unsigned i = 0; i < n; i++) {
        float g = smoothed + slope * (i + 1);
        if (ahead_valid == 2)
            g = smoothed * ((n - 1 - i) / (float)n);
        for (unsigned j = 2 * i; j < 2 * i + 2; j++) {
            int32_t sample = lr[j];
            lr[j] = ahead_valid ? (int32_t)(ahead[j] * g) : 0;
            ahead[j] = sample;
        }
        if (bounce_t && (i & 1)) {
            int r = bounce_n;
            if (r < bounce_max)
                rec_dest[r++] = (int16_t)((lr[2 * i] + lr[2 * i + 1] + lr[2 * i - 2] + lr[2 * i - 1]) / 1024);
            bounce_n = r;
            if (r >= bounce_max)
                bounce_t = 0;
        }
    }
    smoothed = target;
    prev_limit = limit;
    ahead_valid = 1;
}

static void queue_pad(int src, int note, int vel, int id) {
    uint32_t w = qw;
    if (w-qr>=64) {
        // A missed release must not strand a gate. Leave one-shots, FX,
        // MIDI, the sequencer and USB preview running.
        if (!vel && (src==KEYSRC || src==ARPSRC || src>=PADSRC))
            gatePanic13=1;
#ifdef PLAT_HOST
        queueFull13++;
#endif
        return;
    }
    queue_t[w & 63].lane = id;
    queue_t[w & 63].src = src;
    queue_t[w & 63].note = note;
    queue_t[w & 63].vel = vel;
    qw = w + 1;
}
static void event_t(int src, int note, int vel) {
    queue_pad(src, note, vel, ID_T);
}
static float bound_t(float x);
#include "deck.inc"
static void reset11(void);
static void silence_t(void) {
    reset11();
    deck_reset();
    // Let the ISR finish the queued, already peak-checked block with a ramp.
    if (ahead_valid)
        ahead_valid = 2;
    else
        prev_limit = smoothed = 1.f;
    hold17=0;
    tail_cue = 0;
    for (int i = 0; i < NUMV; i++)
        voices[i].on = 0;
    qr = qw;
    for (int l = 0; l < LANES; l++)
        validdelay[l] = 0;
    for (int l = 0; l < LANES; l++)
        lp_t[l] = echo_t[l] = sum_t[l] = lastEcho[l] = declick[l] = 0;
    lane_mask = pad_mask = hold_mask = 0;
    voices_on = 0;
    playhead = -1;
}
void app_panic(void) {
    busy_t = 1;
    capture = bounce_t = 0;
    silence_t();
}
static void cut_t(VoiceT *v) {
    if (v->on) {
        declick[v->lane] += v->last;
        v->on = 0;
    }
}
static void takt_off(int source, int note, int hard) {
    for (int i = 0; i < NUMV; i++) {
        VoiceT *v = voices + i;
        if (!v->on || (source >= 0 && source != v->source) || (note >= 0 && note != v->note))
            continue;
        if (hard) {
            cut_t(v);
            continue;
        }
        if (v->held || (v->source >= PADSRC && v->mode == LOOP) || v->mode >= SHOT || v->stage >= 3)
            continue;
        // Even a very short press may arrive with its release in the
        // same audio block. Let a new gate start before releasing it.
        if (!v->stage && v->amp<.25f) { v->stage=4; continue; }
        v->stage = 3;
        v->release = v->amp / (44.1f * song.p[v->lane][REL]);
    }
}
// Process HOLD in the audio queue, ordered with pad attacks and releases.
// Only local Gate voices can latch. A released, stolen or choked voice never
// transfers its latch to another hit or to a MIDI or pattern voice.
static void latch_pads(unsigned pads) {
    for (unsigned j = 0; j < limit_t; j++) {
        VoiceT *v = voices + j;
        if (!v->on || v->source < PADSRC || v->mode != GATE || v->stage >= 3)
            continue;
        if (pads & BIT_T(v->pad))
            v->held = 1;
        else if (!pads && v->held) {
            v->held = 0;
            v->stage = 3;
            v->release = v->amp / (44.1f * song.p[v->lane][REL]);
        }
    }
}
#define Q(k) song.p[l][k]
static void fire_t(int source, int note, int vel, int id) {
    int l = LANE(id);
    const Clip *c = ramclip + id;
    if (!vel) {
        takt_off(source, note, source==CHOPSRC);
        return;
    }
    if (!c->len)
        return;
    int mode = song.mode[id];
    if (source==CHOPSRC) {
        takt_off(CHOPSRC,-1,1);
        mode=SHOT;
    }
    if (source==ROLLSRC && mode<SHOT) mode=SHOT;
    VoiceT *v = 0;
    for (unsigned i = 0; i < limit_t; i++) {
        VoiceT *old = voices + i;
        if (old->on && (source >= PADSRC || source==ROLLSRC) &&
            old->source >= PADSRC && old->pad == id && old->mode == LOOP) {
            cut_t(old);
            if (mode == LOOP) return;
        }
        if (old->on && ((song.group[id] && song.group[id] == song.group[old->pad]) ||
                        (source >= PADSRC && old->pad == id && old->held)))
            cut_t(old);
        if (!v || !old->on || (v->on && old->birth < v->birth))
            v = old;
    }
    int lo = c->len * song.start[id] / 100, hi = c->len * song.end[id] / 100;
    int padMidi = (source == 9 || source == 25) && IS_PADS && note >= 36 && note < 52;
    int pitch = padMidi || source==CHOPSRC ? 0 : note - Q(ROOT);
    if (source==CHOPSRC) {
        lo=((unsigned)note>>16)|((vel&256)<<8);
        hi=(note&65535)|((vel&512)<<7);
        vel&=127;
        if (hi>c->len || lo+256>hi) return;
    }
    if (mode == SLICE) {
        int slice = (note - 53) & 15;
        if (source == KEYSRC || source == ARPSRC || source == SEQSRC) {
            int k = note - 53 - 12 * G(OCT);
            for (int j = 0; j < 16; j++)
                if (whites[j] == k)
                    slice = j;
        }
        int width = hi - lo;
        hi = lo + width * (slice + 1) / 16;
        lo += width * slice / 16;
        pitch = 0;
    }
    if (hi - lo < 3)
        return;
    cut_t(v);
    v->last = 0;
    v->held = 0;
    v->pad = id;
    v->on = 1;
    v->birth = ++serial_t;
    v->lo = lo;
    v->hi = hi;
    v->source = source;
    v->gate = source==SEQSRC && tk.play ?
        audio_gate28(16*bar12(sq.current,tk.playingBar)+tk.step,id):0;
    v->note = note;
    v->lane = l;
    v->mode = (source == SEQSRC || source==PERFSRC) && mode < SHOT ? SHOT : mode;
    v->fraction = 0;
    v->pos = (float)(v->mode == BACK ? hi - 1 : lo);
    v->step = c->hz / 44100.0f * fm_exp2f(pitch / 12.0f);
    // Keep soft physical hits audible, preserving the transmitted velocity
    // and leaving incoming MIDI and the grid's dynamics untouched.
    if ((source==KEYSRC || source==ROLLSRC || source>=PADSRC) && vel<64) vel=(vel+64)/2;
    v->vel = vel / 127.0f;
    v->level=mix15.level[id]*(1.f/85.f);
    attackStamp13[id]=plat_ms();
#ifdef PLAT_HOST
    audible13++;
#endif
    v->amp = 0;
    v->stage = 0;
}
static float mod_wave(int wave, float x) {
    if (wave == 1)
        return 1 - 4 * fm_fabsf(x - .5f);
    if (wave == 2)
        return 2 * x - 1;
    if (wave == 3)
        return x < .5f ? 1 : -1;
    return fm_sinf(x * FM_TWO_PI);
}
static volatile unsigned offline24;
#include "clock.inc"
#include "live32.inc"
static void takt_midi(void) {
    uint32_t m;
    int port;
    if (plat_usb_lost())
        for (int i = 0; i < 16; i++)
            takt_off(i, -1, 1);
    while (plat_midi_in(&m, &port)) {
        int st = (m >> 8) & 255, ch = st & 15, type = st & 240, note = (m >> 16) & 127, vel = (m >> 24) & 127;
        int src = ch + (port == PORT_TRS ? 16 : 0);
        if (type == 128 || (type == 144 && !vel))
            takt_off(src, note, 0);
        if (type == 176 && (note == 120 || note == 123))
            takt_off(src, -1, 1);
        if (G(INPUT) == 3 || (G(INPUT) == 1 && port != PORT_USB) ||
            (G(INPUT) == 2 && port != PORT_TRS))
            continue;
        if (st>=0xf8) {
            if (!pr.open && !tk.loading) clock32(st,port);
            continue;
        }
        if (G(RX) && G(RX)!=ch+1) continue;
        if (type==176 && remote32.mode && !pr.open && !tk.loading) cc32(src,note,vel);
        if (type == 144 && vel) {
            int pad=ch==9 && note>=36 && note<52 && IS_PADS;
            int id=pad?note-36:ID_T;
            fire_t(src,note,vel,id);
            if ((tk.padRec || (tk.page==STEPS && sq.view==LIVE12 && tk.rec)) && ramclip[id].len)
                record12(id,pad?song.p[LANE(id)][ROOT]:note,vel);
            else if (tk.page==STEPS && tk.rec && !IS_PADS && sq.view==TR12 && note)
                key_record16(note,vel);
        }
    }
}
static float bound_t(float x) {
    return x > 1 ? 1 : x < -1 ? -1 : x;
}
// The second core writes only private stems and speculative state. A failed
// job can be recomputed from the original voice and phase without advancing twice.
static float attack[LANES], sustain[LANES], decay[LANES], pitch[LANES];
static float stems[NUMV + 1][APP_BLOCK] PLAT_POOL;
static volatile unsigned jobs_t;
static struct {
    unsigned ids[NUMV], split, count, phase, read, cue, hq;
    VoiceT next[NUMV];
} batch;
#include "pitch28.inc"
// Specialize the steady-state loop once per block. The default path
// has no filter bank lookup and no HQ branch inside the sample loop.
static inline __attribute__((always_inline)) void pitched28(
        VoiceT *v,const int16_t *data,float *dst,unsigned count,float increment,Kernel28 bank) {
    float pos=v->pos,correction=v->fraction;
    for (unsigned i=0;i<count;i++) {
        int k=(int)pos;
        float a=bank ? sample28(bank,data,pos,k,v->lo,v->hi)
                     : data[k]+(pos-k)*(data[k+1]-data[k]);
        dst[i]=a*v->amp*v->vel*v->level;
        float diff=increment-correction;
        float next=pos+diff;
        correction=(next-pos)-diff;
        pos=next;
    }
    v->last=dst[count-1];
    v->pos=pos;
    v->fraction=correction;
}
static void voice_block(VoiceT *v, float *dst, unsigned count) {
    int l = v->lane;
    const int16_t *data = ramclip[v->pad].data;
    float speed = v->step * pitch[l];
    static const float ratio[49]={
        0.2500000000f,0.2648657736f,0.2806155121f,0.2973017788f,0.3149802625f,0.3337099635f,0.3535533906f,
        0.3745767692f,0.3968502630f,0.4204482076f,0.4454493591f,0.4719371563f,0.5000000000f,0.5297315472f,
        0.5612310242f,0.5946035575f,0.6299605249f,0.6674199271f,0.7071067812f,0.7491535384f,0.7937005260f,
        0.8408964153f,0.8908987181f,0.9438743127f,1.0000000000f,1.0594630944f,1.1224620483f,1.1892071150f,
        1.2599210499f,1.3348398542f,1.4142135624f,1.4983070769f,1.5874010520f,1.6817928305f,1.7817974363f,
        1.8877486254f,2.0000000000f,2.1189261887f,2.2449240966f,2.3784142300f,2.5198420998f,2.6696797083f,
        2.8284271247f,2.9966141538f,3.1748021039f,3.3635856610f,3.5635948726f,3.7754972507f,4.0000000000f,
    };
    speed*=ratio[24+mix15.tune[v->pad]];
    float target=mix15.level[v->pad]*(1.f/85.f);
    float slope=(target==v->level) ? 0.f : (target-v->level)/count;
    const int reverse=v->mode==BACK, loop=v->mode==LOOP;
    const float increment=reverse?-speed:speed;
    Kernel28 bank=batch.hq && (speed!=1.f || v->fraction || (int)v->pos!=v->pos)
        ?kernel28(speed):0;
    const float fade=loop?fm_minf((v->hi-v->lo)*.08f,speed*32.f):speed*46.f;
    // Sustain in the interior of a clip: no gain, edge or envelope
    // transitions in this block. Guard both ends, including the second
    // interpolation sample. Two samples exceed the float ULP at CAP.
    if (v->stage==2 && target==v->level &&
        v->pos-v->lo>fade+2.f+(reverse ? speed*count : 0.f) &&
        v->hi-v->pos>fade+2.f+(reverse ? 0.f : speed*count)) {
        float pos=v->pos, correction=v->fraction;
        // Exact native-rate interior, including reverse playback. Keep
        // the gain multiply order identical to the interpolating path.
        if (speed==1.f && !correction && (int)pos==pos) {
            const int16_t *src=data+(int)pos;
            int step=reverse?-1:1;
            for (unsigned i=0;i<count;i++,src+=step)
                dst[i]=(*src)*v->amp*v->vel*v->level;
            v->last=dst[count-1];
            v->pos=pos+step*(int)count;
            return;
        }
        if (bank) pitched28(v,data,dst,count,increment,bank);
        else pitched28(v,data,dst,count,increment,0);
        return;
    }
    for (unsigned t = 0; t < count; t++) {
        if (!v->on) {
            dst[t] = 0;
            continue;
        }
        int k = (int)v->pos;
        int k1 = k + 1 < v->hi ? k + 1 : (v->mode == LOOP ? v->lo : k);
        float a=bank ? sample28(bank,data,v->pos,k,v->lo,v->hi)
                     : data[k] + (v->pos - k) * (data[k1] - data[k]);
        if (v->stage==4) {
            v->amp+=fm_maxf(attack[l],.00390625f);
            if (v->amp>=.25f) {
                v->stage=3;
                v->release=v->amp/(44.1f*Q(REL));
            }
        } else if (v->stage == 0) {
            v->amp += attack[l];
            if (v->amp >= 1) {
                v->amp = 1;
                v->stage = 1;
            }
        } else if (v->stage == 1) {
            v->amp -= decay[l];
            if (v->amp <= sustain[l]) {
                v->amp = sustain[l];
                v->stage = 2;
            }
        } else if (v->stage == 3) {
            v->amp -= v->release;
            if (v->amp <= 0) {
                v->on = 0;
                dst[t] = 0;
                continue;
            }
        }
        float edge = reverse ? v->pos-v->lo : v->hi-v->pos;
        if (edge<fade) a*=edge/fade;
        if (loop && v->pos-v->lo<fade) a*=(v->pos-v->lo)/fade;
        v->level+=slope;
        v->last = a * v->amp * v->vel * v->level;
        dst[t] = v->last;
        /* Compensate for fractional steps smaller than one float ULP near
           the end of long clips at low playback pitches. */
        float diff = increment - v->fraction;
        float next = v->pos + diff;
        v->fraction = (next - v->pos) - diff;
        v->pos = next;
        if (v->pos >= v->hi || v->pos < v->lo) {
            if (v->mode == LOOP) {
                float span = (float)(v->hi - v->lo);
                v->pos -= span;
                if (v->pos >= v->hi || v->pos < v->lo)
                    v->pos = (float)v->lo;
            } else
                v->on = 0;
        }
    }
    v->level=target;
}
static int cue_sample(int index) {
    if (index < 0 || (unsigned)index >= ear.limit)
        return 0;
    unsigned offset = 0;
    for (unsigned b = 0; b < ear.spans; b++) {
        if ((unsigned)index < ear.end[b])
            return ear.buf[b][index - offset];
        offset = ear.end[b];
    }
    return 0;
}
static void worker_t(uint32_t frames) {
    for (unsigned k = batch.split; k < batch.count; k++) {
        unsigned j = batch.ids[k];
        batch.next[j] = voices[j];
        voice_block(batch.next + j, stems[j], frames);
    }
    batch.cue = 0;
    if (!ear.playing)
        return;
    unsigned at = ear.read, phase = ear.phase;
    unsigned ready=ear.ready,limit=ear.limit;
    int looping=ear.loop28 && ready==limit && limit>=64;
    unsigned ramp=looping?clamp((int)ear.hz/1600,4,(int)limit/8):0;
    float inv=ramp?1.f/ramp:0;
    // Leave room for the right wing of the resampling filter. Do not
    // read pending USB data even if the drive stalls for an entire block.
    unsigned safe=ready==limit ? limit : ready>16 ? ready-16 : 0;
    for (unsigned t = 0; t < frames && at < safe; t++) {
        float x;
        if (ear.hz == 44100)
            x = cue_sample(at);
        else {
            unsigned bank = (phase * 128 + 22050) / 44100;
            const int16_t *coeff = fir_preview[ear.hz > 44100][bank];
            int total = 0;
            unsigned begin = 0;
            unsigned part = 0;
            while (part + 1 < ear.spans && at >= ear.end[part])
                begin = ear.end[part++];
            if (at >= begin + 15 && at + 16 < ear.end[part] && at + 16 < ear.limit) {
                const int16_t *src = ear.buf[part] + (at - begin - 15);
                for (int j = 0; j < 32; j++)
                    total += src[j] * coeff[j];
            } else {
                for (int j = 0; j < 32; j++)
                    total += cue_sample((int)at + j - 15) * coeff[j];
            }
            x = total * (1 / 16384.f);
        }
        float fade;
        if (looping) {
            // Short edge ramps preserve loop duration, even at 8 kHz.
            unsigned edge=at<limit-1-at?at:limit-1-at;
            fade=edge<ramp?edge*inv:1.f;
        } else {
            fade=at<24?at/24.f:1.f;
            if (limit-at<128) fade*=(limit-at)/128.f;
        }
        stems[NUMV][t] = x * fade;
        batch.cue = t + 1;
        phase += ear.hz;
        while (phase >= 44100) {
            phase -= 44100;
            at++;
        }
        // Keep the fractional accumulator on wrap. No whole-block gap
        // and no tempo drift at rates other than 44.1 kHz.
        if (looping && at>=limit) at-=limit;
    }
    batch.read = at;
    batch.phase = phase;
}
#include "mfx.inc"
static void render24(int32_t *lr, uint32_t n, uint32_t master) {
    const int32_t *in = plat_usb_audio_in();
    if (busy_t && !offline24) {
        silence_t();
        if (capture && in) {
            int r = recorded;
            for (unsigned i = 0; i + 1 < n && r < rec_room; i += 2) {
                int32_t v = in[2 * i] + in[2 * i + 1] + in[2 * i + 2] + in[2 * i + 3];
                rec_dest[r++] = (int16_t)(v / 1024);
            }
            recorded = r;
            if (r == rec_room)
                capture = 0;
        }
        uint32_t m;
        while (plat_midi_in(&m, 0)) {
        }
        for (unsigned i = 0; i < n; i++) {
            if (ahead_valid && i<LOOK14) {
                float fade=smoothed*((LOOK14-1-i)/(float)LOOK14);
                lr[2*i]=(int32_t)(ahead[2*i]*fade);
                lr[2*i+1]=(int32_t)(ahead[2*i+1]*fade);
            } else lr[2*i]=lr[2*i+1]=0;
        }
        ahead_valid = 0;
        return;
    }
    unsigned budget = pressure_t ? 4 : NUMV;
    if (pressure_t)
        pressure_t--;
    if (budget<limit_t) {
        // Allocation can put the *only* active voice in slot 5. The
        // emergency limit is a count, never a list of slots to discard.
        unsigned live=0;
        for (unsigned j=0;j<limit_t;j++) live+=!!voices[j].on;
        while (live>budget) {
            VoiceT *old=0;
            for (unsigned j=0;j<limit_t;j++) {
                VoiceT *v=voices+j;
                if (v->on && (!old || (int32_t)(v->birth-old->birth)<0)) old=v;
            }
            if (!old) break;
            cut_t(old);
            live--;
        }
        // Preserve summation order and phase, including HOLD and Gate.
        unsigned dst=0;
        for (unsigned j=0;j<limit_t;j++) if (voices[j].on) {
            if (dst!=j) { voices[dst]=voices[j]; voices[j].on=0; }
            dst++;
        }
    }
    limit_t = budget;
    if (flush_t) {
        silence_t();
        flush_t = 0;
    }
    // Give repeated attacks on the same pad distinct block boundaries
    // when several taps arrived during one display transfer.
    unsigned started=0;
    while (qr != qw) {
        unsigned x = qr & 63;
        if (queue_t[x].src>=PERFSRC && queue_t[x].vel) {
            unsigned bit=BIT_T(queue_t[x].lane);
            if (started&bit) break;
            started|=bit;
        }
        if (queue_t[x].src == DJSRC)
            deck_event(queue_t[x].note, queue_t[x].lane, queue_t[x].vel);
        else if (queue_t[x].src == HOLDSRC)
            latch_pads(queue_t[x].note);
        else
            fire_t(queue_t[x].src, queue_t[x].note, queue_t[x].vel, queue_t[x].lane);
        qr++;
    }
    if (gatePanic13 && qr==qw) {
        gatePanic13=0;
        takt_off(KEYSRC,-1,0);
        takt_off(ARPSRC,-1,0);
        for (int id=0;id<PADS;id++) takt_off(PADSRC+id,-1,0);
    }
    if (!offline24) takt_midi();
    if (reset_seq) {
        takt_off(SEQSRC, -1, 1);
        beat_t = 0;
        // last is also the read head of a frozen DJ loop and the
        // vocoder oscillator. Only restart transport-relative phases.
        if (fxu.id==X_SLICE || fxu.id==X_BPM) fxu.offset=0;
        if (fxu.id==X_SCATTER) {fxu.last=0;fxu.cnt=0;}
        if (fxu.id==X_DOWN || fxu.id==X_COIL || fxu.id==X_STOP)
            fxu.offset=fxu.last=0;
        reset_seq = 0;
    }
    // Phase is in BPM units per output sample. One sixteenth is 15 * Fs units.
    float peak = 0;
    // Take one snapshot for both cores, including any job retry.
    // Always use the requested mode for offline printing.
    batch.hq=hq28() && (offline24 || budget==NUMV);
    float padTarget=2.f*gain17(0);
    float previewGain = gain17(1) * master * song.previewGain * (.005625f / (32768.f * 4096.f));

    float tone[LANES], gain[LANES], drive[LANES], feedback[LANES], wet[LANES], pan[LANES];
    unsigned lag[LANES];
    float deltaTone[LANES],deltaDrive[LANES];
    unsigned shift = rack_t.id ? 3 : 2;
    unsigned taps = 16384u >> shift, skip = (1u<<shift)-1;
    float vol11 = master * (1.f/4096.f), inv11 = master ? 4096.f / master : 0;
    for (int l = 0; l < LANES; l++) {
        attack[l] = 1 / (44.1f * Q(ATT));
        sustain[l] = .01f * Q(SUS);
        decay[l] = (1 - sustain[l]) / (44.1f * Q(DEC));
        drive[l] = tk.fxOff ? 0 : .045f * Q(HEAT);
        feedback[l] = .01f * Q(FEED);
        wet[l] = tk.fxOff ? 0 : .01f * Q(ECHO);
        if (!wet[l]) {
            validdelay[l] = 0;
            sum_t[l] = lastEcho[l] = echo_t[l] = 0;
        }
        gain[l] = master * (.0037f / 4096.0f) * 85;
        lag[l] = (unsigned)((shift==2?11.025f:5.5125f) * Q(TIME));
        float mod = Q(DEPTH) ? mod_wave(Q(SHAPE), lfo_t[l]) * Q(DEPTH) * .01f : 0;
        lfo_t[l] += Q(RATE) * n * (.1f / 44100.f);
        if (lfo_t[l] >= 1)
            lfo_t[l] -= 1;
        pitch[l] = Q(DEST)==0 && mod ? fm_exp2f(mod*.125f) : 1.f;
        tone[l] = .002f + .96f * Q(TONE) * Q(TONE) * .0001f;
        if (Q(DEST) == 2)
            tone[l] *= 1 - .48f * (.01f * Q(DEPTH) - mod);
        // Interpolate manual changes from the previous callback, not
        // from the previous sequencer fragment. Preserve the LFO waveform.
        int ramp=lastTone32[l] && (lp_t[l] || (lane_mask&BIT_T(l)));
        deltaTone[l]=ramp && !(Q(DEPTH) && Q(DEST)==2) ? (lastTone32[l]-tone[l])/n : 0;
        deltaDrive[l]=ramp ? (lastDrive32[l]-drive[l])/n : 0;
        lastTone32[l]=tone[l];
        lastDrive32[l]=drive[l];
        if (Q(DEST) == 1)
            gain[l] *= 1 - .5f * (.01f * Q(DEPTH) - mod);
        pan[l] = bound_t(Q(WIDTH) * .02f + (Q(DEST) == 3 ? mod : 0));
        if (song.mute & BIT_T(l))
            gain[l] = 0;
    }
    unsigned base = 0;
    while (base < n) {
        unsigned frames=performance15(n-base);
        begin11();
        unsigned count = 0;
        for (unsigned j = 0; j < limit_t; j++)
            if (voices[j].on)
                batch.ids[count++] = j;
        batch.count = count;
        batch.split = (count + (ear.playing ? 1 : 0) + 1) / 2;
        if (batch.split > count)
            batch.split = count;
        batch.cue = 0;
        int needs_job = ear.playing || count > batch.split;
        int parallel = !offline24 && needs_job && frames >= 16 && plat_cpu2_on() && plat_cpu2_run(worker_t, frames);
        for (unsigned k = 0; k < batch.split; k++) {
            unsigned j = batch.ids[k];
            voice_block(voices + j, stems[j], frames);
        }
        int dj_lane = deck_block(frames);
        if (needs_job) {
            int dropped = !parallel || plat_cpu2_wait() != 0;
#ifdef PLAT_HOST
            if (drop_test)
                dropped = 1;
#endif
            if (dropped)
                worker_t(frames);
            else {
                jobs_t++;
            }
            for (unsigned k = batch.split; k < count; k++) {
                unsigned j = batch.ids[k];
                voices[j] = batch.next[j];
            }
            if (ear.playing) {
                ear.read = batch.read;
                ear.phase = batch.phase;
                if (ear.read >= ear.limit || batch.cue<frames) {
#ifdef PLAT_HOST
                    if (ear.read<ear.limit) starves14++;
#endif
                    // A late drive gets a single rebuffer until EOF.
                    ear.playing=ear.loop28=0;
                }
            }
        }
        // Eliminate idle lanes outside the sample loop. Keep filter,
        // voice-steal and delay tails even after the last note ends.
        unsigned lanes=0,active[LANES],used=0;
        for (unsigned j=0;j<count;j++) used|=BIT_T(voices[batch.ids[j]].lane);
        if (dj_lane>=0) used|=BIT_T(dj_lane);
        for (int l=0;l<LANES;l++) {
            if ((used&BIT_T(l)) || lp_t[l] || wet[l] || declick[l]) active[lanes++]=l;
            else gain_t[l]=gain[l];
        }
        int on_bus=fxu.id && fxu.mask && (fxu.active || fxu.age || fxu.factor);
        int send=on_bus || (rack_t.parallel && rack_t.id);
        float punchTarget=tk.fxOff ? 0.f : punch32.depth*.01f;
        int punchOn=punchTarget || punch32.mix;
        int effects=on_bus || postMask32 || tailL || tailR;
        for (unsigned i = 0; i < frames; i++) {
            float x[LANES] = {0};
            for (unsigned k = 0; k < count; k++) {
                unsigned j = batch.ids[k];
                x[voices[j].lane] += stems[j][i];
            }
            if (dj_lane >= 0)
                x[dj_lane] += deck_samples[i];
            if (i < batch.cue) {
                tail_cue = stems[NUMV][i];
            } else if (fm_fabsf(tail_cue) > .5f)
                tail_cue *= .975f;
            else
                tail_cue = 0;
            cue_level += .012f * (previewGain - cue_level);
            float left = 0, right = 0, sendL=0, sendR=0;
            for (unsigned j=0;j<lanes;j++) {
                int l=active[j];
                if (declick[l] != 0) {
                    x[l] += declick[l];
                    declick[l] *= .92f;
                    if (fm_fabsf(declick[l]) < .5f)
                        declick[l] = 0;
                }
                if (!x[l] && !lp_t[l] && !wet[l]) {
                    // There is nothing to ramp. Never carry the previous level
                    // across silence into the attack of a muted or zero-level pad.
                    gain_t[l] = gain[l];
                    continue;
                }
                float left32=(float)(n-1-base-i);
                float pole=tone[l]+left32*deltaTone[l];
                float heat=drive[l]+left32*deltaDrive[l];
                lp_t[l] += pole * (x[l] * (1 / 32768.f) - lp_t[l]);
                if (fm_fabsf(lp_t[l]) < 1.e-8f)
                    lp_t[l] = 0;
                float y = lp_t[l];
                // Fully linear at zero drive.
                if (heat > 0)
                    y = y * (1 + heat) / (1 + fm_fabsf(y) * heat);
                if (wet[l] > 0)
                    sum_t[l] += y;
                if (wet[l] && (delaypos & skip) == skip) {
                    unsigned p = delaypos >> shift;
                    int16_t *line=delay_t+l*taps;
                    lastEcho[l] = echo_t[l];
                    echo_t[l] = validdelay[l] >= lag[l] ? line[(p - lag[l]) & (taps-1)] * (1 / 32768.f) : 0;
                    line[p] = (int16_t)(bound_t(sum_t[l] * (shift==2?.25f:.125f) + echo_t[l] * feedback[l]) * 32767);
                    sum_t[l] = 0;
                    if (validdelay[l] < taps)
                        validdelay[l]++;
                }
                float echo = wet[l] ? lastEcho[l] + (echo_t[l] - lastEcho[l]) * (((delaypos + 1) & skip) * (shift==2?.25f:.125f)) : 0;
                gain_t[l] += .003f * (gain[l] - gain_t[l]);
                float out = (y + wet[l] * echo) * gain_t[l];
                float dl=out * (pan[l] > 0 ? 1 - pan[l] : 1);
                float dr=out * (pan[l] < 0 ? 1 + pan[l] : 1);
                left+=dl; right+=dr;
                if (send && (fxu.mask & BIT_T(l))) {
                    sendL+=dl; sendR+=dr;
                }
            }
            if (effects) bus11(&left,&right,sendL,sendR,vol11,inv11);
            if (punchOn) transient32(&left,&right,punchTarget);
            // Smooth trim changes after FX, before the independent click and cue.
            padGain17+=.012f*(padTarget-padGain17);
            left*=padGain17;
            right*=padGain17;
            if (!offline24 && sq.clickLeft && tk.play) {
                float click=click12()*vol11;
                left+=click; right+=click;
            }
            left+=tail_cue*cue_level;
            right+=tail_cue*cue_level;
            delaypos = (delaypos + 1) & 16383;

            if (fm_fabsf(left) > peak)
                peak = fm_fabsf(left);
            if (fm_fabsf(right) > peak)
                peak = fm_fabsf(right);
            lr[2 * (base + i)] = (int32_t)(left * 8350000.f);
            lr[2 * (base + i) + 1] = (int32_t)(right * 8350000.f);
            unsigned end=base+i+1;
            if (!(end % LOOK14)) {
                protect_t(lr+2*(end-LOOK14),LOOK14,peak);
                peak=0;
            }
        }
        base += frames;
    }

    if (tk.sound28.open && !offline24) measure28(lr,n);
    // A gain ramp towards zero otherwise stalls in subnormal floats.
    // Once per 128 frames is early enough even for the 0.012 cue ramp.
    trimStates32();
    if (cue_level < 1.e-25f) cue_level=0;
    for (int l=0;l<LANES;l++)
        if (gain_t[l] < 1.e-25f) gain_t[l]=0;
    unsigned mask = 0, active_pads = 0, latched = 0;
    int active = 0, head = -1;
    unsigned latest = 0;
    for (int j = 0; j < NUMV; j++)
        if (voices[j].on) {
            active++;
            mask |= BIT_T(voices[j].lane);
            active_pads |= BIT_T(voices[j].pad);
            if (voices[j].held)
                latched |= BIT_T(voices[j].pad);
            if (voices[j].pad == ID_T && voices[j].birth > latest) {
                latest = voices[j].birth;
                head = (int)voices[j].pos;
            }
        }
    lane_mask = mask;
    pad_mask = active_pads;
    hold_mask = latched;
    voices_on = active;
    playhead = head;
}

void app_render(int32_t *lr,uint32_t n,uint32_t master) {
    if (offline24) {
        for (unsigned i=0;i<2*n;i++) lr[i]=0;
        uint32_t m;
        while (plat_midi_in(&m,0)) {}
        return;
    }
    render24(lr,n,master);
}
#undef Q
