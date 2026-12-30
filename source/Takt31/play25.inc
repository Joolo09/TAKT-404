/* SPDX-License-Identifier: MPL-2.0
 * Performance modes record plain pitch and velocity into the existing sequencer.
 * No extra project fields. All UI state is reset on boot. */
enum { LEVELS25=1, SCALE25=2, LINK25=3 };
static const char *const names25[]={"Minor","Major","Min pent","Maj pent","Blues","Dorian"};
static const uint8_t degrees25[][8]={
    {7,0,2,3,5,7,8,10}, {7,0,2,4,5,7,9,11},
    {5,0,3,5,7,10}, {5,0,2,4,7,9}, {6,0,3,5,6,7,10}, {7,0,2,3,5,7,9,10}
};
static int pitch25(int i) {
    const uint8_t *d=degrees25[tk.scale25];
    return P(ROOT)+12*(tk.oct25+i/d[0])+d[1+i%d[0]];
}
static void range25(void) {
    tk.oct25=clamp(tk.oct25,-3,3);
    while (pitch25(15)>127) --tk.oct25;
    while (pitch25(0)<1) ++tk.oct25;
}
static void enter25(int mode) {
    int id=tk.groupPad?tk.groupPad-1:ID_T;
    if (tk.keys || tk.roll || tk.arp || tk.padRec || sq.chain || sq.queued>=0) {
        app_say("Release keys / stop",""); return;
    }
    if (!ramclip[id].len || song.mode[id]==SLICE) {
        app_say(ramclip[id].len?"Exit Slice first":"Empty pad",padname[id]); return;
    }
    if (ID_T!=id) tk.dirty=1;
    song.pick[LANE(id)]=id/4;
    song.slot=G(USER)=LANE(id);
    tk.groupPad=tk.tempoUntil=0;
    tk.perf25=mode;
    tk.link25=BIT_T(id);
    tk.last25=0;
    range25();
}
static int button25(int b) {
    if (b==B_HOME) {
        tk.perf25=0;
        tk.rec=tk.padRec=0;
        if (sq.pre) transport12(0,0,0);
    } else if (b==B_OCTDN || b==B_OCTUP) {
        if (tk.perf25==SCALE25) {
            tk.oct25+=b==B_OCTDN?-1:1;
            range25();
        } else app_say("LFO for Scale","");
    } else if (b==B_ENV || b==B_LFO) enter25(b==B_ENV?LEVELS25:SCALE25);
    else if (b==B_REC || b==B_PLAY) return 0;
    else app_say("HOME to pads","");
    return 1;
}
static int linked25(void) {
    int count=0;
    for (int i=0;i<16;i++) if (tk.link25&BIT_T(i)) count++;
    return count;
}
static void link_key25(int j,int vel) {
    tk.redraw=1;
    tk.notice=0;
    if (j!=ID_T) {
        if (tk.padRec) { app_say("Play pad",padname[ID_T]);return; }
        if (tk.link25&BIT_T(j)) {tk.link25^=BIT_T(j);return;}
        if (!ramclip[j].len || song.mode[j]==SLICE) {app_say("Use a full pad","");return;}
        if (linked25()>=4) {app_say("Max 4 pads","");return;}
        for (int i=0;i<16;i++) if ((tk.link25&BIT_T(i)) && song.group[j] &&
                                    song.group[i]==song.group[j]) {
            app_say("Same mute group","");return;
        }
        tk.link25|=BIT_T(j);
        return;
    }
    // A linked attack is one gesture. Never publish only half of a chord.
    unsigned irq=plat_lock();
    int count=linked25();
    if (G(LOCAL) && qw-qr+count>64) {plat_unlock(irq);app_say("Queue busy","");return;}
    // Reserve for the worst case, including hits shifted off the grid.
    if (tk.padRec && layercount12(-1)+count>EXTRAS) {
        plat_unlock(irq);app_say("Layer memory full","");return;
    }
    for (int i=0;i<16;i++) if (tk.link25&BIT_T(i)) {
        int note=song.p[LANE(i)][ROOT];
        if (G(LOCAL)) queue_pad(PERFSRC,note,vel,i);
        if (tk.padRec) record12(i,note,vel);
    }
    plat_unlock(irq);
}
static void perform25(int k,int vel) {
    int j=0;
    while (j<16 && whites[j]!=k) ++j;
    if (j==16) { tk.pads|=BIT_T(k);return; }
    if (tk.perf25==LINK25) {
        tk.pads|=BIT_T(k);
        link_key25(j,vel);
        return;
    }
    int note=P(ROOT);
    if (tk.perf25==LEVELS25) vel=7+8*j;
    else note=pitch25(j);
    tk.notice=0; tk.redraw=1; tk.last25=j+1;
    tk.held[k]=note;
    tk.volume[k]=vel;
    tk.outch[k]=G(PORT)?0:G(TX);
    send_key_t(k,1);
    // Audition using sequencer dynamics even at velocities below 64.
    if (G(LOCAL)) queue_pad(PERFSRC,note,vel,ID_T);
    if (tk.padRec) {
        unsigned irq=plat_lock();
        record12(ID_T,note,vel);
        plat_unlock(irq);
    }
}
// The preview masks contain ONLY missing hits. Existing notes (including
// shifted notes and bursts) play from the normal sequencer exactly once.
static void rhythm25(void) {
    int n=G(LENGTH),p=tk.hits25;
    unsigned mask=0,strong=0;
    for (int i=0,hit=0;i<n;i++) if (i*p%n<p) {
        int j=(i+tk.shift25)%n;
        if (!note12(16*EDITBAR+j,ID_T)) {
            mask|=BIT_T(j);
            if (tk.accent25 && !(hit%tk.accent25)) strong|=BIT_T(j);
        }
        hit++;
    }
    unsigned irq=plat_lock();
    tk.mask25=mask;
    tk.strong25=strong;
    plat_unlock(irq);
}
static void gen_turn25(int role,int d) {
    int n=G(LENGTH);
    if (role==EN_SELECT) role=EN_K2;
    if (role==EN_ALGO) role=EN_K1;
    if (role==EN_K1) tk.hits25=clamp(tk.hits25+d,1,n);
    if (role==EN_K2) tk.shift25=(tk.shift25+n+d%n)%n;
    if (role==EN_K3) tk.accent25=clamp(tk.accent25+d,0,8);
    if (role==EN_K4) tk.vel25=clamp(tk.vel25+2*d,3,127);
    if (role>=EN_K1 && role<=EN_K4) tk.focus=role-EN_K1;
    rhythm25();
}
static void gen_button25(int b) {
    if (b==B_PLAY) {transport12(!tk.play,0,0);return;}
    if (b!=B_HOME && b!=B_SEQ && b!=B_LFO && b!=B_GLO && b!=B_EDIT) {
        app_say("EDIT add / HOME exit",""); return;
    }
    if (tk.play) transport12(0,0,0);
    if (b==B_EDIT) {
        int bar=EDITBAR,extra=0;
        if (!tk.mask25) { app_say("No new hits","");return; }
        for (int j=0;j<G(LENGTH);j++)
            if ((tk.mask25&BIT_T(j)) && song.grid[bar][song.slot][j]) ++extra;
        if (layercount12(-1)+extra>EXTRAS) { app_say("Layer memory full","");return; }
        // Transport stopped, no MIDI recording. Group all additions as one undo.
        sq.undoPass=0;
        for (int j=0;j<G(LENGTH);j++) if (tk.mask25&BIT_T(j))
            put12(16*bar+j,ID_T,P(ROOT),velocity25(j),0,1);
        sq.undoPass=0;
        app_say("Added / B6 undo","");
    }
    tk.gen25=sq.setup=0;
    tk.focus=0;
}
