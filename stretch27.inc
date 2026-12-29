/* SPDX-License-Identifier: MPL-2.0
 * Offline mono WSOLA. Only the panel thread runs this, with the cue
 * reader stopped. No project, input, or live pad memory is overwritten.
 */
static int16_t *frame27(unsigned i) {
    unsigned b=0;
    while (i>=ear.end[b]) b++;
    return ear.buf[b]+(i-(b?ear.end[b-1]:0));
}

// Search near the nominal input time, never near the previous error.
// A weak time penalty resolves silence and multiple equal periodic matches.
// Decimate the coarse search, then refine at single-sample resolution.
static int align27(const int16_t *src,int tail,int aim,int last,int hop,int hz) {
    int radius=clamp(hz/70,1,hop);
    int left=clamp(aim-radius,0,last),right=clamp(aim+radius,0,last);
    int stride=clamp(hz/9000,1,12),best=aim;
    int sample=clamp(hop/72,1,64);
    float score=1.e30f;
    for (;;) {
        for (int j=left;j<=right;j+=stride) {
            float cost=0;
            for (int i=0;i<hop;i+=sample) {
                float d=(float)(src[tail+i]-src[j+i]);
                cost+=d*d;
            }
            float offset=(float)(j-aim);
            cost+=offset*offset;
            if (cost<score) { score=cost;best=j; }
        }
        if (stride==1) return best;
        left=clamp(best-stride,0,last);
        right=clamp(best+stride,0,last);
        stride=1;
    }
}
static void stretch27(const int16_t *src,int n,int total,int hz) {
    if (total==n) {
        unsigned done=0;
        for (unsigned j=0;done<(unsigned)n;j++) {
            unsigned next=ear.end[j]<(unsigned)n?ear.end[j]:(unsigned)n;
            __builtin_memcpy(ear.buf[j],src+done,2*(next-done));
            done=next;
        }
        return;
    }
    int hop=clamp(hz/50,16,(n<total?n:total)/4);
    int previous=0;
    for (int i=0;i<hop;i++) *frame27(i)=src[i];
    float scale=1.f/hop;
    // Increment the ideal position as a quotient and remainder. The
    // former pos*(n-hop) product overflows for expanded 88200-frame clips.
    int den=total-hop,delta=hop*(n-hop),whole=delta/den,frac=delta%den;
    int ideal=0,phase=0;
    for (int pos=hop;pos<total;pos+=hop) {
        int count=clamp(total-pos,1,hop);
        int next=clamp(total-pos-count,0,hop);
        int last=n-count-next;
        ideal+=whole;
        phase+=frac;
        if (phase>=den) {phase-=den;ideal++;}
        int aim=clamp(ideal,0,last);
        int tail=previous+hop;
        int at=align27(src,tail,aim,last,count,hz);
        for (int i=0;i<count;i++) {
            float t=i*scale;
            t=t*t*(3.f-2.f*t);
            float x=src[tail+i]+t*(src[at+i]-src[tail+i]);
            *frame27(pos+i)=(int16_t)(x+(x<0?-.5f:.5f));
        }
        previous=at;
    }
}
static int target27(void) {
    if (!lab27.grid) return (lab27.frames*lab27.ratio+50)/100;
    return (lab27.grid*ramclip[ID_T].hz*15+G(BPM)/2)/G(BPM);
}
static int ratio27(void) {
    return lab27.grid ? (target27()*100+lab27.frames/2)/lab27.frames : lab27.ratio;
}
// TRIM's peak buffer is idle in the lab. Keep both A/B envelopes at
// absolute scale so a gain change remains visible after playback stops.
static void scope27(const int16_t *src,int n) {
    for (int x=0;x<96;x++) {
        int peak=0;
        for (int j=n*x/96;j<n*(x+1)/96;j++) {
            int v=magnitude16(src?src[j]:*frame27(j));
            if (v>peak) peak=v;
        }
        tk.peaks[(src?0:96)+x]=(peak*23+16384)/32768;
    }
}
static void range27(void) {
    int a=lab27.part?chop.mark[chop.part]:origin16();
    int b=lab27.part?chop.mark[chop.part+1]:a+chop_width();
    if (lab27.trim) {
        const Clip *c=ramclip+ID_T;
        int peak=0;
        for (int j=a;j<b;j++) {
            int p=magnitude16(c->data[j]);
            if (p>peak) peak=p;
        }
        // -40 dB relative to the peak, two milliseconds of guard on both sides.
        int first=a,end=b,guard=c->hz/500,gate=peak/100;
        while (first<end && magnitude16(c->data[first])<=gate) first++;
        while (first<end && magnitude16(c->data[end-1])<=gate) end--;
        if (first<end) {
            a=clamp(first-guard,a,b-256);
            b=clamp(end+guard,a+256,b);
        }
    }
    lab27.first=a;
    lab27.frames=b-a;
    scope27(ramclip[ID_T].data+a,b-a);
}
static const int peak27[]={0,8231,11626,16423,23198,29204};
// Subtract a rounded mean without an overflowing n*32768 accumulator.
// Divide only once per 8192-frame block. Preserve headroom if the centre
// shift would make a strongly asymmetric signal clip.
static void centre28(int n) {
    int sum=0,bias=0,lo=32767,hi=-32768;
    for (int j=0;j<n;j++) {
        int x=*frame27(j);
        if (x<lo) lo=x;
        if (x>hi) hi=x;
        sum+=x;
        if (!(j%8192)) {bias+=sum/n;sum%=n;}
    }
    bias+=(sum+(sum<0?-n/2:n/2))/n;
    if (!bias) return;
    int peak=hi-bias>bias-lo?hi-bias:bias-lo;
    float scale=peak>32767?32767.f/peak:1.f;
    for (int j=0;j<n;j++) {
        int16_t *p=frame27(j);
        float v=(*p-bias)*scale;
        *p=clamp((int)(v+(v<0?-.5f:.5f)),-32768,32767);
    }
}
static void finish27(int n,int hz) {
    if (lab27.dc28) centre28(n);
    if (lab27.reverse) {
        for (int j=0;j<n/2;j++) {
            int16_t *a=frame27(j),*b=frame27(n-1-j),v=*a;
            *a=*b;
            *b=v;
        }
    }
    for (int side=0;side<2;side++) {
        int count=clamp((lab27.fade[side]*hz+500)/1000,0,n);
        if (!count) continue;
        float scale=1.f/count;
        for (int j=0;j<count;j++) {
            int16_t *p=frame27(side?n-1-j:j);
            *p=(int)(*p*(j*scale));
        }
    }
    if (lab27.norm) {
        int peak=0;
        for (int j=0;j<n;j++) {
            int v=magnitude16(*frame27(j));
            if (v>peak) peak=v;
        }
        if (!peak) return;
        float gain=(float)peak27[lab27.norm]/peak;
        for (int j=0;j<n;j++) {
            int16_t *p=frame27(j);
            float x=*p*gain;
            *p=(int)(x+(x<0?-.5f:.5f));
        }
    }
}
