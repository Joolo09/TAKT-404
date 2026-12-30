/* SPDX-License-Identifier: MPL-2.0
 * Piano roll over the ordinary pattern. The panel owns edits in this view.
 * Keep legacy sub-step offsets and never move or erase neighbouring pads.
 */
static int cell26(void) {return 16*EDITBAR+tk.cursor;}
static int member26(const Layer *e,int at,int id) {
    return e->note && e->at==at && (e->padTick&15)==id;
}
static int velocity_at26(int n) {
    int at=cell26(),id=ID_T;
    if (main12(at,id) && CELL(tk.cursor)==n) return vel12(at,id);
    for (int i=0;i<EXTRAS;i++) {
        const Layer *e=bank12.layer+i;
        if (member26(e,at,id) && e->note==n) return e->velocity;
    }
    return 0;
}
static void focus26(void) {
    int n=note12(cell26(),ID_T);
    if (n) sq.pitch26=n;
    sq.undoPass=0;
    tk.redraw=1;
}
static void step26(int d) {
    int n=G(LENGTH),total=n*song.bars;
    int pos=(tk.bar*n+tk.cursor+total+d%total)%total;
    tk.bar=pos/n;
    tk.cursor=pos%n;
    sq.advance26=0;
    focus26();
}
static void preview26(int n,int v) {
    if (G(LOCAL) && ramclip[ID_T].len) queue_pad(PERFSRC,n,v,ID_T);
}
static int spare26(void) {
    for (int i=0;i<EXTRAS;i++) if (!used26(bank12.layer+i)) return i;
    return -1;
}
static void full26(void) {app_say("Layer memory full","");}
static void start_edit26(int kind) {
    unsigned now=plat_ms(),pass=0x10000u+kind;
    if (!kind || sq.undoPass!=pass || sq.undoBar!=(unsigned)EDITBAR ||
        (kind!=5 && now-sq.knobTime>480)) snapshot12(EDITBAR);
    sq.undoPass=kind?pass:0;
    sq.knobTime=now;
    tk.redraw=tk.dirty=1;
}
static void set_gate26(int at,int id,int len) {
    int i=gate_index26(at,id);
    if (i<0 && len) i=spare26();
    if (i>=0) bank12.layer[i]=(Layer){len?at:0,len?(len<<4)|id:0,0,0};
}
static int add26(int vel,int held) {
    int at=cell26(),id=ID_T,n=sq.pitch26;
    if (velocity_at26(n)) return 1;
    int count=!!main12(at,id);
    for (int i=0;i<EXTRAS;i++) count+=member26(bank12.layer+i,at,id)!=0;
    if (count>=NUMV) {app_say("Max 6 voices","");return 0;}
    int side=CELL(tk.cursor)!=0,gate=!count && sq.len26;
    if (layercount12(-1)+side+gate>EXTRAS) {full26();return 0;}
    unsigned irq=plat_lock();
    if (!held) sq.undoPass=0;
    start_edit26(held?5:0);
    if (side) {
        int i=spare26();
        if (i>=0) bank12.layer[i]=(Layer){at,id,n,vel};
    } else {
        CELL(tk.cursor)=n;
        song.hit[at/16][song.slot][tk.cursor]=(id/4<<6)|clamp(vel/2,1,63);
    }
    if (gate) set_gate26(at,id,sq.len26);
    plat_unlock(irq);
    return 1;
}
static void remove26(void) {
    int at=cell26(),id=ID_T,n=sq.pitch26;
    unsigned irq=plat_lock();
    start_edit26(0);
    if (main12(at,id) && CELL(tk.cursor)==n) {
        CELL(tk.cursor)=0;
        song.hit[at/16][song.slot][tk.cursor]=0;
    }
    for (int i=0;i<EXTRAS;i++) {
        Layer *e=bank12.layer+i;
        if (member26(e,at,id) && e->note==n) *e=(Layer){0};
    }
    if (!CELL(tk.cursor)) {
        for (int i=0;i<EXTRAS;i++) {
            Layer *e=bank12.layer+i;
            if (e->note && e->at==at && e->padTick<16 && LANE(e->padTick)==song.slot) {
                CELL(tk.cursor)=e->note;
                song.hit[at/16][song.slot][tk.cursor]=(e->padTick/4<<6)|clamp(e->velocity/2,1,63);
                *e=(Layer){0};
                break;
            }
        }
    }
    if (!note12(at,id)) set_gate26(at,id,0);
    plat_unlock(irq);
}
// Move the step as a unit, including chord voices and ratchets. Neither
// the gate nor a shifted hit can get stranded if the layer pool is full.
static void move26(int d) {
    int at=cell26(),id=ID_T,j=clamp(tk.cursor+d,0,G(LENGTH)-1),dst=16*EDITBAR+j;
    if (j==tk.cursor || !note12(at,id)) return;
    if (note12(dst,id)) {app_say("Step occupied","");return;}
    int main=main12(at,id),side=main && CELL(j),i=side?spare26():-1;
    if (side && i<0) {full26();return;}
    unsigned irq=plat_lock();
    start_edit26(4);
    if (main) {
        uint8_t *h=song.hit[at/16][song.slot];
        if (side) bank12.layer[i]=(Layer){dst,id,CELL(tk.cursor),vel12(at,id)};
        else { CELL(j)=CELL(tk.cursor);h[j]=h[tk.cursor]; }
        CELL(tk.cursor)=h[tk.cursor]=0;
    }
    for (int k=0;k<EXTRAS;k++) {
        Layer *e=bank12.layer+k;
        if (e->at==at && (e->padTick&15)==id && used26(e)) e->at=dst;
    }
    tk.cursor=j;
    plat_unlock(irq);
}
static void edit26(int k,int d) {
    int at=cell26(),id=ID_T,n=sq.pitch26,vel=velocity_at26(n);
    tk.focus=k;
    if (k==3) { move26(d);return; }
    if (k==1) {
        int hit=note12(at,id),old=hit?length26(at,id):sq.len26;
        int len=clamp(old+d,0,15);
        if (old==len) return;
        if (!hit) {sq.len26=len;return;}
        if (!old && spare26()<0) {full26();return;}
        unsigned irq=plat_lock();
        start_edit26(2);
        set_gate26(at,id,len);
        plat_unlock(irq);
        return;
    }
    int to=clamp(n+d,1,127),v=clamp((vel?vel:sq.vel)+2*d,3,127);
    if (!vel) {
        if (k==0) sq.pitch26=to;
        else sq.vel=v;
        return;
    }
    if (k==0 && to!=n && velocity_at26(to)) {app_say("Pitch occupied","");return;}
    unsigned irq=plat_lock();
    start_edit26(k+1);
    if (main12(at,id) && CELL(tk.cursor)==n) {
        if (k==0) CELL(tk.cursor)=to;
        else song.hit[at/16][song.slot][tk.cursor]=(id/4<<6)|clamp(v/2,1,63);
    }
    for (int i=0;i<EXTRAS;i++) {
        Layer *e=bank12.layer+i;
        if (member26(e,at,id) && e->note==n) {
            if (k==0) e->note=to; else e->velocity=v;
        }
    }
    if (k==0) sq.pitch26=to;
    plat_unlock(irq);
    if (!tk.play && !(mix15.options&SILENT17)) preview26(sq.pitch26,k==0?vel:v);
}
static void turn26(int role,int d) {
    sq.help26=0;
    if (sq.advance26) return;
    if (role==EN_SELECT) step26(d);
    else if (role==EN_ALGO) {
        sq.pitch26=clamp(sq.pitch26+d,1,127);
        sq.undoPass=0;
    } else if (role==EN_PRESET) {
        int id=(ID_T+16+d%16)%16;
        song.pick[LANE(id)]=id/4;
        G(USER)=song.slot=LANE(id);
        tk.dirty=1;
        sq.pitch26=P(ROOT);
        focus26();
    } else if (role>=EN_K1 && role<=EN_K4) edit26(role-EN_K1,d);
}
static void key26(int k,int vel) {
    tk.pads|=BIT_T(k);
    tk.notice=sq.help26=0;
    tk.redraw=1;
    sq.pitch26=53+k+12*sq.oct26;
    if (!sq.advance26) sq.undoPass=0;
    if (sq.write26 && add26(vel,1)) sq.advance26=1;
    preview26(sq.pitch26,vel);
}
static int button26(int b) {
    if (b==B_SAVE && (tk.keys || tk.play)) {app_say("Stop before saving","");return 1;}
    if (b==B_HOME || b==B_SEQ || b==B_GLO || b==B_SAVE) {
        sq.write26=sq.advance26=sq.help26=0;
        view12(TR12);
        return b!=B_SAVE;
    }
    if (sq.advance26) {app_say("Release keys","");return 1;}
    if (b==B_ARP) {
        if (tk.keys) {app_say("Release keys","");return 1;}
        sq.help26=0;
        tk.k29.jump=!tk.k29.jump;
        return 1;
    }
    if (b==B_LFO) {sq.help26=!sq.help26;return 1;}
    sq.help26=0;
    if (b==B_EDIT) {
        if (velocity_at26(sq.pitch26)) remove26();
        else if (add26(sq.vel,0) && !tk.play && !(mix15.options&SILENT17))
            preview26(sq.pitch26,sq.vel);
    } else if (b==B_REC) sq.write26=!sq.write26;
    else if (b==B_PLAY) transport12(!tk.play,0,0);
    else if (b==B_ENV) {restore12();focus26();}
    else if (b==B_OCTDN || b==B_OCTUP) {
        sq.oct26=clamp(sq.oct26+(b==B_OCTDN?-1:1),-3,3);
        char s[6];num_t(s,sq.oct26);app_say("Octave",s);
    } else if (b==B_SEL) {
        int v=velocity_at26(sq.pitch26);
        preview26(sq.pitch26,v?v:sq.vel);
    } else app_say("LFO for help","");
    return 1;
}
