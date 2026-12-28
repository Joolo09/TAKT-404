/* SPDX-License-Identifier: MPL-2.0
 * Main-loop, non-realtime mixdown. No disk calls in the audio interrupt.
 * WAV is exposed only after the full write, sync and close. */
static void le24(uint8_t *p,unsigned x) {
    p[0]=x;p[1]=x>>8;p[2]=x>>16;p[3]=x>>24;
}
static unsigned bars24(int chain) {
    unsigned bars=song.bars;
    if (chain) {
        bars=0;
        for (unsigned j=0;j<bank12.used;j++) bars+=bank12.len[bank12.order[j]];
    }
    return bars;
}
static void export24(int chain) {
    if (!G(PORT) || !tk.connected || !plat_drive_usb()) {app_say("Connect USB","");return;}
    if (tk.play || tk.keys || tk.rec || tk.arp || busy_t) {app_say("Stop first","");return;}
    if (chain && !bank12.used) {app_say("Empty chain","");return;}
    int ask=chain?4:3;
    if (pr.confirm!=ask) {
        pr.confirm=ask;
        pr.until=plat_ms()+4000;
        return;
    }
    pr.confirm=0;
    char path[]="/MIXDOWN/MIX000.WAV",tmp[]="/MIXDOWN/MIX000.TMP";
    FRESULT rc=f_mkdir("/MIXDOWN");
    if (rc!=FR_OK && rc!=FR_EXIST) {app_say("USB write error","");return;}
    FIL file;
    int i;
    for (i=1;i<=999;i++) {
        path[12]=tmp[12]='0'+i/100;
        path[13]=tmp[13]='0'+i/10%10;
        path[14]=tmp[14]='0'+i%10;
        rc=f_stat(path,0);
        if (rc==FR_OK) continue;
        if (rc!=FR_NO_FILE) {app_say("Check USB","");return;}
        rc=f_open(&file,tmp,FA_CREATE_NEW|FA_WRITE);
        if (rc==FR_OK) break;
        if (rc!=FR_EXIST) {app_say("USB write error","");return;}
    }
    if (i>999) {app_say("MIXDOWN full","");return;}
    unsigned bars=bars24(chain);
    unsigned total=(bars*G(LENGTH)*SIXTEENTH+G(BPM)-1)/G(BPM);
    if (chain) total+=66150; // 1.5 s tail. Single patterns are exact loops.
    unsigned irq=plat_lock();
    offline24=busy_t=1;
    pressure_t=0; // No real-time deadline while rendering a file.
    plat_unlock(irq);
    silence_t();
    ahead_valid=0;prev_limit=smoothed=1.f;
    padGain17=2.f*gain17(0);
    for (int l=0;l<LANES;l++) {
        lfo_t[l]=0;
        gain_t[l]=(song.mute&BIT_T(l))?0:.0037f*85;
    }
    delaypos=0;
    transport12(1,chain,0);
    __builtin_memcpy(raw_t,"RIFF....WAVEfmt ",16);
    le24(raw_t+4,total*4+36);le24(raw_t+16,16);le24(raw_t+20,0x00020001);
    le24(raw_t+24,44100);le24(raw_t+28,176400);le24(raw_t+32,0x00100004);
    __builtin_memcpy(raw_t+36,"data",4);le24(raw_t+40,total*4);
    int32_t pcm[APP_BLOCK*2];
    unsigned bytes=44,skip=LOOK14,done=0,next=0;
    int ok=1,cancel=0;
    while (done<total && ok) {
        if (done>=next) {
            char label[24]="WAV ";
            cpy_t(num_t(label+4,done/(total/100)),"%  HOME stop",13);
            activity_t(label);
            next=done+total/25;
        }
        render24(pcm,APP_BLOCK,4096);
        for (unsigned j=skip;j<APP_BLOCK && done<total;j++,done++) {
            for (int k=0;k<2;k++) {
                int v=clamp((pcm[2*j+k]+128)>>8,-32768,32767);
                raw_t[bytes++]=(uint8_t)v;raw_t[bytes++]=(uint16_t)v>>8;
            }
            if (bytes==sizeof raw_t) {
                cancel=offline24==2 || !!(plat_buttons()&BIT_T(B_HOME));
                ok=!cancel && plat_drive_usb() && write_block(&file,raw_t,bytes);
                bytes=0;
                if (!ok) break;
            }
        }
        skip=0;
    }
    if (ok && bytes) ok=write_block(&file,raw_t,bytes);
    if (ok) ok=f_sync(&file)==FR_OK;
    if (f_close(&file)!=FR_OK) ok=0;
    if (ok) ok=f_rename(tmp,path)==FR_OK;
    else if (plat_drive_usb()) f_unlink(tmp);
    transport12(0,0,0);
    silence_t();ahead_valid=0;
    for (int j=0;j<NE;j++) (void)plat_enc(j);
    irq=plat_lock();
    offline24=busy_t=0;
    plat_unlock(irq);
    app_say(ok?"Saved":cancel?"Cancelled":"Export failed",ok?path+9:"");
    tk.notice=plat_ms()+3200;
}
