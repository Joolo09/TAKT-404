/* SPDX-License-Identifier: MPL-2.0
 * Absolute grid conversion. The file may be nearly 4 GiB. Work in groups
 * of BPM ticks, avoiding a large position*BPM product and repeated rounding
 * of fractional 16th notes (5512.5 frames at 120 BPM and 44.1 kHz).
 */
enum { CUT_TIME28,CUT_GRID28,CUT_FINE28 };
static unsigned ticks28(unsigned frames) {
    unsigned beat=15u*region.hz,tempo=G(BPM);
    return frames/beat*tempo+((frames%beat)*tempo+beat/2)/beat;
}
static unsigned grid_frames28(unsigned ticks,unsigned max) {
    unsigned beat=15u*region.hz,tempo=G(BPM);
    if (ticks/tempo>max/beat) return max;
    unsigned base=ticks/tempo*beat;
    unsigned plus=((ticks%tempo)*beat+tempo/2)/tempo;
    return plus>max-base?max:base+plus;
}
static unsigned grid_move28(unsigned current,unsigned upper,int delta) {
    int t=(int)ticks28(current)+delta;
    return t>0?grid_frames28((unsigned)t,upper):0;
}
static unsigned length_limit28(void) {
    unsigned room=region_max(),remaining=region.total-region.first;
    return room>remaining?remaining:room;
}
static void cut_turn28(int role,int d) {
    region.help28=0;
    if (room_t(TARGET_T)<256 && role!=EN_PRESET && role!=EN_K4 && role!=EN_K3) {
        app_say("Track full","LFO for RAM");return;
    }
    unsigned top=region.total-region.length,ms=(region.hz+500)/1000;
    int grid=region.mode28==CUT_GRID28,fine=region.mode28==CUT_FINE28;
    if (role==EN_K2 || (fine && role==EN_ALGO)) {
        unsigned max=grid || fine?length_limit28():region_max();
        if (grid) {
            region.length=grid_move28(region.length,max,d);
            if (!region.length) region.length=grid_frames28(1,max);
        } else {
            unsigned unit=fine?(role==EN_ALGO?1:ms):region.hz/20;
            region.length=shift_region(region.length,max,d,unit);
        }
        tk.focus=1;
    } else if (role==EN_K1 || role==EN_SELECT || role==EN_ALGO) {
        if (grid) region.first=grid_move28(region.first,top,d*(role==EN_SELECT?1:role==EN_K1?4:16));
        else {
            unsigned unit=fine?(role==EN_SELECT?1:ms):
                role==EN_SELECT?region.hz/100:role==EN_ALGO?region.hz*10:region.hz;
            region.first=shift_region(region.first,top,d,unit);
        }
        tk.focus=0;
    } else if (role==EN_K3) {
        adjust_t(2,d,0);
        return;
    } else if (role==EN_PRESET) {
        tk.target=(TARGET_T+PADS+d%PADS)%PADS;
        tk.focus=3;
    } else adjust_t(3,d,0);
    region_fit();
}
static void cut_key28(int j) {
    region.help28=0;
    if (j<6) {
        region.length=region.mode28==CUT_GRID28 ? grid_frames28(1u<<j,length_limit28()) : (region.hz<<j)/4;
        tk.focus=1;
    } else if (j<10) {
        unsigned max=region.total-region.length;
        if (region.mode28==CUT_GRID28)
            region.first=grid_move28(region.first,max,j==6?-4:j==7?-1:j==8?1:4);
        else region.first=shift_region(region.first,max,j==6?-5:j==7?-1:j==8?1:5,region.hz/10);
        tk.focus=0;
    } else region.first=tk.focus=0;
    region_fit();
    tk.redraw=1;
}
static void cut_loop28(void) {
    if (region.loop28) {
        region.loop28=0;
        stop_cue();
        return;
    }
    if (room_t(TARGET_T)<256) {app_say("Track full","LFO for RAM");return;}
    if (region.length>2*region.hz || region.short28) {
        app_say("Shorten for loop","");return;
    }
    region.loop28=1;
    cue.force=1;
    if (cue.full28 && ear.limit>=64 && ear.ready==ear.limit) {
        unsigned irq=plat_lock();
        ear.phase=ear.read=0;
        ear.playing=ear.loop28=1;
        plat_unlock(irq);
    } else if (!cue.opened) {
        cue.armed=1;
        cue.due=plat_ms();
    }
}
