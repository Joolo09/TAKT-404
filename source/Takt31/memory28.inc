/* SPDX-License-Identifier: MPL-2.0
 * Two independent PCM pairs. Moving the A/C (or B/D) boundary only
 * moves the occupied prefix of C (or D). All edits are staged until SEL.
 * No flash write, no scratch buffer, no allocation in either audio core.
 */
static int draft28(int l) {
    int pair=l&1;
    int n=divider28(used28(pair),used28(pair+2),tk.ram28.share[pair]);
    return l<2?n:PAIR28-n;
}
static void open_memory28(void) {
    if (tk.loading || tk.bouncing || busy_t) {app_say("Stop first","");return;}
    stop_cue();
    tk.ram28.open=1;
    tk.ram28.help=0;
    tk.ram28.pad=tk.page==FILES?TARGET_T:tk.groupPad-1;
    for (int i=0;i<2;i++) tk.ram28.share[i]=share28(&rack_t,i);
}
static void memory_turn28(int role,int d) {
    tk.ram28.help=0;
    if (role==EN_SELECT || role==EN_PRESET || role==EN_ALGO) {
        int step=role==EN_ALGO?4:1;
        tk.ram28.pad=(tk.ram28.pad+(d*step)%PADS+PADS)%PADS;
    } else if (role>=EN_K1 && role<=EN_K4) {
        int l=role-EN_K1,pair=l&1;
        tk.ram28.pad=(tk.ram28.pad&~3)+l;
        // Start from the actual boundary even if an earlier request
        // was clamped by a loaded sample on the opposite lane.
        int here=draft28(pair);
        int delta=(l<2?d:-d)*5;
        int target=clamp((here+220)/441+delta,0,200);
        tk.ram28.share[pair]=target;
    }
}
static int move_memory28(void) {
    if (tk.play || tk.rec || tk.arp || tk.roll || tk.keys || voices_on || busy_t) {
        app_say("Stop / release keys","");
        return 0;
    }
    int next[2],length[2];
    for (int i=0;i<2;i++) {
        next[i]=draft28(i);
        length[i]=pad_tail(i+2)-lane28(i+2);
        // Validate both real tails before touching a single sample.
        if (next[i]<pad_tail(i)-lane28(i) || next[i]+length[i]>PAIR28) {
            app_say("Check layout","");
            return 0;
        }
    }
    unsigned irq=plat_lock();
    if (voices_on || tk.play || busy_t) {
        plat_unlock(irq);
        app_say("Stop first","");
        return 0;
    }
    busy_t=1;
    plat_unlock(irq);
    for (int i=0;i<2;i++) {
        int shift=next[i]-split28[i],l=i+2;
        if (!shift) continue;
        int16_t *old=lane28(l),*dest=old+shift;
        if (shift>0)
            for (int j=length[i]-1;j>=0;j--) dest[j]=old[j];
        else
            for (int j=0;j<length[i];j++) dest[j]=old[j];
        for (int j=l;j<PADS;j+=LANES)
            if (ramclip[j].len) ramclip[j].data+=shift;
        split28[i]=next[i];
    }
    settings28(&rack_t);
    for (int i=0;i<2;i++) if (rack_t.share28[i]!=tk.ram28.share[i]) {
        rack_t.share28[i]=tk.ram28.share[i];
        tk.dirty=1;
    }
    irq=plat_lock();
    busy_t=0;
    plat_unlock(irq);
    return 1;
}
static void memory_button28(int b) {
    int l=LANE(tk.ram28.pad);
    if (b==B_GLO) {tk.ram28.help^=1;return;}
    tk.ram28.help=0;
    if (b==B_OCTUP || b==B_OCTDN) {
        tk.ram28.share[l&1]=b==B_OCTDN?100:l<2?200:0;
        return;
    }
    if (b!=B_SEL && b!=B_HOME && b!=B_EDIT && b!=B_LFO) {
        app_say("GLO for help","");
        return;
    }
    if (b==B_SEL && !move_memory28()) return;
    tk.ram28.open=0;
    if (tk.page==FILES) {
        if (b==B_SEL) tk.target=tk.ram28.pad;
        if (region.active) region_fit();
        else arm_cue();
    } else if (b==B_SEL) {
        tk.groupPad=0;
        song.pick[l]=tk.ram28.pad/4;
        G(USER)=song.slot=l;
    }
}
