/* SPDX-License-Identifier: MPL-2.0
 * Pad and audition gains have a single source of truth in the project.
 * The sound check overlay keeps the current browser or pad context alive.
 */
static void trim28(int k,int d) {
    int prior=boost17(k),next=clamp(prior+d,0,3);
    if (next==prior) return;
    int shift=2*k;
    mix15.options=(mix15.options&~(3<<shift)) | (((next+2-k)&3)<<shift);
    tk.dirty=1;
}
static void open_sound28(void) {
    if (tk.groupPad) {
        int id=tk.groupPad-1;
        song.pick[LANE(id)]=id/4;
        G(USER)=song.slot=LANE(id);
        tk.groupPad=0;
    }
    meter28.peak[0]=meter28.peak[1]=meter28.limit=0;
    tk.sound28.help=0;
    tk.sound28.open=1;
}
static void sound_turn28(int role,int d) {
    tk.sound28.help=0;
    if (role==EN_K1 || role==EN_K2) trim28(role-EN_K1,d);
    else if (role==EN_K3) {
        song.previewGain=clamp(song.previewGain+2*d,0,100);
        tk.dirty=1;
    } else if (role==EN_K4 || role==EN_ALGO) {
        if (hq28()==(d>0)) return;
        settings28(&rack_t);
        rack_t.options28^=1;
        tk.dirty=1;
    } else if (role==EN_SELECT && tk.page==FILES)
        browser_move(d);
    else if (role==EN_SELECT) {
        G(BPM)=clamp(G(BPM)+d,40,240);
        tk.dirty=1;
    } else if (role==EN_PRESET) {
        int id=(ID_T+PADS+d%PADS)%PADS;
        song.pick[LANE(id)]=id/4;
        G(USER)=song.slot=LANE(id);
    }
}
static void sound_button28(int b) {
    if (b==B_GLO) {tk.sound28.help^=1;return;}
    tk.sound28.help=0;
    if (b==B_HOME || b==B_EDIT || b==B_ENV || b==B_OCTDN) {
        tk.sound28.open=0;
        return;
    }
    if (b==B_PLAY) {transport12(!tk.play,0,0);return;}
    if (b==B_FX) {sound_turn28(EN_K4,hq28()?-1:1);return;}
    if (b==B_SEL || b==B_REC) {
        if (tk.page==FILES && b==B_REC) {
            if (!tk.connected || !tk.count || br.isdir[tk.file] || seeking_t()) {
                app_say("Select a WAV","");return;
            }
            stop_cue();
            cue.armed=cue.force=1;
            cue.due=plat_ms();
        } else if (!G(LOCAL)) app_say("Local off","MIDI settings");
        else if (ramclip[ID_T].len) queue_pad(PERFSRC,P(ROOT),110,ID_T);
        else app_say("Empty pad",padname[ID_T]);
        return;
    }
    app_say("GLO for help","");
}
