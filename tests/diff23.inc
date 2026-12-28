/* SPDX-License-Identifier: MPL-2.0
 * Host-only differential test. ref23 is extracted from the original application. */
static unsigned rand23=983;
static unsigned r23(void) { return rand23=rand23*1664525u+1013904223u; }
static void compare23(void) {
    for (int j=0;j<CAP;j++) memory[0][j]=(int16_t)(r23()>>16);
    ramclip[0].data=memory[0];
    pitch[0]=1.f;
    mix15.level[0]=85;
    for (unsigned iter=0;iter<100000;iter++) {
        unsigned n=1+(r23()>>16)%APP_BLOCK;
        int lo=(r23()>>8)%21000, hi=lo+3+(r23()>>8)%(CAP-lo-2);
        float pos=lo+(r23()>>8)%((hi-lo)*128)/128.f;
        if (iter%5==1) pos=hi-.015625f;
        if (iter%5==2) pos=lo;
        mix15.tune[0]=(int)((r23()>>12)%49)-24;
        VoiceT a={.on=1,.mode=(int)((r23()>>8)%5),.stage=2,.amp=.82f,.vel=.757f,
          .lo=lo,.hi=hi,.pos=pos,.level=iter%11?1.f:.25f,
          .fraction=(int32_t)r23()*0x1p-41f,.step=ldexpf(1.f+(r23()>>24)/256.f,(int)((iter/2)%21)-12)};
        VoiceT b=a;
        float x[APP_BLOCK],y[APP_BLOCK];
        ref23(&a,x,n);
        voice_block(&b,y,n);
        if (memcmp(&a,&b,sizeof a) || memcmp(x,y,n*sizeof(float))) {
            fprintf(stderr,"voice mismatch %u\n",iter);
            exit(24);
        }
    }
    puts("100000 blocks, exact float output and VoiceT state");
}
