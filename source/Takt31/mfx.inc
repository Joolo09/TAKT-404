/* SPDX-License-Identifier: MPL-2.0
 * Original bus processors. Only the audio callback advances this state.
 * Pool layout with a bus selected: 4 x 2048 track taps + 8192 bus taps.
 * The track tap clock changes from Fs/4 to Fs/8, keeping the time range.
 * Valid lengths avoid clearing 32 KiB inside the interrupt. */
#define FXN 8192u
#define FXMASK 8191u
#define FXMEM (delay_t + FXN)
typedef struct {
    unsigned id, mask, pos, fill, sub, cycle, seed, cnt, crossing, frozen, age;
    float z[28], a,b,c, mix, target, phase, speed, env, rate, period, len, pitch, ratio, freq;
    float accum, feedback, noise, last, last2, offset, follow, left, right, ramp;
    float q[4];
    int safe, factor, locked, active, beat, step;
    float cut, tick, window, filter[3];
    int useOsc, useEnv;
} FxUnit;
static FxUnit fxu;
static float tailL, tailR;
static inline float sat11(float x) { return x / (1.f + fm_fabsf(x)); }
// Fast poles can decay into subnormal values inside a single block.
static inline float quiet32(float x) {return fm_fabsf(x)<1.e-22f ? 0.f : x;}
static inline float smooth11(float *p, float x, float rate) {
    return *p = quiet32(*p + rate * (x - *p));
}
static inline float osc11(float *phase, float inc) {
    float p = *phase + inc;
    if (p >= 1.f) p -= 1.f;
    if (p < 0.f) p += 1.f;
    *phase = p;
    // Bipolar parabolic oscillator, continuous at wrap.
    float x = 2.f*p-1.f;
    return 4.f*x*(1.f-fm_fabsf(x));
}
static inline float tap11(unsigned ago) {
    return ago && ago <= fxu.fill ? FXMEM[(fxu.pos-ago)&FXMASK]*(1.f/32768.f) : 0.f;
}
static inline float read11(float ago) {
    ago = fm_clampf(ago,1.f,8190.f);
    unsigned i = (unsigned)ago;
    float a = tap11(i);
    return a + (tap11(i+1)-a)*(ago-i);
}
static inline void push11(float x) {
    FXMEM[fxu.pos] = (int16_t)(32767.f * bound_t(x));
    fxu.pos = (fxu.pos+1) & FXMASK;
    if (fxu.fill < FXN) fxu.fill++;
}
static inline float rnd11(void) {
    fxu.seed = 1664525u*fxu.seed + 1013904223u;
    return (int32_t)fxu.seed * (1.f/2147483648.f);
}
// Topology-preserving state-variable filter. k is damping, not Q.
static inline float sv11(float *s,float x,float g,float k,int band) {
    float b = (s[0] + g*(x-s[1])) / (1.f + g*(g+k));
    float l = s[1] + g*b;
    s[0] = quiet32(2*b-s[0]);
    s[1] = quiet32(2*l-s[1]);
    return band ? b : l;
}
static inline float shifter11(float *phase,float ratio,float size) {
    float p=*phase+(1.f-ratio)/size;
    if (p>=1) p-=1;
    if (p<0) p+=1;
    *phase=p;
    float v = p<.5f ? p+.5f : p-.5f;
    float w = fm_fabsf(2*p-1);
    return read11(3+p*size)*(1-w)+read11(3+v*size)*w;
}
#include "post.inc"
static void reset11(void) {
    punch32.fast=punch32.slow=punch32.mix=0;
    __builtin_memset(post11,0,sizeof post11);
    fxu=(FxUnit){0};
    tailL=tailR=0;
}
static const unsigned div11[] = {32,16,8,4,2,1};
static const char *const grid11[] = {"1/32","1/16","1/8","1/4","1/2","1/1"};
static int grid_index(int value) { return (value+10)/20; }
// Multiples of 1/192 bar. T is a triplet and D is a dotted value.
static const uint8_t sync_ticks[] = {6,8,9,12,16,18,24,32,36,48,64,72,96,128,144,192};
static const char *const sync_names[] = {"1/32","1/16T","1/32D","1/16","1/8T","1/16D",
    "1/8","1/4T","1/8D","1/4","1/2T","1/4D","1/2","1/1T","1/2D","1/1"};
