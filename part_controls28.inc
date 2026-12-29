/* SPDX-License-Identifier: MPL-2.0 */
static void enter_part28(void) {
    if (tk.rec || tk.arp || tk.keys || sq.advance26 || sq.pre || sq.chain ||
        sq.queued>=0 || sq.current!=bank12.selected) {
        app_say("Stop / release keys","");
        return;
    }
    if (sq.view!=PIANO26) view12(TR12);
    sq.help26=sq.write26=sq.undoPass=0;
    part28.open=1;
    tk.focus=0;
    reset_part28();
}
static void leave_part28(void) {
    unsigned irq=plat_lock();
    part28.open=part28.preview=0;
    plat_unlock(irq);
    part28.help=part28.error=0;
    tk.focus=0;
    if (sq.view==PIANO26) focus26();
}
static void part_turn28(int role,int d) {
    part28.help=0;
    if (role==EN_SELECT) tk.cursor=(tk.cursor+G(LENGTH)+d%G(LENGTH))%G(LENGTH);
    else if (role==EN_ALGO || role==EN_PRESET) {
        if (pending28()) {app_say("SEL apply / ENV reset","");return;}
        if (role==EN_ALGO) tk.bar=(tk.bar+song.bars+d%song.bars)%song.bars;
        else {
            int id=(ID_T+PADS+d%PADS)%PADS;
            song.pick[LANE(id)]=id/4;
            G(USER)=song.slot=LANE(id);
        }
    } else if (role>=EN_K1 && role<=EN_K4) {
        part28.clear=0;
        tk.focus=role-EN_K1;
        switch (tk.focus) {
        case 0: {
            int v=clamp(part28.rotate+d,1-G(LENGTH),G(LENGTH)-1);
            // Follow the same hit when rotating an edited ratchet.
            tk.cursor=(tk.cursor+v-part28.rotate+2*G(LENGTH))%G(LENGTH);
            part28.rotate=v;
            break;
        }
        case 1: part28.transpose=clamp(part28.transpose+d,-24,24);break;
        case 2: part28.velocity=clamp(part28.velocity+2*d,-124,124);break;
        case 3: part28.repeat=clamp(part28.repeat+d,0,4);break;
        }
    }
    prepare_part28();
}
static void part_key28(int k) {
    tk.pads|=BIT_T(k);
    part28.help=tk.notice=0;
    for (int j=0;j<G(LENGTH);j++) if (k==whites[j]) {
        tk.cursor=j;
        prepare_part28();
        return;
    }
    tk.redraw=1;
}
static void part_button28(int b) {
    if (b==B_GLO) {part28.help=(part28.help+1)%3;return;}
    part28.help=0;
    if (b==B_HOME || b==B_SEQ) {leave_part28();return;}
    if (b==B_PLAY) {transport12(!tk.play,0,0);return;}
    if (b==B_SEL) {apply_part28();return;}
    if (b==B_ENV) {reset_part28();return;}
    if (b==B_REC) {
        if (pending28()) {app_say("SEL apply / ENV reset","");return;}
        Phrase28 p;
        int n=collect28(&p,EDITBAR,ID_T);
        if (!n) {app_say("Part empty","");return;}
        __builtin_memcpy(clipboard28.e,p.e,n*sizeof(Layer));
        part28.copied=n;
        part28.copyPad=ID_T;
        app_say("Copied pad",padname[ID_T]);
        return;
    }
    if (b==B_FX) {
        if (!part28.copied) {app_say("REC to copy","");return;}
        if (part28.paste) {reset_part28();return;}
        if (pending28()) {app_say("SEL apply / ENV reset","");return;}
        part28.paste=1;
        prepare_part28();
        if (part28.error==TAKEN28) {
            reset_part28();
            app_say("Choose empty part","");
        }
        return;
    }
    if (b==B_EDIT) {
        int clear=!part28.clear;
        reset_part28();
        part28.clear=clear;
        prepare_part28();
        return;
    }
    if (b==B_OCTDN || b==B_OCTUP) {
        if (pending28()) {app_say("SEL apply / ENV reset","");return;}
        travel28(b==B_OCTUP,1);
        prepare_part28();
        return;
    }
    app_say("GLO for help","");
}
