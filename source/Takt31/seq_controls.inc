/* SPDX-License-Identifier: MPL-2.0 */
static void view12(int view) {
    tk.k29.jump=0;
    if (sq.view==LIVE12 && sq.pre) transport12(0,0,0);
    tk.rec=tk.padRec=0;
    tk.notice=sq.copy=sq.confirm=sq.erase=sq.erasing=0;
    tk.focus=0;
    sq.undoPass=0;
    sq.setup=0;
    sq.view=view;
    if (view==PAT12) sq.focus=bank12.selected;
    if (view==CHAIN12) sq.pos=bank12.used;
    if ((view==TR12 || view==LIVE12) && tk.play && !sq.chain && sq.current!=bank12.selected)
        select12(sq.current);
    tk.redraw=1;
}
#include "piano26.inc"
#include "part_controls28.inc"
static void playLive12(void) {
    if (sq.chain || sq.queued>=0) { app_say("Stop chain first",""); return; }
    if (sq.view!=LIVE12) view12(LIVE12);
    if (sq.pre) { transport12(0,0,0); return; }
    sq.undoPass=0;
    sq.erase=sq.erasing=0;
    tk.rec=!tk.rec;
    if (!tk.play) transport12(1,0,bank12.count);
}
static void assign12(int p,int launch) {
    sq.focus=p;
    if (tk.play) {
        if (p==sq.current) transport12(0,0,0);
        else if (!bank12.len[p]) app_say("Stop to create","");
        else if (launch) sq.queued=sq.queued==p?-1:p;
        return;
    }
    int src=bank12.selected;
    if (sq.copy && bank12.len[p]) { app_say("Pick empty slot",""); return; }
    int create=!bank12.len[p];
    if (create) {
        int count=sq.copy?bank12.len[src]:1,need=layercount12(-1);
        if (sq.copy)
            for (int i=0;i<count;i++) need+=layercount12(bar12(src,i));
        if (need>EXTRAS) { app_say("Layer memory full",""); return; }
        if (!resize12(p,count,0)) return;
        if (sq.copy)
            for (int i=0;i<count;i++) clone12(bar12(src,i),bar12(p,i));
    }
    sq.copy=0;
    select12(p);
    if (create || !launch) view12(TR12);
    else transport12(1,0,0);
}
static void delete12(int p,int confirmed) {
    if (tk.play || !bank12.len[p]) { app_say("Stop / pick pattern",""); return; }
    if (sq.confirm!=p+1 || !confirmed) {
        sq.confirm=p+1;
        app_say("EDIT to delete",padname[p]);
        return;
    }
    sq.confirm=sq.copy=0;
    tk.notice=0;
    int n=0;
    for (int i=0;i<bank12.used;i++)
        if (bank12.order[i]!=p) bank12.order[n++]=bank12.order[i];
    bank12.used=n;
    int other=-1;
    for (int i=0;i<16;i++) if (i!=p && bank12.len[i]) { other=i; break; }
    if (p==bank12.selected && other>=0) select12(other);
    resize12(p,other<0?1:0,1);
    if (other<0) blank12(bar12(p,0));
    sq.focus=bank12.selected;
    app_say("Pattern cleared",padname[p]);
}
static void insert12(int p) {
    if (tk.play) { app_say("Stop to edit",""); return; }
    if (!bank12.len[p]) { app_say("Empty pattern",padname[p]); return; }
    if (bank12.used==16) { app_say("Chain full",""); return; }
    for (int i=bank12.used;i>sq.pos;i--) bank12.order[i]=bank12.order[i-1];
    bank12.order[sq.pos++]=p;
    bank12.used++;
    tk.dirty=1;
}
static void edit12(int knob,int d) {
    int at=16*EDITBAR+tk.cursor,id=ID_T;
    int n=note12(at,id),vel=vel12(at,id),tick=tick12(at,id);
    int oldN=n,oldVel=vel,oldTick=tick;
    if (knob==0) {
        sq.vel=vel=clamp(vel+d*2,3,127);
        if (!n) return;
    } else if (knob==1) {
        if (!n) return;
        tick=clamp(tick+d,0,15);
    }
    else if (knob==3) n=clamp((n?n:P(ROOT))+d,1,127);
    if (n==oldN && vel==oldVel && tick==oldTick) return;
    unsigned now=plat_ms();
    unsigned irq=plat_lock();
    if (now-sq.knobTime>480) sq.undoPass=0;
    sq.knobTime=now;
    unsigned pass=2+knob+4*id+64*at;
    int hits=!!main12(at,id);
    for (int i=0;i<EXTRAS;i++) {
        Layer *e=bank12.layer+i;
        if (e->note && e->at==at && (e->padTick&15)==id) hits++;
    }
    if (hits>1) {
        for (int i=0;i<EXTRAS;i++) {
            Layer *e=bank12.layer+i;
            if (member26(e,at,id) && e->note!=oldN) {
                plat_unlock(irq);
                app_say("Chord  GLO ENV","");
                return;
            }
        }
    }
    if (hits<2) put12(at,id,n?n:P(ROOT),vel,tick,pass);
    else if (knob!=1) {
        // Velocity and pitch change the whole roll without moving its hits.
        if (sq.undoPass!=pass) snapshot12(at/16);
        sq.undoPass=pass;
        if (main12(at,id)) {
            if (knob==0) song.hit[at/16][LANE(id)][at%16]=(id/4<<6)|clamp(vel/2,1,63);
            else song.grid[at/16][LANE(id)][at%16]=n;
        }
        for (int i=0;i<EXTRAS;i++) {
            Layer *e=bank12.layer+i;
            if (!e->note || e->at!=at || (e->padTick&15)!=id) continue;
            if (knob==0) e->velocity=vel; else e->note=n;
        }
        tk.dirty=tk.redraw=1;
    }
    plat_unlock(irq);
    if (hits>1 && knob==1) app_say("Roll timing fixed","");
}
static int enabled17(int row) {
    return !!((mix15.options^SILENT17)&(FOLLOW17<<row));
}
static void set17(int on) {
    if (enabled17(sq.row)==on) return;
    mix15.options^=FOLLOW17<<sq.row;
    tk.dirty=1;
}
static void setup_turn17(int role,int k,int d) {
    if (role==EN_SELECT || role==EN_PRESET) sq.row=clamp(sq.row+d,0,3);
    else if (role==EN_ALGO) set17(d>0);
    else if (k==0 || k==1) {
        trim28(k,d);
    } else if (k==2) {
        int v=clamp(G(LENGTH)+d,1,16);
        if (v==G(LENGTH)) return;
        unsigned irq=plat_lock();
        G(LENGTH)=v;
        tk.cursor%=v;
        tk.step%=v;
        plat_unlock(irq);
        tk.dirty=1;
    } else if (k==3) {
        int v=clamp(bank12.click+d,0,5);
        if (v!=bank12.click) { bank12.click=v; tk.dirty=1; }
    }
}
static void manual_bar17(int bar) {
    if (bar==tk.bar) return;
    if (mix15.options&FOLLOW17) {
        mix15.options&=~FOLLOW17;
        tk.dirty=1;
    }
    tk.bar=bar;
}
static int seq_turn(int role,int d) {
    if (part28.open) {part_turn28(role,d);return 1;}
    if (sq.view==PIANO26) {turn26(role,d);return 1;}
    int k=role-EN_K1;
    sq.confirm=0;
    if (k>=0 && k<4) tk.focus=k;
    if (sq.setup) { setup_turn17(role,k,d); return 1; }
    if (sq.view==LIVE12) {
        if (role==EN_SELECT) bank12.click=clamp(bank12.click+d,0,5);
        else if (role==EN_ALGO) bank12.count=clamp(bank12.count+d,0,2);
        else if (k==0 || role==EN_PRESET) G(BPM)=clamp(G(BPM)+d,40,240);
        else if (k==1) bank12.grid=clamp(bank12.grid+d,0,4);
        else if (k==2) bank12.swing=clamp(bank12.swing+d,-50,50);
        else if (k==3) bank12.strength=clamp(bank12.strength+5*d,0,100);
        tk.dirty=1;
        return 1;
    }
    if (sq.view==PAT12 || sq.view==CHAIN12) {
        if (role==EN_SELECT || role==EN_PRESET || role==EN_ALGO) {
            if (role==EN_PRESET) d*=4;
            if (sq.view==PAT12) sq.focus=clamp(sq.focus+d,0,15);
            else sq.pos=clamp(sq.pos+d,0,bank12.used);
            return 1;
        }
        if (!k) G(BPM)=clamp(G(BPM)+d,40,240);
        if (k==1) bank12.repeat=clamp(bank12.repeat+d,0,2);
        if (k==2) bank12.swing=clamp(bank12.swing+d,-50,50);
        if (k==3) bank12.click=clamp(bank12.click+d,0,5);
        tk.dirty=1;
        return 1;
    }
    if (role==EN_SELECT && (mix15.options&WRAP17)) {
        int len=G(LENGTH), total=len*song.bars;
        int pos=(tk.bar*len+tk.cursor+d%total+total)%total;
        manual_bar17(pos/len);
        tk.cursor=pos%len;
        return 1;
    }
    if (k==3 || (sq.view==DETAIL12 && (k==0 || k==1))) {
        edit12(k,d);
        return 1;
    }
    return 0;
}
static int enter_piano29(int pad) {
    if (tk.rec || tk.arp || tk.keys || sq.pre || sq.chain || sq.queued>=0 || sq.current!=bank12.selected) {
        app_say("Stop / release keys","");return 1;
    }
    if (pad>=0) {
        song.pick[LANE(pad)]=pad/4;
        G(USER)=song.slot=LANE(pad);
    }
    view12(PIANO26);
    sq.oct26=G(OCT);
    sq.pitch26=P(ROOT);
    sq.len26=sq.write26=sq.advance26=sq.help26=0;
    focus26();
    return 1;
}
static int seq_button(int b,int confirmed) {
    if (b!=B_ARP) tk.k29.jump=0;
    if (part28.open) {part_button28(b);return 1;}
    if ((sq.setup || sq.view==PIANO26) && b==B_FX) {enter_part28();return 1;}
    if (sq.view==PIANO26) return button26(b);
    if ((sq.setup && b==B_ENV) || (!sq.setup && b==B_LFO &&
        (sq.view==TR12 || sq.view==DETAIL12))) return enter_piano29(-1);
    if (sq.setup && b==B_LFO) {
        if (tk.play || tk.rec || tk.arp || tk.keys) {app_say("Stop first","");return 1;}
        view12(TR12);
        sq.setup=tk.gen25=1;
        tk.hits25=clamp(4,1,G(LENGTH));
        tk.shift25=tk.accent25=0;
        tk.vel25=95;
        rhythm25();
        return 1;
    }
    if (b==B_GLO || (sq.setup && (b==B_SEQ || b==B_SEL))) {
        sq.setup=!sq.setup;
        sq.erasing=sq.erase=0;
        tk.focus=0;
        return 1;
    }
    if (sq.setup && (b==B_OCTDN || b==B_OCTUP)) {
        if (tk.rec || sq.chain || sq.queued>=0) app_say("Stop recording","");
        else travel28(b==B_OCTUP,1);
        return 1;
    }
    if (sq.setup && b!=B_PLAY) {
        if (b==B_EDIT) set17(!enabled17(sq.row));
        return b!=B_HOME && b!=B_SAVE;
    }
    if (b==B_ENV && (sq.view==TR12 || sq.view==DETAIL12)) {
        view12(sq.view==DETAIL12?TR12:DETAIL12);
    } else if (b==B_OCTUP) view12(sq.view==PAT12?TR12:PAT12);
    else if (b==B_OCTDN) view12(sq.view==LIVE12?TR12:LIVE12);
    else if (b==B_PLAY) {
        if (!tk.play && sq.view==CHAIN12 && !bank12.used) app_say("Empty chain","");
        else transport12(!tk.play,sq.view==CHAIN12,0);
    } else if (sq.view==PAT12 && b==B_SEL) {
        if (tk.play) view12(TR12);
        else assign12(sq.focus,0);
    } else if (sq.view==PAT12 && b==B_EDIT) {
        delete12(sq.focus,confirmed);
    } else if (sq.view==PAT12 && b==B_REC) {
        if (tk.play) app_say("Stop to copy","");
        else { sq.copy=!sq.copy; sq.confirm=0; }
    } else if (sq.view==CHAIN12 && b==B_EDIT) {
        if (tk.play) app_say("Stop to edit","");
        else if (bank12.used) {
            if (sq.pos==bank12.used) --sq.pos;
            --bank12.used;
            for (int i=sq.pos;i<bank12.used;i++) bank12.order[i]=bank12.order[i+1];
            tk.dirty=1;
        }
    } else if (sq.view==CHAIN12 && (b==B_SEL || b==B_REC)) view12(PAT12);
    else if ((sq.view==PAT12 || sq.view==CHAIN12 || sq.view==LIVE12 || sq.view==DETAIL12) && b==B_SEQ) view12(TR12);
    else if (sq.view==LIVE12 && b==B_EDIT) {
        sq.erase=!sq.erase; sq.erasing=sq.undoPass=0;
    }
    else if (b==B_REC && (IS_PADS || sq.view==LIVE12)) playLive12();
    else return 0;
    return 1;
}
static void duplicate12(void) {
    int next=tk.bar+1,src=EDITBAR;
    if (next>=16) { app_say("Last bar",""); return; }
    if (layercount12(-1)+layercount12(src)>EXTRAS) { app_say("Layer memory full",""); return; }
    if (next>=song.bars && !resize12(bank12.selected,next+1,0)) return;
    int dst=bar12(bank12.selected,next);
    if (populated12(dst)) { app_say("Next bar in use",""); return; }
    unsigned irq=plat_lock();
    snapshot12(dst);
    clone12(src,dst);
    tk.bar=next;
    tk.dirty=tk.redraw=1;
    plat_unlock(irq);
    app_say("Bar copied","");
}
static int seq_key(int k) {
    if (tk.gen25) {
        tk.pads|=BIT_T(k);
        for (int j=0;j<G(LENGTH);j++) if (k==whites[j]) {
            tk.hits25=j+1;
            tk.focus=tk.notice=0;
            rhythm25();
            tk.redraw=1;
        }
        return 1;
    }
    if (sq.setup) {
        tk.pads|=BIT_T(k);
        for (int j=0;j<PADS;j++) if (k==whites[j] && G(LOCAL) && ramclip[j].len)
            queue_pad(SEQSRC,song.p[LANE(j)][ROOT],100,j);
        return 1;
    }
    const uint8_t black[11]=PLAT_BLACK_KEYS;
    int clear=sq.view==DETAIL12 && k==black[4] && sq.confirm==17 && tk.notice &&
              (int32_t)(tk.notice-plat_ms())>0;
    tk.notice=sq.confirm=0;
    tk.redraw=1;
    for (int i=0;i<11;i++) if (black[i]==k) {
        tk.pads|=BIT_T(k);
        if (i<4) { song.mute^=BIT_T(i); tk.dirty=1; }
        if (i==4 && sq.view==TR12) duplicate12();
        if (i==4 && sq.view==DETAIL12) {
            if (clear) {
                unsigned irq=plat_lock();
                snapshot12(EDITBAR);
                blank12(EDITBAR);
                tk.dirty=1;
                plat_unlock(irq);
                app_say("Bar cleared","");
            } else {
                sq.confirm=17;
                app_say("Again to clear bar","");
            }
        }
        if (i==5) restore12();
        if (i==6) view12(sq.view==DETAIL12?TR12:DETAIL12);
        if (i==7) view12(sq.view==LIVE12?TR12:LIVE12);
        if (i==8) { bank12.click=bank12.click?0:2; tk.dirty=1; }
        if (i==9) view12(sq.view==PAT12?TR12:PAT12);
        if (i==10) view12(sq.view==CHAIN12?TR12:CHAIN12);
        return 1;
    }
    for (int j=0;j<16;j++) if (whites[j]==k) {
        if ((sq.view==TR12 || sq.view==DETAIL12) && (tk.keys&BIT_T(black[6]))) {
            tk.pads|=BIT_T(k);
            song.pick[LANE(j)]=j/4;
            G(USER)=song.slot=LANE(j);
            view12(TR12);
            tk.dirty=1;
            return 1;
        }
        if (sq.view==LIVE12 && !sq.erase) return 0;
        tk.pads|=BIT_T(k);
        if (sq.view==PAT12) assign12(j,1);
        else if (sq.view==CHAIN12) insert12(j);
        else if (sq.view==LIVE12) {
            if (!tk.play || sq.pre || sq.chain) { app_say("Play pattern first",""); return 1; }
            unsigned irq=plat_lock();
            sq.erasing|=BIT_T(j);
            put12(16*bar12(sq.current,tk.playingBar)+tk.step,j,0,0,0,1);
            plat_unlock(irq);
        } else if (sq.view==DETAIL12 && j<G(LENGTH) && note12(16*EDITBAR+j,ID_T)) {
            tk.cursor=j;
            int at=16*EDITBAR+j;
            if (!tk.play && !(mix15.options&SILENT17))
                event_t(SEQSRC,note12(at,ID_T),vel12(at,ID_T));
        } else toggle_step(j);
        return 1;
    }
    return 1;
}
