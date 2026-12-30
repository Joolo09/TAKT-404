/* SPDX-License-Identifier: MPL-2.0
 * Sample Lab shares the browser's stopped cue cache. Only SEL publishes
 * a clip. WAV export always writes native-rate samples, before pad FX.
 */
#include "stretch27.inc"
static int tail27(int id) {
    return end28(LANE(id))-pad_tail(id);
}
static int free27(int id) {
    return !ramclip[id].len && !locked15(id);
}
static int factor27(void) {
    int id=lab27.dst,space=tail27(id);
    if (!free27(id) || space<256) return 0;
    int factor=1+(target27()-1)/space;
    if (factor==1) return 1;
    return (unsigned)factor<=groups_t(ramclip[ID_T].hz) && target27()/factor>=256?factor:0;
}
static void open27(void) {
    if (tk.play || tk.rec || tk.arp || tk.roll || busy_t) {
        app_say("Stop first","");return;
    }
    queue_pad(CHOPSRC,-1,0,ID_T);
    stop_cue();
    lab27=(__typeof__(lab27)){.open=1,.ratio=100,.dst=chop.dst,.fine=lab27.fine};
    int room=-1;
    for (int j=0;j<PADS;j++) {
        int id=(chop.dst+j)%PADS;
        if (free27(id) && tail27(id)>room) { lab27.dst=id;room=tail27(id); }
    }
    tk.focus=0;
    range27();
}
static void invalidate27(void) {
    stop_cue();
    lab27.ready=lab27.help=0;
    lab27.refresh28=lab27.loop28;
    lab27.due28=plat_ms()+175;
}
static void turn27(int role,int d) {
    invalidate27();
    if (role==EN_PRESET) lab27.dst=clamp(lab27.dst+d,0,15);
    else if (role==EN_ALGO) {
        int ticks=15*ramclip[ID_T].hz;
        int n=lab27.frames*G(BPM);
        int lo=(clamp(lab27.frames/2,256,PAIR28)*G(BPM)+ticks-1)/ticks;
        int hi=clamp(2*n/ticks,0,96);
        if (lo>hi) { app_say("Shorter than grid","");return; }
        // The first detent enables the nearest 1/16, subsequent detents move it.
        int grid=lab27.grid?lab27.grid+d:(target27()*G(BPM)+ticks/2)/ticks+d-(d>0?1:-1);
        lab27.grid=clamp(grid,lo,hi);
        tk.focus=0;
    } else if (role==EN_SELECT || role==EN_K1) {
        lab27.ratio=clamp(ratio27()+d*(role==EN_SELECT?1:5),50,200);
        lab27.grid=tk.focus=0;
    } else if (role==EN_K2) {
        lab27.norm=clamp(lab27.norm+d,0,5);
        tk.focus=1;
    } else if (role==EN_K3 || role==EN_K4) {
        int side=role==EN_K4;
        int ms=lab27.fade[side];
        // Fine near the edge, 5 ms above 10 and 25 ms above 100.
        int v=ms<=10?ms:ms<=100?10+(ms-10)/5:28+(ms-100)/25;
        v=clamp(v+d,0,64);
        lab27.fade[side]=v<=10?v:v<=28?10+(v-10)*5:100+(v-28)*25;
        tk.focus=2+side;
    }
}
static int render27(void) {
    stop_cue();
    if (lab27.ready) return 1;
    int n=lab27.frames,total=target27();
    if (total<256) {app_say("Min 256 frames","");return 0;}
    if (total>n*2 || total<n/2) {app_say("Adjust ALGO","");return 0;}
    int id=lab27.dst,room=tail27(id);
    unsigned space=cache_space(LANE(id));
    if (room) prepend27(pad_tail(id),room);
    if (space+room<(unsigned)total) {app_say("RAM full","Try a slice");return 0;}
    const Clip *c=ramclip+ID_T;
    stretch27(c->data+lab27.first,n,total,c->hz);
    finish27(total,c->hz);
    scope27(0,total);
    ear.hz=c->hz;
    ear.limit=ear.ready=total;
    lab27.ready=1;
    return 1;
}
static void hear27(int dry) {
    lab27.refresh28=0;
    if (dry) {
        invalidate27();
        const Clip *c=ramclip+ID_T;
        // The reader only ever reads this span. A wet render rebuilds all
        // spans with cache_space() first, so it cannot change the source.
        ear.spans=1;
        ear.buf[0]=(int16_t *)c->data+lab27.first;
        ear.hz=c->hz;
        ear.end[0]=ear.ready=ear.limit=lab27.frames;
    } else if (!render27()) {lab27.loop28=0;return;}
    lab27.refresh28=0;
    unsigned irq=plat_lock();
    ear.read=ear.phase=0;
    ear.loop28=lab27.loop28;
    ear.playing=1;
    plat_unlock(irq);
    tk.redraw=1;
}
static void slice27(int i) {
    invalidate27();
    chop.part=i;
    lab27.part=1;
    lab27.grid=0;
    range27();
    hear27(0);
}
static void apply27(int confirmed) {
    int id=lab27.dst,group=factor27();
    if (!free27(id)) {app_say(locked15(id)?"Pad protected":"Pad in use",padname[id]);return;}
    if (!group) {app_say("Track full","Try SAVE");return;}
    if (group>1 && !confirmed) {
        char label[22];
        cpy_t(num_t(label,(ramclip[ID_T].hz+group/2)/group)," Hz",4);
        app_say(label,"SEL again");
        tk.replace=B_SEL+1;
        tk.notice=plat_ms()+3000;
        return;
    }
    if (!render27()) return;
    int16_t *dst=pad_tail(id);
    int hz=ear.hz,frames=ear.limit;
    if (group>1) {
        // The first span starts at dst. read_pcm_t stages an entire input
        // chunk before writing its shorter, low-pass filtered output.
        lab27.ready=0;
        ReaderT pcm={.frames=ear.limit,.hz=ear.hz,.ch=1,.bytes=2,.format=1,.group=1};
        if (!select_pcm(0,&pcm,0,ear.limit,group)) { app_say("Rate error","");return; }
        unsigned done=0,room=tail27(id);
        while (pcm.frames) {
            int read=read_pcm_t(0,&pcm,dst+done,room-done);
            if (read<=0) {app_say("Rate error","");return;}
            done+=read;
        }
        frames=done;
        hz=pcm.hz;
    }
    Clip *p=ramclip+id;
    p->data=dst;
    p->hz=hz;
    cpy_t(p->name,ramclip[ID_T].name,42);
    cpy_t(p->name+len_t(p->name)," Lab",5);
    unsigned irq=plat_lock();
    mix15.level[id]=mix15.level[ID_T];
    mix15.tune[id]=0;
    song.start[id]=0;
    song.end[id]=100;
    song.mode[id]=SHOT;
    assign_group(id,chop.group);
    p->len=frames;
    plat_unlock(irq);
    lab27.open=lab27.ready=chop.parts=0;
    commit_pad(id);
    app_say("Added to pad",padname[id]);
}
static void save27(int confirmed) {
    if (!G(PORT) || !tk.connected || !plat_drive_usb()) {app_say("Connect USB","");return;}
    if (!confirmed) {
        app_say("SAVE again","USB WAV");
        tk.replace=B_SAVE+1;
        tk.notice=plat_ms()+3000;
        return;
    }
    lab27.loop28=lab27.refresh28=0;
    if (!render27()) return;
    cpy_t(lab27.path,"/SAMPLES/PAD000.WAV",sizeof lab27.path);
    cpy_t(lab27.tmp,"/SAMPLES/PAD000.TMP",sizeof lab27.tmp);
    // Browser and Lab never run concurrently. Borrow its FIL and offset,
    // leaving cue.opened clear so only this writer can close the file.
    lab27.saving=1;
    if (!new_wav27(&cue.file,"/SAMPLES",lab27.path,lab27.tmp)) {
        lab27.saving=0;
        return;
    }
    header27(ear.limit,ear.hz,1);
    cue.written=0;
}
// Write one block per panel pass. Even on a slow USB drive, HOME need
// only wait for the pending block. Keep controls guarded through sync.
static void write27(void) {
    if (lab27.saving==3) {
        lab27.saving=0;
        tk.redraw=1;
        return;
    }
    int cancel=lab27.saving==2;
    int ok=!cancel && tk.connected && plat_drive_usb();
    if (ok) {
        unsigned bytes=cue.written?0:44;
        while (cue.written<ear.limit && bytes<sizeof raw_t) {
            unsigned v=(uint16_t)cue_sample(cue.written++);
            raw_t[bytes++]=v;
            raw_t[bytes++]=v>>8;
        }
        ok=write_block(&cue.file,raw_t,bytes);
        if (ok && cue.written<ear.limit) {
            if (plat_ms()-tk.drawn>=60) tk.redraw=1;
            return;
        }
    }
    ok=flush_wav27(&cue.file,0,ok);
    ok=publish_wav27(lab27.path,lab27.tmp,ok);
    lab27.saving=3;
    app_say(ok?"Saved":cancel?"Cancelled":"Export failed",ok?lab27.path+9:"");
    tk.notice=plat_ms()+3000;
}
static void button27(int b,int confirmed) {
    if (lab27.saving) {
        if (b==B_HOME && lab27.saving==1) lab27.saving=2;
        return;
    }
    if (b==B_GLO) { lab27.help=!lab27.help;return; }
    if (lab27.help && (b==B_EDIT || b==B_LFO)) {lab27.help=0;return;}
    lab27.help=0;
    if (b==B_SEQ) {
        lab27.loop28^=1;
        if (lab27.loop28) hear27(0);
        else {lab27.refresh28=0;stop_cue();}
    }
    else if (b==B_ARP) {
        lab27.dc28^=1;
        invalidate27();
    }
    else if (b==B_PLAY || b==B_REC) hear27(b==B_REC);
    else if (b==B_SEL) apply27(confirmed);
    else if (b==B_SAVE) save27(confirmed);
    else if (b==B_FX || b==B_ENV || b==B_OCTUP || b==B_OCTDN) {
        invalidate27();
        if (b==B_FX) lab27.reverse^=1;
        if (b==B_ENV) lab27.trim^=1;
        if (b==B_OCTUP) lab27.part^=1;
        if (b==B_OCTDN) lab27.ratio=100;
        if (b!=B_FX) { lab27.grid=0;range27(); }
    } else if (b==B_HOME || b==B_LFO || b==B_EDIT) {
        lab27.loop28=0;
        invalidate27();
        lab27.open=tk.focus=0;
        peaks_t();
        if (b==B_HOME) {chop.parts=0;page_t(MAIN);}
    } else app_say("GLO for help","");
}
