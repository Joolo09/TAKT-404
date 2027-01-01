/* SPDX-License-Identifier: MPL-2.0
 * Keyboard feedback is independent of OLED redraw and uses the board's
 * three hardware levels. Reprogram the matrix only for changed masks. */
typedef struct { uint32_t at,buttons,bright,mid,dim; int level,valid; } Light13;
static Light13 lights13;
static unsigned step_lights15(int b,int id) {
    unsigned mask=0;
    for (int j=0;j<16;j++) if (main12(b*16+j,id)) mask|=BIT_T(j);
    for (int i=0;i<EXTRAS;i++) {
        const Layer *e=bank12.layer+i;
        if (e->note && e->at/16==b && (e->padTick&15)==id) mask|=BIT_T(e->at%16);
    }
    return mask;
}
static void update_lights13(uint32_t now) {
    lights13.at=now;
    uint32_t keys=tk.keys,btn=tk.btn,mid=0;
    static const int pagebtn[] = {B_HOME, B_EDIT, B_ENV, B_FX,  B_LFO, B_ARP,
                                  B_SEQ,  B_GLO,  B_GLO, B_GLO, B_SEL};
    uint32_t led = btn | BIT_T(pagebtn[tk.page]) | (tk.dirty ? BIT_T(B_SAVE) : 0) |
                   (tk.play ? LED_PLAY_GREEN : 0) | (tk.rec || tk.loading || tk.bouncing ? BIT_T(B_REC) : 0) |
                   (tk.arp ? BIT_T(B_ARP) : 0);
    uint32_t dim=0;
    const uint8_t black[11]=PLAT_BLACK_KEYS;
    const int live=tk.page==STEPS && sq.view==LIVE12;
    const int pads=tk.page==MAIN && IS_PADS && !tk.groupPad && !tk.perf25;
    const int sounds=pads || live || (tk.page==TRIM && !chop.parts && IS_PADS && CURRENT_MODE!=SLICE) || (tk.page==FXPAGE && IS_PADS && !tk.dj && !tk.k29.open);
    if (tk.nav30.open==RESET33) {
        led|=BIT_T(B_SAVE)|BIT_T(B_HOME);
    } else if (tk.nav30.open) {
        int n=tk.nav30.open==LAUNCH30?12:tk.nav30.open==GUIDE30?6:tk.nav30.open==INFO31?2:tk.nav30.open==SYSTEM31?5:4;
        for (int j=0;j<n;j++) mid|=BIT_T(whites[j]);
        keys|=BIT_T(whites[(tk.nav30.open==GUIDE30 || tk.nav30.open==INFO31)?tk.nav30.tip:tk.nav30.pick]);
        for (int j=0;j<3;j++) dim|=BIT_T(black[j]);
        if ((tk.nav30.open==CONFIG30 || tk.nav30.open==SYSTEM31) && prefs31()!=tk.nav30.saved) led|=BIT_T(B_SAVE);
        led|=BIT_T(B_SEL);
    } else if (tk.sound28.open) {
        led=btn|BIT_T(B_SEL)|BIT_T(B_GLO)|(hq28()?BIT_T(B_FX):0)|
            (tk.play?LED_PLAY_GREEN:0)|(tk.page==FILES?BIT_T(B_REC):0);
        for (int p=0;p<PADS;p++) {
            if (ramclip[p].len) mid|=BIT_T(whites[p]);
            if (pad_mask&BIT_T(p)) keys|=BIT_T(whites[p]);
        }
        keys|=BIT_T(whites[ID_T]);
    } else if (tk.ram28.open) {
        led=btn|BIT_T(B_SEL)|BIT_T(B_OCTUP)|BIT_T(B_OCTDN)|BIT_T(B_GLO);
        for (int p=0;p<PADS;p++) if (ramclip[p].len) mid|=BIT_T(whites[p]);
        keys|=BIT_T(whites[tk.ram28.pad]);
    } else if (pr.open && pr.confirm>=3) {
        led=btn | BIT_T(B_HOME) | (pr.confirm==3 ? LED_PLAY_GREEN : BIT_T(pr.confirm==5?B_FX:B_SEQ));
        if (pr.confirm==3) keys |= BIT_T(whites[bank12.selected]);
    } else if (pr.open) {
        led = btn | BIT_T(B_SAVE);
        if (pr.pair && !pr.naming) led|=BIT_T(pr.previous?B_OCTUP:B_OCTDN);
        for (int i = 0; i < PADS; i++)
            if (pr.used & BIT_T((pr.slot > 16 ? 16 : 0) + i))
                dim |= BIT_T(whites[i]);
        if (pr.slot)
            keys |= BIT_T(whites[(pr.slot - 1) % PADS]);
    } else if (chop.parts) {
        for (int j=0;j<chop.parts;j++) mid|=BIT_T(whites[j]);
        keys|=BIT_T(whites[chop.part]);
        led|=BIT_T(B_OCTUP);
        if (lab27.open) {
            led|=BIT_T(B_LFO);
            if (lab27.reverse) led|=BIT_T(B_FX);
            if (lab27.trim) led|=BIT_T(B_ENV);
            if (lab27.loop28) led|=BIT_T(B_SEQ);
            if (lab27.dc28) led|=BIT_T(B_ARP);
            if (ear.playing) led|=LED_PLAY_GREEN;
            if (!lab27.part) keys=0;
        } else if (chop.edit) {
            led|=BIT_T(B_ENV)|BIT_T(B_GLO);
            if (chop.zoom28) led|=BIT_T(B_ARP);
        }
        if (lab27.saving) led=BIT_T(B_SAVE)|BIT_T(B_HOME);
        else if (tk.replace && tk.notice) led|=BIT_T(tk.replace-1);
    } else if (tk.dj) {
        for (int i = 0; i < 5; i++)
            dim |= BIT_T(black[i]);
        for (int i = 0; i < PADS; i++)
            if (ramclip[i].len)
                mid |= BIT_T(whites[i]);
        keys |= BIT_T(whites[tk.deckPad]);
        if (deck_cut) keys|=BIT_T(black[3]);
    } else if (tk.page==FXPAGE) {
        if (tk.k29.open) {
            led|=BIT_T(B_GLO);
            if (tk.k29.hold) led|=BIT_T(B_ENV);
            if (enabled11()) led|=BIT_T(B_EDIT);
            for (int j=0;j<10;j++) {
                unsigned bit=BIT_T(whites[j]);
                if (programs29[tk.k29.bank][j]!=rack_t.id) dim|=bit;
                else if (enabled11() || !rack_t.id) keys|=bit;
                else mid|=bit;
            }
            for (int j=10;j<15;j++) mid|=BIT_T(whites[j]);
            keys|=BIT_T(whites[10+tk.k29.bank]);
            if (ramclip[ID_T].len) mid|=BIT_T(whites[15]);
        }
        if (tk.motionRec) led |= BIT_T(B_REC);
        for (int i=0;i<11;i++) dim|=BIT_T(black[i]);
        if (tk.fxOff) keys|=BIT_T(black[5]);
        if (tk.fxGrab) keys|=BIT_T(black[6]);
        for (int i=0;i<4;i++)
            if (route19() & BIT_T(i)) keys|=BIT_T(black[i+7]);
        for (int i=0;i<5;i++)
            if (rack_t.direct[i]==rack_t.id) keys|=BIT_T(black[i]);
            else dim|=BIT_T(black[i]);

    } else if (part28.open) {
        led|=BIT_T(B_GLO)|BIT_T(B_REC);
        if (part28.copied) led|=BIT_T(B_FX);
        if (part28.preview) led|=BIT_T(B_SEL);
        if (sq.pos28) led|=BIT_T(B_OCTDN);
        if (sq.pos28<sq.count28) led|=BIT_T(B_OCTUP);
        for (int j=0;j<G(LENGTH);j++) {
            if (part28.masks[j]) mid|=BIT_T(whites[j]);
            else if (!(j%4)) dim|=BIT_T(whites[j]);
        }
        if (tk.play) keys|=BIT_T(whites[tk.step]);
        if (!tk.play || now%400<200) keys|=BIT_T(whites[tk.cursor]);
    } else if (tk.page==STEPS && tk.k29.jump) {
        led|=BIT_T(B_ARP);
        unsigned steps=step_lights15(EDITBAR,ID_T);
        for (int j=0;j<G(LENGTH);j++) {
            if (steps&BIT_T(j)) mid|=BIT_T(whites[j]);
            else dim|=BIT_T(whites[j]);
        }
        for (int j=0;j<11;j++) dim|=BIT_T(black[j]);
        keys|=BIT_T(whites[tk.cursor]);
    } else if (tk.page==STEPS && sq.view==PIANO26) {
        if (sq.write26) led|=BIT_T(B_REC);
        led|=BIT_T(B_ENV);
        int root=53+12*sq.oct26,at=cell26(),id=ID_T;
        for (int k=0;k<NKEYS;k++) if ((root+k)%12==0) dim|=BIT_T(k);
        if (main12(at,id)) {
            int k=CELL(tk.cursor)-root;
            if (k>=0 && k<NKEYS) mid|=BIT_T(k);
        }
        for (int j=0;j<EXTRAS;j++) {
            Layer *e=bank12.layer+j;
            int k=e->note-root;
            if (member26(e,at,id) && k>=0 && k<NKEYS) mid|=BIT_T(k);
        }
        int k=sq.pitch26-root;
        if (k>=0 && k<NKEYS) keys|=BIT_T(k);
    } else if (tk.gen25) {
        led|=BIT_T(B_LFO)|BIT_T(B_EDIT);
        unsigned old=step_lights15(EDITBAR,ID_T);
        for (int j=0;j<G(LENGTH);j++) {
            if (tk.mask25&BIT_T(j)) mid|=BIT_T(whites[j]);
            if (old&BIT_T(j)) dim|=BIT_T(whites[j]);
        }
        if (tk.play) keys|=BIT_T(whites[tk.step]);
    } else if (tk.perf25) {
        if (tk.perf25==LINK25) {
            led|=BIT_T(B_FX);
            for (int j=0;j<16;j++) {
                if (ramclip[j].len) dim|=BIT_T(whites[j]);
                if (tk.link25&BIT_T(j)) mid|=BIT_T(whites[j]);
            }
            keys|=BIT_T(whites[ID_T]);
        } else {
            led|=BIT_T(tk.perf25==SCALE25?B_LFO:B_ENV);
            for (int j=0;j<16;j++) {
                unsigned bit=BIT_T(whites[j]);
                if (tk.perf25==SCALE25 ? j%degrees25[tk.scale25][0]==0 : j>=8) mid|=bit;
                else dim|=bit;
            }
        }
    } else if (tk.groupPad) {
        led |= BIT_T(B_OCTDN);
        int group = song.group[tk.groupPad - 1];
        for (int id = 0; id < PADS; id++)
            if (group && song.group[id] == group)
                dim |= BIT_T(whites[id]);
        keys |= BIT_T(whites[tk.groupPad - 1]);
    } else if (tk.page==STEPS && sq.setup) {
        led|=BIT_T(B_GLO)|BIT_T(B_FX)|BIT_T(B_ENV)|BIT_T(B_LFO);
        if (sq.pos28) led|=BIT_T(B_OCTDN);
        if (sq.pos28<sq.count28) led|=BIT_T(B_OCTUP);
        for (int j=0;j<PADS;j++) if (ramclip[j].len) mid|=BIT_T(whites[j]);
    } else if (tk.page == STEPS) {
        if (sq.view==DETAIL12) led|=BIT_T(B_ENV);
        unsigned steps=(sq.view==TR12 || sq.view==DETAIL12)?step_lights15(EDITBAR,ID_T):0;
        for (int j=0;j<16;j++) {
            int on=sq.view==PAT12 || sq.view==CHAIN12?bank12.len[j]:
                sq.view==LIVE12?ramclip[j].len:(j<G(LENGTH) && (steps&BIT_T(j)));
            if (on && !live) mid|=BIT_T(whites[j]);
            if (sq.view==TR12 || sq.view==DETAIL12) {
                if (j<G(LENGTH) && !(j%4)) dim|=BIT_T(whites[j]);
            }
        }
        if (sq.view==PAT12 || sq.view==CHAIN12) keys|=BIT_T(whites[tk.play?sq.current:bank12.selected]);
        else if (sq.view==LIVE12) keys|=tk.keys;
        else keys|=BIT_T(whites[tk.play?tk.step:tk.cursor]);
        for (int j=0;j<4;j++) if (song.mute&BIT_T(j)) keys|=BIT_T(black[j]);
        if (bank12.click) keys|=BIT_T(black[8]);
        for (int i=0;i<11;i++) if (i!=4 || sq.view==TR12 || sq.view==DETAIL12) dim|=BIT_T(black[i]);
        if (sq.view==PAT12) {
            keys|=BIT_T(black[9]);
            if (sq.queued>=0 && now%320<160) keys|=BIT_T(whites[sq.queued]);
            if (!tk.play) keys|=BIT_T(whites[sq.focus]);
        } else if (sq.view==CHAIN12) keys|=BIT_T(black[10]);
        else if (live) keys|=BIT_T(black[7]);
        else if (sq.view==DETAIL12) keys|=BIT_T(black[6]);
    } else if (pads) {
        for (int j=0;j<11;j++) dim|=BIT_T(black[j]);
        const int mapping[]={0,1,3,2,-1};
        if (mapping[CURRENT_MODE]>=0) mid|=BIT_T(black[mapping[CURRENT_MODE]]);
        if (song.group[ID_T]) mid|=BIT_T(black[4]);
        if (tk.fxOff) keys|=BIT_T(black[5]);
        if (tk.roll) keys|=BIT_T(black[6]);
        for (int j=0;j<4;j++) if (song.mute&BIT_T(j)) keys|=BIT_T(black[7+j]);
        if (hold_mask) led|=BIT_T(B_OCTUP);
    } else if (tk.page==FILES) {
        if (!region.active && G(PORT)) for (int j=0;j<6;j++) dim|=BIT_T(black[j]);
        if (region.active) {
            if (region.loop28) led|=BIT_T(B_SEQ);
            if (region.mode28) led|=BIT_T(B_ENV);
            for (int i=0;i<11;i++) dim|=BIT_T(black[i]);
        }
        for (int i=0;i<PADS;i++) if (ramclip[i].len) mid|=BIT_T(whites[i]);
        keys|=BIT_T(whites[TARGET_T]);
    } else if (tk.page==MAIN || tk.page==ARPSET || CURRENT_MODE==SLICE) {
        for (int i=0;i<16;i++) dim|=BIT_T(whites[i]);
        if (CURRENT_MODE!=SLICE) {
            for (int i=0;i<11;i++) dim|=BIT_T(black[i]);
            for (int i=0;i<NKEYS;i++)
                if ((53+i+12*G(OCT))%12==P(ROOT)%12) mid|=BIT_T(i);
        }
    }
    if (!pr.open && sounds) {
        for (int id=0;id<PADS;id++) {
            unsigned bit=BIT_T(whites[id]);
            if (ramclip[id].len) {
                if (G(LIGHT)==2 && !(song.mute&BIT_T(LANE(id)))) mid|=bit;
                else dim|=bit;
                if (now-attackStamp13[id]<76 && !(song.mute&BIT_T(LANE(id)))) keys|=bit;
            }
            if (hold_mask&BIT_T(id)) keys|=bit;
            if (id==ID_T) {
                if (G(LIGHT)==2 && now%1100<160) keys|=bit;
                else mid|=bit;
            }
        }
    }
    if (tk.page==TRIM && !pr.open && locked15(ID_T)) led|=BIT_T(B_OCTDN);
    int glow=G(LIGHT);
    if (!glow) keys=mid=dim=0;
    mid&=~keys;
    dim&=~(keys|mid);
    if (lights13.valid && lights13.buttons==led && lights13.bright==keys &&
        lights13.dim==dim && lights13.mid==mid && lights13.level==glow) return;
    lights13=(Light13){now,led,keys,mid,dim,glow,1};
    plat_lights(led,keys,(1u<<NB)-1,dim,glow);
    plat_lights_mid(0,mid);
#ifdef PLAT_HOST
    lightUpdates13++;
#endif
}
