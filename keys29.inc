/* SPDX-License-Identifier: MPL-2.0
 * Bus 1 performance keyboard. Ten programs and five groups leave the
 * last white key free for listening. The normal FX page still plays pads.
 */
static const uint8_t programs29[5][10]={
    {X_DJ,X_BPM,X_SCATTER,X_STOP,X_DOWN,X_TAPE,X_GLIDE,X_SYNC,X_SPACE,X_SLICE},
    {X_FILTER,X_SUPER,X_RESO,X_ISO,X_EQ,X_COMP,X_WAH,X_WARM,X_CENTER,X_SUB},
    {X_VINYL,X_SX,X_CASS,X_LOFI,X_BIT,X_RADIO,X_NOISE,X_OD,X_DIST,X_FUZZ},
    {X_VERB,X_CHORUS,X_ENSEMBLE,X_FLANGE,X_PHASE,X_TREM,X_WAVE,X_SIDE,X_COIL,X_COMB},
    {X_PITCH,X_OCT,X_DUAL,X_HYPER,X_RING,X_AUTO,X_VOC,X_VOICE,X_AMP,X_TRACK}
};
static int white29(int k) {
    for (int j=0;j<16;j++) if (k==whites[j]) return j;
    return -1;
}
static int black29(int k) {
    const uint8_t black[11]=PLAT_BLACK_KEYS;
    for (int j=0;j<11;j++) if (k==black[j]) return j;
    return -1;
}
static int index29(int id) {
    for (int j=0;j<50;j++) if (programs29[j/10][j%10]==id) return j;
    return 0;
}
static void switch29(int id,int on,int dry) {
    unsigned irq=plat_lock();
    tk.fxGrab=tk.motionRec=tk.fxAssign=tk.focus=0;
    tk.fxOff=dry;
    rack_t.on=on;
    rack_t.id=id;
    plat_unlock(irq);
    tk.redraw=1;
}
static void back29(void) {
    if (!tk.k29.count) return;
    tk.k29.count=0;
    switch29(tk.k29.id,tk.k29.on,tk.k29.dry);
}
static void close29(void) {
    back29();
    tk.k29.open=tk.k29.jump=tk.k29.help=tk.k29.arm=0;
}
static void open29(void) {
    tk.k29.arm=tk.k29.help=0;
    tk.k29.open=1;
    tk.bus=tk.motionRec=tk.fxMute=tk.fxAssign=tk.fxGrab=tk.focus=0;
    if (rack_t.id) tk.k29.bank=index29(rack_t.id)/10;
    tk.redraw=1;
}
static void push29(int k,int id) {
    if (!tk.k29.hold) {
        int toggle=id && rack_t.id==id && rack_t.on && !tk.fxOff;
        switch29(id,!toggle,0);
        tk.dirty=1;
        return;
    }
    int n=tk.k29.count;
    if (n>=15) return;
    if (!n) {
        tk.k29.id=rack_t.id;
        tk.k29.on=rack_t.on;
        tk.k29.dry=tk.fxOff;
    }
    // Store actual ids, not bank positions. A page may turn mid-chord.
    tk.k29.order[n]=k;
    tk.k29.fx[n]=id;
    tk.k29.count=n+1;
    switch29(id,1,0);
}
static void lift29(int k) {
    int n=tk.k29.count;
    for (int i=0;i<n;i++) if (tk.k29.order[i]==k) {
        if (n==1) {back29();return;}
        for (int j=i;j<n-1;j++) {
            tk.k29.order[j]=tk.k29.order[j+1];
            tk.k29.fx[j]=tk.k29.fx[j+1];
        }
        tk.k29.count=--n;
        if (i==n) switch29(tk.k29.fx[n-1],1,0);
        return;
    }
}
static void effect_key29(int k,int velocity) {
    int w=white29(k),b=black29(k);
    tk.pads|=BIT_T(k);
    tk.notice=tk.k29.help=0;
    tk.redraw=1;
    if (w==15) {
        if (!G(LOCAL)) app_say("Local off","");
        else if (!ramclip[ID_T].len) app_say("Empty pad",padname[ID_T]);
        else queue_pad(PERFSRC,P(ROOT),velocity,ID_T);
    } else if (w>=10) {
        tk.k29.bank=w-10;
        tk.fxAssign=0;
    } else if (w>=0) push29(k,programs29[tk.k29.bank][w]);
    else if (b>=0 && b<5 && tk.fxAssign!=1) {
        int id=rack_t.direct[b];
        tk.k29.bank=index29(id)/10;
        push29(k,id);
    } else {
        if (b==5) back29();
        key11(k);
    }
}
static int effect_button29(int b) {
    if (b==B_GLO) {tk.k29.help=(tk.k29.help+1)%3;return 1;}
    tk.k29.help=0;
    if (b==B_OCTUP || b==B_OCTDN) {
        tk.k29.bank=(tk.k29.bank+(b==B_OCTUP?1:4))%5;
        tk.fxAssign=0;
        return 1;
    }
    if (b==B_ENV) {
        back29();
        tk.k29.hold^=1;
        tk.fxAssign=0;
        return 1;
    }
    if (b==B_FX || b==B_LFO) {close29();tk.fxAssign=0;return 1;}
    if (b==B_HOME) {page_t(MAIN);return 1;}
    if (b==B_PLAY) return button11(b);
    if (tk.k29.count) {app_say("Release FX keys","");return 1;}
    if (b==B_ARP && !rack_t.id) {app_say("Pick an FX","");return 1;}
    if (b==B_SEL && !rack_t.id) {app_say("Pick an FX","");return 1;}
    if (b==B_REC) {app_say("FX exits to Motion","");return 1;}
    if (b==B_SEQ || b==B_SAVE) {close29();return 0;}
    return button11(b);
}
static int effect_turn29(int role,int d) {
    tk.k29.help=0;
    if (role==EN_PRESET) {
        tk.k29.bank=(tk.k29.bank+5+d%5)%5;
        tk.fxAssign=0;
        return 1;
    }
    if (role==EN_ALGO) {
        if (tk.k29.count) {app_say("Release FX keys","");return 1;}
        int n=(index29(rack_t.id)+50+d%50)%50;
        tk.k29.bank=n/10;
        switch29(programs29[n/10][n%10],1,0);
        tk.dirty=1;
        return 1;
    }
    return 0;
}
// Piano shortcut layer: step selection never writes or erases a note.
// ARP can be tapped once or held across several navigation gestures.
static void jump29(int k) {
    tk.pads|=BIT_T(k);
    tk.redraw=1;
    tk.notice=sq.help26=0;
    int w=white29(k),b=black29(k);
    if (w>=0) {
        if (w>=G(LENGTH)) {app_say("Outside pattern","");return;}
        step26(w-tk.cursor);
        if (!tk.play && !(mix15.options&SILENT17)) {
            int at=cell26(),id=ID_T;
            if (main12(at,id)) preview26(CELL(tk.cursor),vel12(at,id));
            for (int i=0;i<EXTRAS;i++) {
                const Layer *e=bank12.layer+i;
                if (member26(e,at,id)) preview26(e->note,e->velocity);
            }
        }
    } else if (b==0 || b==1) step26(b?G(LENGTH):-G(LENGTH));
    else if (b==2 || b==3) turn26(EN_PRESET,b==2?-1:1);
    else if (b==4) step26(1);
    else if (b==5 || b==6) {travel28(b==6,1);focus26();}
    else if (b>=7) {
        int len=note12(cell26(),ID_T)?length26(cell26(),ID_T):sq.len26;
        edit26(1,(1<<(b-7))-len);
    }
    tk.k29.jump=(tk.btn&BIT_T(B_ARP))?2:0;
}
