/* SPDX-License-Identifier: MPL-2.0 */
static const uint8_t order11[X_COUNT] = {
    X_TRACK, X_FILTER,X_RESO,X_SYNC,X_ISO,X_DJ,
    X_SCATTER,X_DOWN,X_WAVE,X_SPACE,X_SIDE,X_COIL,X_COMB,X_STOP,X_TAPE,X_GLIDE,
    X_SUPER,X_WARM,X_VINYL,X_SX,X_CASS,X_LOFI,X_VERB,X_CHORUS,X_ENSEMBLE,X_FLANGE,
    X_PHASE,X_WAH,X_SLICE,X_TREM,X_DUAL,X_HYPER,X_RING,X_BIT,X_OD,X_DIST,X_EQ,
    X_COMP,X_AUTO,X_VOC,X_AMP,
    X_PITCH,X_FUZZ,X_OCT,X_NOISE,X_RADIO,X_VOICE,X_CENTER,X_SUB,X_BPM
};
static int number11(int id) {
    for (int i=0;i<X_COUNT;i++)
        if (order11[i]==id) return i;
    return 0;
}
static int current11(void) {
    return tk.bus ? rack_t.post[tk.bus-1] : rack_t.id;
}
static int route19(void) {
    if (!tk.bus) return rack_t.mask;
    if (tk.bus==1 && rack_t.parallel && rack_t.id) return 15^rack_t.mask;
    return 15;
}
static int enabled11(void) {
    int on=tk.bus ? (rack_t.enabled>>(tk.bus-1))&1 : rack_t.on;
    return current11() && !tk.fxOff && route19() && (on!=tk.fxGrab);
}
static uint8_t *knobs11(void) {
    return tk.bus ? rack_t.params[tk.bus-1] : rack_t.knob[rack_t.id];
}
static void choose11(int id) {
    tk.fxMute=tk.fxGrab=tk.focus=tk.motionRec=tk.fxAssign=0;
    tk.dirty=tk.redraw=1;
    rack_t.id=id;
}
static int turn11(int role,int d) {
    int id=current11();
    if (!tk.bus && tk.fxAssign==1 && role==EN_SELECT && canMorph32()) {
        unsigned irq=plat_lock();
        blend32(clamp(morph32.pos+d,0,100));
        plat_unlock(irq);
        char pos[8]; num_t(pos,morph32.pos);
        app_say("Morph A-B",pos);
        return 1;
    }
    if (tk.fxAssign==2) tk.fxAssign=0;
    if (tk.bus && (role==EN_ALGO || role==EN_PRESET)) {
        if (tk.bus==1) {
            int from=second_index(id),pos=(from+d*(role==EN_ALGO?1:5))%10;
            if (pos<0) pos+=10;
            if (pos==from) return 1;
            for (int i=0;i<4;i++) second19.knob[from][i]=rack_t.params[0][i];
            second19.valid|=BIT_T(from);
            id=bus2list[pos];
            unsigned irq=plat_lock();
            tk.fxGrab=0;
            rack_t.post[0]=id;
            for (int i=0;i<4;i++) rack_t.params[0][i]=
                (second19.valid&BIT_T(pos)) ? second19.knob[pos][i] : fxbook[id].init[i];
            rack_t.enabled=(rack_t.enabled&6) | (id!=0);
            plat_unlock(irq);
            tk.dirty=1;
            tk.focus=0;
        }
        return 1;
    }
    if (!id && role==EN_PRESET) return 0;
    if (role==EN_ALGO || role==EN_PRESET) {
        int n=(number11(id)+d*(role==EN_ALGO?1:5))%X_COUNT;
        choose11(order11[n<0?n+X_COUNT:n]);
        return 1;
    }
    if (!id) return tk.bus!=0;
    int j=role==EN_SELECT?tk.focus:role-EN_K1;
    if (j<0 || j>=4) return 1;
    tk.focus=j;
    int last=0;
    if ((id==X_DJ || id==X_BPM) && j==2) last=1;
    if (!j && (id==X_SYNC || id==X_SPACE)) last=15;
    if (!j && id==X_SLICE) last=31;
    if (!j && id==X_SCATTER) last=9;
    if (j==1 && id==X_BPM) last=8;
    if (j==2 && (id==X_TREM || id==X_SCATTER)) last=1;
    if ((!j && id==X_BPM) || (j==1 && (id==X_SLICE || id==X_DOWN || id==X_STOP))) last=5;
    unsigned irq=plat_lock();
    uint8_t *v=knobs11();
    if (last)
        v[j]=(clamp(index11(v[j],last)+d,0,last)*100+last/2)/last;
    else
        v[j]=clamp(v[j]+(role==EN_SELECT?1:2)*d,0,100);
    if (tk.motionRec && tk.play) {
        int step=tk.step;
        if (rack_t.motion!=id) rack_t.steps=0;
        rack_t.motion=id;
        rack_t.steps|=BIT_T(step);
        for (int i=0;i<4;i++) rack_t.moves[step][i]=v[i];
    }
    plat_unlock(irq);
    tk.dirty=1;
    return 1;
}
static int button11(int b) {
    if (tk.fxAssign==1 && !tk.bus && b==B_ENV) {
        punch32.depth=punch32.depth ? 0 : 65;
        tk.fxAssign=0;
        app_say("Auto Punch",punch32.depth?"65%":"Off");
        return 1;
    }
    if (tk.fxAssign==1 && !tk.bus && rack_t.id && (b==B_OCTDN || b==B_OCTUP)) {
        capture32(b==B_OCTUP);
        return 1;
    }
    if (b==B_PLAY) {
        transport12(!tk.play,0,0);
    } else if (b==B_OCTDN || b==B_OCTUP) {
        tk.bus=(tk.bus+(b==B_OCTUP ? 1:3))%4;
        tk.motionRec=tk.fxAssign=tk.fxGrab=tk.focus=tk.fxMute=0;
    } else if (b==B_ARP && !tk.bus && rack_t.id) {
        tk.fxAssign=tk.fxAssign!=1;
    } else if (b==B_GLO && tk.bus==1) {
        rack_t.parallel^=1;
        tk.dirty=1;
    } else if (b==B_ENV && !tk.bus && rack_t.id) {
        tk.fxMute=1;
    } else if (b==B_EDIT && !current11()) {
        if (tk.bus) app_say("ALGO picks FX","");
        else { tk.fxOff=!tk.fxOff; app_say(tk.fxOff?"FX bypass":"FX on",""); }
    } else if (b==B_EDIT && current11()) {
        if (tk.bus) rack_t.enabled^=BIT_T(tk.bus-1);
        else rack_t.on^=1;
        tk.dirty=1;
    } else if (b==B_SEL && (tk.bus || rack_t.id)) {
        rack_t.safe^=1;
        tk.dirty=1;
        app_say(rack_t.safe?"FX Limit on":"FX Limit off","");
    } else if (b==B_REC && !tk.bus && !rack_t.id) {
        app_say("ALGO picks FX","");
    } else if (b==B_REC && tk.bus) {
        app_say("Motion on BUS 1","");
    } else if (b==B_REC && rack_t.id) {
        if (tk.play) {
            tk.motionRec=!tk.motionRec;
        } else if (rack_t.steps && rack_t.motion==rack_t.id) {
            if (tk.fxAssign==2) {
                rack_t.steps=rack_t.motion=0;
                tk.fxAssign=0;
                tk.dirty=1;
                app_say("Motion cleared","");
            } else tk.fxAssign=2;
        } else app_say("PLAY then REC","");
    } else {
        tk.motionRec=tk.fxAssign=tk.fxGrab=tk.fxMute=0;
        if (b==B_FX) tk.bus=0;
        return 0;
    }
    return 1;
}
static int key11(int k) {
    const uint8_t black[11]=PLAT_BLACK_KEYS;
    for (int i=0;i<11;i++) {
        if (k!=black[i]) continue;
        tk.pads|=BIT_T(k);
        tk.notice=0; tk.redraw=1;
        if (i<5) {
            tk.bus=0;
            if (tk.fxAssign==1 && rack_t.id) {
                rack_t.direct[i]=rack_t.id;
                app_say("Direct FX saved","");
                tk.fxAssign=0;
            } else {
                choose11(rack_t.direct[i]);
                rack_t.on=1;
                tk.fxOff=0;
            }
        } else if (i==5) {
            tk.fxOff=!tk.fxOff;
            return 1;
        } else if (i==6) {
            tk.fxGrab=1;
            return 1;
        } else {
            if (tk.bus>1 || (tk.bus && (!rack_t.parallel || !rack_t.id))) {
                app_say("Route on BUS 1","");
                return 1;
            }
            rack_t.mask^=BIT_T(i-7);
        }
        tk.dirty=1;
        return 1;
    }
    return 0;
}
