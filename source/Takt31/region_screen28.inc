/* SPDX-License-Identifier: MPL-2.0 */
static void frame_number28(char *s,unsigned n) {
    // Start can be past INT_MAX in a long 8-bit mono recording.
    char digits[10];
    int count=0;
    do {digits[count++]='0'+n%10;n/=10;} while (n);
    while (count) *s++=digits[--count];
    *s=0;
}
static void cut_screen28(void) {
    int fine=region.mode28==CUT_FINE28,grid=region.mode28==CUT_GRID28;
    if (region.help28) {
        mid_t(120,54,&FONT_XS,"ENV  Time / Grid / Fine",PAPER);
        mid_t(120,71,&FONT_XS,grid?"SELECT 1/16   ALGO 16":fine?"SELECT start 1 frame":"SELECT .01s   ALGO 10s",FAINT);
        mid_t(120,88,&FONT_XS,grid?"K1 beat   K2 length 1/16":fine?"ALGO length 1 frame":"K1 sec   K2 length 50ms",PAPER);
        mid_t(120,105,&FONT_XS,fine?"K1 start   K2 len   1 ms":grid?"Black 1-6   1 to 32 steps":"Black 1-6   .25 to 8 sec",FAINT);
        mid_t(120,122,&FONT_XS,"REC cue    SEQ loop",PAPER);
        mid_t(120,139,&FONT_XS,"LFO RAM    FX quality",FAINT);
        mid_t(120,156,&FONT_T,"SEL load    GLO back",PAPER);
        return;
    }
    for (int i=0;i<2;i++) {
        char s[20];
        unsigned v=i?region.length:region.first;
        int x=i?169:71;
        const char *label=i?(grid?"LEN   1/16":fine?"LEN   fr":"LEN   sec"):
            grid?"START   1/16":fine?"START   fr":"START   sec";
        if (grid) {
            unsigned steps=ticks28(v);
            char *tail=num_t(s,steps);
            if (grid_frames28(steps,~0u)!=v) cpy_t(tail,"*",2);
        } else if (fine) frame_number28(s,v);
        else seconds_t(s,v);
        mid_t(x,57,&FONT_XS,label,FAINT);
        mid_t(x,73,text_w(&FONT_B,s)>84?&FONT_XS:&FONT_B,s,PAPER);
    }
    int x=(int)(region.first*(191.f/region.total));
    int w=(int)(region.length*(191.f/region.total));
    cv_rect(24,93,192,3,RULE);
    cv_rect(24+x,92,w?w:1,5,PAPER);
    unsigned room=room_t(TARGET_T);
    if (cv_oy+99<24 && cv_oy+133>=0) {
        int play=ear.playing && ear.limit?(int)(ear.read*160/ear.limit):-1;
        for (int j=0;j<160;j++) {
            int h=(wave18[j]*15+254)/255;
            uint16_t color=h?(play>=0 && j>play?FAINT:PAPER):RULE;
            cv_rect(40+j,116-h,1,h+1,color);
            if (h) cv_rect(40+j,117,1,h,blend_t(INK,color,144));
        }
        if (play>=0) {
            cv_rect(39+play,99,3,34,INK);
            cv_rect(40+play,99,1,34,PAPER);
        }
    }
    char info[32];
    if (room<256) cpy_t(info,"Lane full   LFO RAM",sizeof info);
    else {
        unsigned g=(region.length-1)/room+1;
        char *d=num_t(info,(region.hz+g/2)/g);
        cpy_t(d,cue.failed?" Hz   Cue error":cue.opened?" Hz   Caching":
            ear.loop28?" Hz   LOOP":region.short28?" Hz   Partial cue":ear.playing?" Hz   Preview":
            g>1?" Hz   FX quality":" Hz   Native",24);
    }
    mid_t(120,134,&FONT_XS,info,PAPER);
    mid_t(120,152,&FONT_T,region.loop28?"SEQ stop   SEL load":"ENV mode   SEQ loop   GLO help",FAINT);
}
