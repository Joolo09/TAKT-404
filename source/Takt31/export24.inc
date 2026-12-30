/* SPDX-License-Identifier: MPL-2.0
 * Main-loop, non-realtime mixdown. No disk calls in the audio interrupt.
 * WAV is exposed only after the full write, sync and close. */
static void le24(uint8_t *p,unsigned x) {
    p[0]=x;p[1]=x>>8;p[2]=x>>16;p[3]=x>>24;
}
// Both /MIXDOWN/MIX and /SAMPLES/PAD have a 12-byte prefix.
// Skip abandoned temporaries as well as existing WAVs.
static int new_wav27(FIL *file,const char *dir,char *path,char *tmp) {
    FRESULT rc=f_mkdir(dir);
    if (rc!=FR_OK && rc!=FR_EXIST) {app_say("USB write error","");return 0;}
    int i;
    for (i=1;i<=999;i++) {
        path[12]=tmp[12]='0'+i/100;
        path[13]=tmp[13]='0'+i/10%10;
        path[14]=tmp[14]='0'+i%10;
        rc=f_stat(path,0);
        if (rc==FR_OK) continue;
        if (rc!=FR_NO_FILE) {app_say("Check USB","");return 0;}
        rc=f_open(file,tmp,FA_CREATE_NEW|FA_WRITE);
        if (rc==FR_OK) break;
        if (rc!=FR_EXIST) {app_say("USB write error","");return 0;}
    }
    if (i>999) {app_say("No free WAV name","");return 0;}
    return 1;
}
static void header27(unsigned total,unsigned hz,unsigned channels) {
    unsigned width=2*channels;
    __builtin_memcpy(raw_t,"RIFF....WAVEfmt ",16);
    le24(raw_t+4,total*width+36);le24(raw_t+16,16);le24(raw_t+20,(channels<<16)|1);
    le24(raw_t+24,hz);le24(raw_t+28,hz*width);le24(raw_t+32,0x00100000|width);
    __builtin_memcpy(raw_t+36,"data",4);le24(raw_t+40,total*width);
}
static int flush_wav27(FIL *file,unsigned bytes,int ok) {
    if (ok && bytes) ok=write_block(file,raw_t,bytes);
    if (ok) ok=f_sync(file)==FR_OK;
    if (f_close(file)!=FR_OK) ok=0;
    return ok;
}
static int publish_wav27(const char *path,const char *tmp,int ok) {
    if (ok) ok=f_rename(tmp,path)==FR_OK;
    if (ok) br.refresh27=1;
    else if (plat_drive_usb()) f_unlink(tmp);
    return ok;
}
static unsigned bars24(int chain) {
    unsigned bars=song.bars;
    if (chain) {
        bars=0;
        for (unsigned j=0;j<bank12.used;j++) bars+=bank12.len[bank12.order[j]];
    }
    return bars;
}
// A SET is published by a single directory rename after all four files
// have closed. Never reuse an existing work folder after a power loss.
static int new_set27(char *path,char *tmp) {
    FRESULT rc=f_mkdir("/STEMS");
    if (rc!=FR_OK && rc!=FR_EXIST) {app_say("USB write error","");return 0;}
    cpy_t(path,"/STEMS/SET000",14);
    cpy_t(tmp,"/STEMS/WIP000",14);
    for (int i=1;i<=999;i++) {
        path[10]=tmp[10]='0'+i/100;
        path[11]=tmp[11]='0'+i/10%10;
        path[12]=tmp[12]='0'+i%10;
        rc=f_stat(path,0);
        if (rc==FR_OK) continue;
        if (rc!=FR_NO_FILE) break;
        rc=f_mkdir(tmp);
        if (rc==FR_OK) return 1;
        if (rc!=FR_EXIST) break;
    }
    app_say("Check STEMS on USB","");
    return 0;
}
static int mix_pass27(FIL *file,int chain,int stem) {
    unsigned bars=bars24(chain);
    unsigned total=(bars*G(LENGTH)*SIXTEENTH+G(BPM)-1)/G(BPM);
    if (chain) total+=66150; // 1.5 s tail. Single patterns are exact loops.
    silence_t();
    ahead_valid=0;prev_limit=smoothed=1.f;
    padGain17=2.f*gain17(0);
    for (int l=0;l<LANES;l++) {
        lfo_t[l]=0;
        gain_t[l]=(song.mute&BIT_T(l))?0:.0037f*85;
    }
    delaypos=0;
    transport12(1,chain,0);
    header27(total,44100,2);
    int32_t pcm[APP_BLOCK*2];
    unsigned bytes=44,skip=LOOK14,done=0,next=0;
    int ok=1;
    while (done<total && ok) {
        if (done>=next) {
            char label[25]="WAV ";
            if (stem) {
                cpy_t(label,"1/4  ",6);
                label[0]='0'+stem;
            }
            cpy_t(num_t(label+len_t(label),done/(total/100)),"%  HOME stop",13);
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
                if (plat_buttons()&BIT_T(B_HOME)) offline24=2;
                ok=offline24!=2 && plat_drive_usb() && write_block(file,raw_t,bytes);
                bytes=0;
                if (!ok) break;
            }
        }
        skip=0;
    }
    ok=flush_wav27(file,bytes,ok);
    transport12(0,0,0);
    silence_t();ahead_valid=0;
    return ok;
}
static int stem_set27(FIL *file,const char *path,const char *tmp) {
    char track[24];
    cpy_t(track,tmp,14);
    cpy_t(track+13,"/TRK1.WAV",10);
    int made=0,ok=1;
    for (int lane=0;lane<LANES && ok;lane++) {
        track[17]='1'+lane;
        if (offline24==2 || f_open(file,track,FA_CREATE_NEW|FA_WRITE)!=FR_OK) {
            ok=0;
            break;
        }
        made++;
        song.mute=15^BIT_T(lane);
        ok=mix_pass27(file,0,lane+1);
    }
    if (ok && offline24!=2 && f_rename(tmp,path)==FR_OK) {
        br.refresh27=1;
        return 1;
    }
    if (plat_drive_usb()) {
        for (int j=0;j<made;j++) {
            track[17]='1'+j;
            f_unlink(track);
        }
        f_unlink(tmp);
    }
    return 0;
}
static void export24(int chain,int stems) {
    if (!G(PORT) || !tk.connected || !plat_drive_usb()) {app_say("Connect USB","");return;}
    if (tk.play || tk.keys || tk.rec || tk.arp || busy_t) {app_say("Stop first","");return;}
    if (chain && !bank12.used) {app_say("Empty chain","");return;}
    int ask=stems?5:chain?4:3;
    if (pr.confirm!=ask) {
        pr.confirm=ask;
        pr.until=plat_ms()+4000;
        return;
    }
    pr.confirm=0;
    char path[]="/MIXDOWN/MIX000.WAV",tmp[]="/MIXDOWN/MIX000.TMP";
    FIL file;
    if (stems) {
        if (!new_set27(path,tmp)) return;
    } else if (!new_wav27(&file,"/MIXDOWN",path,tmp)) return;
    int mute=song.mute;
    unsigned irq=plat_lock();
    offline24=busy_t=1;
    pressure_t=0; // No real-time deadline while rendering a file.
    plat_unlock(irq);
    int ok=stems?stem_set27(&file,path,tmp):publish_wav27(path,tmp,mix_pass27(&file,chain,0));
    int cancel=offline24==2;
    song.mute=mute;
    for (int j=0;j<NE;j++) (void)plat_enc(j);
    irq=plat_lock();
    offline24=busy_t=0;
    plat_unlock(irq);
    app_say(ok?"Saved":cancel?"Cancelled":"Export failed",ok?(stems?path+7:path+9):"");
    tk.notice=plat_ms()+3200;
}
