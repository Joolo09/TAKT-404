/* SPDX-License-Identifier: MPL-2.0
 * Optional resampling for pitched pads. Taps live in flash. The frame
 * cursor, envelope, clip length and event clock are shared with Classic.
 * Each phase sums to 16384, sum of absolute coefficients < 60000.
 * The largest signed accumulator is bounded by 32768 * 59999 < INT_MAX.
 */
typedef const int16_t (*Kernel28)[32];
static Kernel28 kernel28(float speed) {
    unsigned i=0;
    while (i+1<sizeof(pitch_rates28)/sizeof(pitch_rates28[0]) &&
           speed>pitch_rates28[i]) i++;
    return fir_pitch28[i];
}
static inline float sample28(Kernel28 bank,const int16_t *src,float pos,int k,int lo,int hi) {
    const int16_t *coeff=bank[(int)((pos-k)*64.f+.5f)];
    int acc=0;
    if (k>=lo+15 && k+16<hi) {
        const int16_t *p=src+(k-15);
        for (int j=0;j<32;j++)
            acc+=p[j]*coeff[j];
    } else {
        // Do not leak data from adjacent slices, even when the slice
        // itself is shorter than the filter.
        for (int j=0;j<32;j++)
            acc+=src[clamp(k+j-15,lo,hi-1)]*coeff[j];
    }
    return acc*(1.f/16384.f);
}
// A stereo peak meter is scanned only while the user is looking at it.
// Level is measured AFTER the paired limiter and before external USB mixing.
static struct { volatile unsigned peak[2],limit; } meter28;
static void measure28(const int32_t *lr,unsigned n) {
    unsigned peak[2]={0};
    for (unsigned j=0;j<2*n;j++) {
        unsigned x=lr[j]<0?0u-(unsigned)lr[j]:(unsigned)lr[j];
        if (x>peak[j&1]) peak[j&1]=x;
    }
    for (int c=0;c<2;c++) {
        unsigned p=meter28.peak[c];
        p-=((p+127)>>7);
        meter28.peak[c]=peak[c]>p?peak[c]:p;
    }
    if (smoothed<.993f) meter28.limit=90;
    else if (meter28.limit) meter28.limit--;
}