static int index11(int value,int last) { return (value*last+50)/100; }
static void history11(int factor) {
    if (fxu.factor==factor) return;
    fxu.pos=fxu.fill=fxu.sub=fxu.cycle=0;
    fxu.locked=0;
    fxu.accum=fxu.last=0;
    fxu.factor=factor;
}
static void begin11(void) {
    int id=rack_t.id, mask=rack_t.mask;
    if (id != (int)fxu.id || mask != (int)fxu.mask) {
        tailL+=fxu.left;
        tailR+=fxu.right;
        if (!!id != !!fxu.id) {
            for (int l=0;l<4;l++) {
                validdelay[l]=0;
                lastEcho[l]=echo_t[l]=sum_t[l]=0;
            }
        }
        fxu=(FxUnit){.id=id,.mask=mask,.seed=404311u,.step=-1};
    }
    start_post11();
    fxu.active=id && mask && !tk.fxOff && (rack_t.on != (tk.fxGrab && !tk.bus));
    fxu.safe=rack_t.safe;
    if (!id) return;
    // Keep a rolling pre-trigger history for performance loop effects.
    // Other bypassed processors can sleep after their dry fade. Invalidate
    // old taps once so the next activation never replays frozen audio.
    if (!fxu.active && !fxu.mix && fxu.cut<.00001f && id!=X_DJ && id!=X_BPM &&
        id!=X_SCATTER && id!=X_DOWN && id!=X_COIL && id!=X_STOP) {
        if (fxu.age) fxu=(FxUnit){.id=id,.mask=mask,.seed=404311u,.step=-1};
        return;
    }
    const uint8_t *v=rack_t.knob[id];
    if (tk.play && !tk.motionRec && rack_t.motion==id && rack_t.steps) {
        // Hold the most recent snapshot until the next event, including wrap.
        int step=tk.step;
        for (int j=0;j<G(LENGTH);j++) {
            if (rack_t.steps&BIT_T(step)) { v=rack_t.moves[step]; break; }
            if (--step<0) step=G(LENGTH)-1;
        }
    }
    float *q=fxu.q;
    for (int i=0;i<4;i++) {
        float target=v[i]*.01f;
        q[i] += (target-q[i])*(fxu.age ? .32f : 1.f);
        if (q[i]<1.e-8f) q[i]=0;
    }
    if (id==X_FILTER && !fxu.age)
        for (int j=0;j<3;j++) fxu.filter[j]=q[j];
    fxu.a=q[0]; fxu.b=q[1]; fxu.c=q[2];
    fxu.target=fxu.active ? q[3] : 0;
    // State is reinitialised on program changes. No other user of phase/env.
    fxu.useOsc=id==X_SUPER || id==X_WAH || id==X_TAPE || id==X_RADIO ||
        id==X_WAVE || id==X_CHORUS || id==X_ENSEMBLE || id==X_FLANGE ||
        id==X_PHASE || id==X_TREM || id==X_COIL;
    fxu.useEnv=id==X_WAH || id==X_AUTO || id==X_NOISE || id==X_RADIO ||
        id==X_VINYL || id==X_CASS || id==X_SX || id==X_COMP || id==X_RING ||
        id==X_SUB || id==X_DJ || id==X_BPM || id==X_STOP;
    fxu.period=10584000.f/G(BPM);
    fxu.len=fxu.period/div11[grid_index(v[0])];
    fxu.rate=div11[grid_index(v[1])]/fxu.period;
    fxu.speed=(.08f+9.f*q[1]*q[1])/44100.f;
    if (!fxu.factor) fxu.factor=1;
    fxu.beat=index11(v[0],31);
    if (id==X_SYNC || id==X_SPACE || id==X_GLIDE || id==X_TAPE || id==X_SIDE) {
        if (id==X_SYNC || id==X_SPACE)
            fxu.len=(fxu.period/192.f)*sync_ticks[index11(v[0],15)];
        if (id==X_GLIDE || id==X_SIDE) fxu.len=44.1f*(8.f+1190.f*q[0]);
        if (id==X_TAPE) fxu.len=44.1f*(42.f+618.f*(1-q[0]));
        int factor=id==X_TAPE ? 4 : id==X_GLIDE || id==X_SIDE ? 8 :
            fxu.len<8100?1:fxu.len<16200?2:fxu.len<32400?4:fxu.len<64800?8:1+(int)(fxu.len/8186.f);
        if (factor!=fxu.factor) fxu.follow=fxu.len;
        history11(factor);
        if (!fxu.age) fxu.follow=fxu.len;
    }
    if (id==X_DJ) {
        fxu.factor=2;
        fxu.len=44.1f*(230.f-218.f*q[0]);
    }
    if (id==X_BPM) history11(fxu.len<32740 ? 4 : 1+(int)(fxu.len/8186.f));
    if (id==X_SCATTER || id==X_DOWN || id==X_COIL || id==X_STOP)
        fxu.factor=4;
    if (id==X_DJ || id==X_BPM) {
        fxu.tick=1.f/fxu.period;
        fxu.window=fm_minf(8188.f,fxu.len/fxu.factor);
    } else if (id==X_DOWN || id==X_COIL || id==X_STOP) {
        float duration=id==X_COIL ? 2000+26000*(1-fxu.b) : fm_minf(30000.f,1.f/fxu.rate);
        fxu.tick=1.f/duration;
    }
    if (id==X_PITCH || id==X_DUAL || id==X_AUTO || id==X_VOICE) {
        float semi = (v[0]-50)*(id==X_PITCH ? .48f : .24f);
        if (id==X_VOICE) semi*=.65f;
        if (id==X_AUTO && fxu.freq>60) {
            float note=12.f*fm_log2f(fxu.freq/440.f);
            semi+=q[2]*(fm_floorf(note+.5f)-note);
        }
        if (id==X_DUAL) semi=fm_floorf(semi+.5f);
        fxu.pitch=fm_exp2f(semi/12.f);
        fxu.ratio=fm_exp2f(fm_floorf((v[1]-50)*.24f+.5f)/12.f);
    }
    if (id==X_RESO || id==X_HYPER || id==X_VOC) {
        fxu.freq=65.4064f*fm_exp2f(fm_floorf(36*q[0]+.5f)/12.f);
        fxu.len=44100.f/fxu.freq;
    }
    if (id==X_BIT || id==X_LOFI)
        fxu.ratio=(float)(1u << (3+(id==X_BIT ? v[1] : v[2])*12/100));
    if (id==X_RADIO || id==X_VINYL || id==X_SX || id==X_CASS || id==X_NOISE)
        fxu.noise=rnd11();
}
static float echoes11(float x,float mod) {
    FxUnit *u=&fxu;
    float t=u->id==X_GLIDE ? .00004f+.004f*(1-u->c)*(1-u->c) : .001f;
    float lag=smooth11(&u->follow,u->len,t);
    if (u->id==X_TAPE) lag+=mod*90*u->c;
    int fac=u->factor;
    float v=read11((lag-u->sub)/fac);
    if (u->id==X_SPACE)
        v=.6f*v+.25f*read11(lag*.72f/fac)+.15f*read11(lag*.43f/fac);
    if (u->id==X_TAPE) v=.76f*v+.24f*read11(lag*.5f/fac);
    float tone=u->id==X_TAPE || u->id==X_SPACE ? 1-u->c : u->c;
    float fb=smooth11(&u->z[0],v,.015f+.8f*tone*tone);
    if (u->id==X_TAPE) fb=1.1f*sat11(1.05f*fb);
    u->accum+=x+fb*u->b*(u->safe?.77f:.95f);
    if (++u->sub==(unsigned)fac) {
        push11(u->accum/fac);
        u->accum=0; u->sub=0;
    }
    return fb;
}
// Four mutually coupled delay lines with a normalized Hadamard matrix.
// All reads are restricted to initialized cells of the current program.
static float line11(float delay, unsigned line) {
    unsigned i=(unsigned)delay;
    float x=tap11(i*4-line);
    return x+(tap11(i*4+4-line)-x)*(delay-i);
}
static float room11(float x,float mod,float *side) {
    FxUnit *u=&fxu;
    float *z=u->z;
    float size=.53f+.46f*(u->id==X_WAVE ? .76f : u->c);
    float time=u->id==X_WAVE ? u->b : u->a;
    float damp=.04f+.79f*(u->id==X_WAVE ? u->c : u->b);
    float w=u->id==X_WAVE ? mod*36*u->a : 0;
    float a=smooth11(z,line11(1051*size+w,0),damp);
    float b=smooth11(z+1,line11(1291*size-w,1),damp);
    float c=smooth11(z+2,line11(1559*size+w,2),damp);
    float d=smooth11(z+3,line11(1999*size-w,3),damp);
    float fb=.14f+.323f*time;
    x*=.46f;
    push11(x+fb*(a+b+c+d)); push11(x+fb*(a-b+c-d));
    push11(x+fb*(a+b-c-d)); push11(-x+fb*(a-b-c+d));
    *side=.3f*(a-b+c-d);
    return .57f*(a+b+c+d);
}
// Decimate only the history used by long repeats. Frozen loops stop writing.
static float loop11(float x,float mod) {
    FxUnit *u=&fxu;
    int id=u->id;
    float a=u->a,b=u->b,c=u->c;
    float out=x;
    unsigned fac=u->factor;
    if (id==X_DJ || id==X_BPM) {
        int timing=(int)(b*8+.5f);
        int gate=u->active && c>=.5f;
        if (id==X_BPM && timing) gate=gate && ((int)(u->offset*8)==timing-1);
        u->offset+=u->tick;
        if (u->offset>=1) u->offset-=1;
        float size=u->window;
        if (!gate) u->locked=0;
        // An armed loop must collect audio after silence before freezing.
        if (!u->locked) {
            if (u->env>.0003f && u->cycle<FXN*fac) u->cycle++;
            if (u->env<.00005f) u->cycle=0;
        }
        if (gate && !u->locked && u->fill>=size+2 && u->cycle>=size*fac) {
            u->locked=1;
            u->frozen=(unsigned)size;
            u->last=0;
        }
        if (u->locked) {
            float speed=id==X_BPM ? 1.f : 2.f*b-1.f;
            size=fm_minf(size,(float)u->fill-2);
            if (u->last>=size) u->last=0;
            if (u->last<0) u->last+=size;
            float edge=fm_minf(u->last,size-u->last);
            float gain=fm_minf(1,edge*.055f);
            out=read11(1+size-u->last)*gain;
            u->last+=speed/fac;
            return fm_fabsf(speed)<.009f ? 0 : out;
        }
    } else if (id==X_SCATTER) {
        float step=fm_minf(1980.f,u->period/(fac*(c>=.5f ? 16.f : 8.f)));
        int type=(int)(9*a+.5f)+1;
        int n=(int)(u->cnt++/step/fac)&7;
        unsigned back=(type*(n+1)+(n>>1))%3;
        float t=u->last;
        float pos=(type&1) && (n&1) ? t : 1-t;
        float v=read11(1+(back+pos)*step);
        float gate=fm_clampf((1.f-t-.32f*b*(n%3==0))*40,0,1)*fm_minf(1,t*40);
        out=u->fill<step ? x : x*(1-b)+b*v*gate;
        u->last+=1.f/(step*fac);
        if (u->last>=1) u->last-=1;
    } else {
        if (id!=X_STOP || u->active) u->offset+=u->tick;
        if (id==X_STOP && (!u->active || u->env<.00005f)) u->offset=0;
        if (u->offset>=1) {
            if (id==X_STOP) u->offset=1;
            else u->offset-=1;
        }
        float t=u->offset, slow=id==X_COIL ? .5f+.5f*mod : t;
        if (t<.001f) u->last=0;
        u->last=fm_minf(8190.f,u->last+slow*a/fac);
        float y=read11(1+u->last);
        if (id==X_DOWN) out=smooth11(&u->z[0],y,.97f-.96f*c);
        else out=sv11(u->z,y,.02f+.62f*(1-slow),1.25f-1.08f*c,0);
        if (id==X_STOP) out*=1-a*t;
        else out*=fm_minf(1,fm_minf(t,1-t)*80);
    }
    u->accum+=x;
    if (++u->sub==fac) {
        push11(u->accum/fac);
        u->sub=0; u->accum=0;
    }
    return out;
}
static float voice11(float x) {
    FxUnit *u=&fxu;
    // Five analysis and synthesis bands with a shared saw/pulse carrier.
    float p=u->last+u->freq/44100.f;
    u->last=p>=1 ? p-1 : p;
    float carrier=(2*p-1)*(1-u->c)+(p<.5f?1.f:-1.f)*u->c;
    float sum=0, g=.018f;
    for (int i=0;i<5;i++,g*=2.26f) {
        float *s=u->z+5*i;
        float band=sv11(s,x,g,.69f,1);
        float env=smooth11(s+4,fm_fabsf(band),fm_fabsf(band)>s[4] ? .025f : .0016f);
        sum+=env*sv11(s+2,carrier,g*(.63f+u->b*.86f),.65f,1);
    }
    return sum*1.6f;
}
static float effect11(float x,float *side) {
    FxUnit *u=&fxu;
    float *z=u->z;
    float a=u->a,b=u->b,c=u->c;
    int id=u->id;
    float mod=u->useOsc ? osc11(&u->phase,u->speed) : 0;
    float ax=fm_fabsf(x);
    float env=u->useEnv ? smooth11(&u->env,ax,ax>u->env ? (id==X_COMP ? .001f+.11f*(1-b)*(1-b) : .016f) : .00042f) : 0;
    float signal=fm_minf(1,env*50);
    float k=u->safe ? .78f : 1.f;
    float r,s,y;
    switch(id) {
    case X_FILTER: case X_SUPER: case X_WAH: {
        if (id==X_FILTER) {
            a=smooth11(u->filter,a,.035f);
            b=smooth11(u->filter+1,b,.035f);
            c=smooth11(u->filter+2,c,.035f);
        }
        float f=a, res=b;
        if (id==X_SUPER) { f+=.45f*c*mod; res=.43f; }
        if (id==X_WAH) { f=.1f+b*.49f+a*fm_minf(.55f,env*2.7f)+.06f*mod; res=c; }
        f=fm_clampf(f,0,1);
        float g=.002f+1.23f*f*f*f;
        y=sv11(z,x,g,1.52f-1.42f*res*k,id==X_WAH);
        if (id==X_SUPER) return sv11(z+2,y,g,1.15f,0);
        if (id==X_WAH) return .68f*y;
        return y*(1+5*c)/(1+7*c*fm_fabsf(y));
    }
    case X_PITCH: case X_DUAL: case X_OCT: case X_VOICE: case X_AUTO: {
        if (id==X_AUTO) {
            if (++u->crossing>1000) u->crossing=1000;
            if (z[7]<0 && x>=0 && env>.002f) {
                if (u->crossing>=44 && u->crossing<700) {
                    float hz=44100.f/u->crossing;
                    if (u->freq==0) u->freq=hz;
                    else u->freq+=.23f*(hz-u->freq);
                }
                u->crossing=0;
            }
            z[7]=x;
        }
        push11(x+u->feedback);
        if (id==X_OCT)
            return c*x+a*shifter11(z,.25f,2760)+b*shifter11(z+1,.5f,1840);
        y=shifter11(z,u->pitch,id==X_PITCH?480+2720*c:1650);
        if (id==X_DUAL) return y*(1-c)+c*shifter11(z+1,u->ratio,1910);
        if (id==X_PITCH) { u->feedback=y*b*.83f*k; return y; }
        float form=id==X_VOICE?a:b;
        r=sv11(z+2,y,.024f+.22f*form*form,.48f,1);
        s=sv11(z+4,y,.091f+.24f*form,.59f,1);
        y=.48f*y+.62f*r+.4f*s;
        return id==X_VOICE ? b*y+c*x : y;
    }
    case X_SYNC: case X_TAPE: case X_SPACE: case X_GLIDE:
        return echoes11(x,mod);
    case X_SIDE: {
        // The pad store is mono. A side-only send is silent at centre pan.
        // Feed some mid and retain a common return for mono monitoring.
        float v=echoes11(*side+.48f*x,mod);
        *side+=.72f*v;
        return x+.38f*v;
    }
    case X_ISO: case X_EQ: case X_CENTER: {
        float lo=smooth11(z,x,.029f), hi=x-smooth11(z+1,x,.34f);
        if (id==X_CENTER) {
            y=*side+(a-.5f)*x;
            *side=y;
            return b*lo+c*hi;
        }
        float mid=x-lo-hi;
        if (id==X_ISO) return 4*(a*a*lo+b*b*mid+c*c*hi);
        return (a<.5f?.16f+1.68f*a:4*a-1)*lo+
               (b<.5f?.16f+1.68f*b:4*b-1)*mid+
               (c<.5f?.16f+1.68f*c:4*c-1)*hi;
    }
    case X_VINYL: case X_SX: case X_CASS: case X_RADIO: case X_NOISE: {
        float n=rnd11();
        float drift=smooth11(z,u->noise,.00038f);
        float wow=osc11(z+1,.000016f), flutter=osc11(z+2,.000173f);
        float pop=fm_fabsf(n)>.99966f ? n*.17f : 0;
        float crack=smooth11(z+3,pop,.51f);
        if (id==X_NOISE)
            return x+signal*(c*.086f*smooth11(z+4,n,.018f+.97f*a)+b*crack);
        if (id==X_RADIO) {
            y=x-smooth11(z+4,x,.034f+.04f*(1-c));
            y=smooth11(z+5,y,.1f+.42f*c);
            return sat11(y*2.4f)*(1-a*(.52f+.47f*mod))+signal*b*(n*.07f+crack);
        }
        push11(x);
        float dep=id==X_CASS ? .62f : 1.f;
        y=read11(3+c*dep*(145+93*wow+8*flutter+40*drift));
        if (id==X_VINYL) y=y*(1+2.6f*a)/(1+10*a*env);
        if (id==X_CASS) y=1.12f*sat11(y*1.94f);
        float cut=id==X_VINYL ? .65f : .07f+.86f*a*a;
        y=smooth11(z+4,y,cut);
        return y+b*signal*(id==X_CASS?n*.021f:n*.009f+crack);
    }
    case X_VERB: case X_WAVE: return room11(x,mod,side);
    case X_CHORUS: case X_ENSEMBLE: {
        float depth=id==X_CHORUS?a:.44f+.52f*a;
        float other=osc11(z,.000005f+u->speed*1.31f);
        push11(x);
        float l=read11(546+depth*282*mod);
        float h=read11(621+depth*258*other);
        if (id==X_ENSEMBLE) {
            float j=read11(393-211*depth*mod);
            l=.67f*l+.33f*j; h=.71f*h+.29f*read11(490-depth*190*other);
        }
        *side+=.55f*c*(l-h);
        return (l+h)*.5f;
    }
    case X_FLANGE: {
        float lag=2+155*a*(.5f+.5f*mod);
        y=read11(lag);
        push11(x+y*c*k*.88f);
        return y;
    }
    case X_SLICE: {
        static const uint16_t patterns[32]={
            0x5555,0x3333,0x7777,0x3939,0x8989,0x5151,0x5b5b,0x6db5,
            0xff55,0x1155,0x7f71,0x7317,0x3731,0x3553,0x1f3f,0x1777,
            0x0101,0x4545,0x1111,0x0909,0x010f,0xe101,0x3191,0x0333,
            0xb52d,0x2185,0x07ff,0xd559,0x43f7,0xf505,0x5f17,0x7bdf};
        int j=(int)(u->offset*16)&15;
        u->offset+=u->rate;
        if (u->offset>=1) u->offset-=1;
        float gate=1-c+c*smooth11(z,(patterns[u->beat]>>j)&1,.026f);
        *side*=gate;
        return gate*x;
    }
    case X_PHASE: {
        y=x+.68f*k*c*z[4];
        float f=.04f+.92f*(.5f+.5f*mod*a);
        float coeff=(f-1)/(f+1);
        for (int j=0;j<4;j++) {
            r=coeff*y+z[j];
            z[j]=quiet32(y-coeff*r);
            y=r;
        }
        z[4]=quiet32(bound_t(y));
        return y;
    }
    case X_TREM:
        if (c<.5f) { y=1-a*(.5f+.5f*mod); *side*=y; return x*y; }
        *side+=x*a*mod*.79f;
        return x*(1-.35f*a);
    case X_DIST: case X_OD: case X_FUZZ: case X_WARM: case X_AMP: {
        float tone=id==X_WARM || id==X_AMP ? c : b;
        if (id==X_AMP) {
            y=x-smooth11(z,x,.008f+a*.021f);
            y=sat11(y*(2+28*b));
            y=smooth11(z+1,y,.16f+.48f*a);
            y=.68f*sat11(y*(1+b*4));
        } else if (id==X_WARM) {
            float bias=b*.56f;
            y=sat11(x*(1+5*a)+bias)-sat11(bias);
        } else if (id==X_DIST) y=.54f*bound_t(x*(1+34*a*k));
        else if (id==X_OD) y=.86f*sat11(x*(1+9*a*k));
        else {
            y=bound_t(x*(3+57*a*k));
            y=(y-.42f*fm_fabsf(y))*.59f;
            y-=smooth11(z,y,.003f);
        }
        return smooth11(z+2,y,.014f+.95f*tone*tone)*(id==X_AMP || id==X_WARM ? 1.f : c*1.45f);
    }
    case X_COMP:
        r=(.4f+1.25f*c)*(1+2.8f*a)/(1+11*a*env);
        *side*=r;
        return x*r;
    case X_BIT: case X_LOFI: {
        float rate=id==X_BIT?a:b;
        if (id==X_LOFI) x=smooth11(z+1,x,.013f+.947f*a*a);
        if (!u->cnt) {
            u->cnt=(unsigned)(31*(1-rate)*(1-rate));
            z[0]=(int)(x*u->ratio)/u->ratio;
        } else u->cnt--;
        return id==X_BIT ? smooth11(z+1,z[0],.02f+.97f*c) : z[0];
    }
    case X_RING:
        r=osc11(z,(14+2240*a*a+940*b*env)/44100.f);
        return smooth11(z+1,x*r,.02f+.96f*c*c);
    case X_SUB:
        r=osc11(z,(26+86*a)/44100.f);
        return x+c*.6f*r*smooth11(z+1,env>b*.18f+.001f ? 1 : 0,.002f);
    case X_BPM: case X_DJ: case X_SCATTER: case X_DOWN: case X_COIL: case X_STOP:
        y=loop11(x,mod);
        if (u->locked || id==X_STOP || id==X_DOWN) *side=0;
        return y;
    case X_RESO: case X_HYPER: case X_COMB: {
        float lag=id==X_COMB ? 2+288*(1-a)*(1-a) : u->len;
        float h=id==X_HYPER ? .5f+.48f*b : .66742f;
        float d=id==X_RESO ? .97f-.92f*c : .04f+.93f*c;
        float fb=id==X_HYPER?.945f:.51f+.473f*b;
        float t=smooth11(z,read11(lag),d);
        float v=id==X_COMB ? 0 : smooth11(z+1,read11(h*lag),d);
        float wet=id==X_COMB?t:t*.61f+v*.39f;
        push11(x*.48f+wet*fb);
        return wet*1.38f;
    }
    case X_VOC: return voice11(x);
    default: return x;
    }
}
static inline void transient32(float *left,float *right,float target) {
    float x=fm_maxf(fm_fabsf(*left),fm_fabsf(*right));
    float fast=smooth11(&punch32.fast,x,x>punch32.fast?.08f:.004f);
    float slow=smooth11(&punch32.slow,x,x>punch32.slow?.002f:.00045f);
    float mix=smooth11(&punch32.mix,target,.009f);
    if (!target && mix<.00001f) punch32.mix=punch32.fast=punch32.slow=0;
    float gain=1.f+mix*fm_clampf(4.f*(fast-slow),0.f,.75f);
    *left*=gain;
    *right*=gain;
}
// The preview path is never sent through the insert. Return only the delta,
// so an unrouted lane and zero Mix are bit-for-bit transparent.
static inline void bus11(float *l,float *r,float sl,float sr,float vol,float inv) {
    float beforeL=*l, beforeR=*r;
    if (fxu.id && fxu.mask && (fxu.active || fxu.age || fxu.factor)) {
        float mid=.5f*(sl+sr)*inv, old=.5f*(sl-sr)*inv, side=old;
        float cut=smooth11(&fxu.cut,tk.fxMute && fxu.active ? 1.f:0.f,.009f);
        side*=1-cut;
        float wet=effect11(mid*(1-cut),&side);
        fxu.age=1;
        float mix=smooth11(&fxu.mix,fxu.target,.007f);
        if (mix<.00001f) fxu.mix=mix=0;
        float d=((wet-mid)*mix-mid*cut*(1-mix))*vol;
        float w=((side-old)*mix-old*cut*(1-mix))*vol;
        fxu.left=quiet32(d+w);
        fxu.right=quiet32(d-w);
        *l+=fxu.left; *r+=fxu.right;
    }
    int parallel=rack_t.parallel && rack_t.id;
    if (postMask32)
        post_frame11(l,r,parallel?sl+*l-beforeL:0,parallel?sr+*r-beforeR:0,vol,inv);
    if (tailL || tailR) {
        *l+=tailL; *r+=tailR;
        tailL*=.96f; tailR*=.96f;
        if (fm_fabsf(tailL)+fm_fabsf(tailR)<.000001f) tailL=tailR=0;
    }
}


// Retire very small state once per callback. Never scan delay RAM here.
static inline void flush32(float *v) {
    if (fm_fabsf(*v)<1.e-22f) *v=0;
}
static void trimStates32(void) {
    if (fxu.age) {
        flush32(&fxu.env);
        flush32(&fxu.cut);
        flush32(&fxu.feedback);
        for (int j=0;j<28;j++) flush32(fxu.z+j);
        for (int j=0;j<4;j++) flush32(fxu.q+j);
        for (int j=0;j<3;j++) flush32(fxu.filter+j);
    }
    for (int i=0;i<3;i++) if (postMask32 & BIT_T(i)) {
        Post11 *s=post11+i;
        flush32(&s->env);
        for (int ch=0;ch<2;ch++)
            for (int j=0;j<6;j++) flush32(s->z[ch]+j);
    }
}
