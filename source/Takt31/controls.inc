/* SPDX-License-Identifier: MPL-2.0 */
static const uint8_t fields[][4] = {
    {TUNE, TONE, ECHO, LEVEL},  {BEGIN, END, ROOT, WIDTH},   {ATT, DEC, SUS, REL},   {HEAT, TIME, FEED, ECHO},
    {SHAPE, RATE, DEPTH, DEST}, {BPM, ORDER, SPEED, LENGTH}, {BPM, LENGTH, 0, 0},    {INPUT, RX, TX, LOCAL},
    {PORT, MON, FULL, USER},    {OCT, VEL, LIGHT, HUE},      {PORT, MON, FULL, USER}};
static void close29(void);
static void page_t(int p) {
    tk.nav30.open=0;
    close29();
    br.pendingDir=0;
    if (p!=STEPS || tk.page!=STEPS) {
        if (sq.pre) transport12(0,0,0);
        sq.view=TR12; sq.setup=sq.copy=sq.confirm=sq.erase=sq.erasing=0;
    }
    tk.motionRec=tk.fxGrab=tk.fxAssign=tk.bus=tk.fxMute=0;
    part28.open=part28.preview=0;
    tk.groupPad = tk.tempoUntil = 0;
    tk.sound28.open=tk.ram28.open=0;
    if (tk.page == FILES) {
        region.active = 0;
        stop_cue();
    }
    if (p != STEPS && tk.page == STEPS)
        tk.rec = 0;
    if (p != MAIN && tk.padRec)
        tk.rec = tk.padRec = 0;
    if (p == FILES && tk.page != FILES)
        tk.target = PICK(G(USER));
    tk.replace = 0;
    tk.page = p;
    if (p == TRIM || (p == MAIN && !IS_PADS))
        peaks_t();
    if (p==FILES && br.refresh27 && tk.connected && G(PORT)) {
        // USB exports can add folders and files to an already cached
        // directory. Keep the parent stack, page and selection intact.
        browser_begin(br.offset,tk.file);
    } else if (p == FILES)
        arm_cue();
    tk.focus = 0;
    tk.notice = 0;
    tk.redraw = 1;
}
#include "dj_controls.inc"
static void send_key_t(int k, int down) {
    int ch = tk.outch[k];
    if (!ch)
        return;
    unsigned type = down ? 9 : 8, vel = down ? tk.volume[k] : 0;
    plat_midi_send(type | ((type * 16 + ch - 1) << 8) | ((unsigned)tk.held[k] << 16) | (vel << 24), TO_USB);
    if (!down)
        tk.outch[k] = 0;
}
static void port_t(void) {
    for (int k = 0; k < NKEYS; k++)
        send_key_t(k, 0);
    browser_close();
    plat_drive_select(G(PORT) ? PLAT_DRIVE_USB : PLAT_DRIVE_MCARD);
    tk.connected = tk.count = tk.file = 0;
    tk.redraw = 1;
}
#include "projects.inc"
#include "kit24.inc"
#include "fx_controls.inc"
#include "chop.inc"
#include "memory28.inc"
#include "sound28.inc"
static void toggle_step(int j);
#include "play25.inc"
#include "seq_controls.inc"
#include "keys29.inc"
#include "menu30.inc"
static void adjust_t(int knob, int d, int fine) {
    int i = fields[tk.page][knob], gl = tk.page >= ARPSET;
    const Field *f = gl ? globalpar + i : patch + i;
    int16_t *value = gl ? &G(i) : &P(i);
    int step = fine ? 1 : (f->hi > 600 ? 10 : f->hi > 200 ? 5 : f->hi >= 100 ? 2 : 1);
    tk.focus = knob;
    tk.redraw = 1;
    tk.notice = 0;
    if (tk.page == FILES && knob == 3) {
        tk.target = clamp(TARGET_T + d, 0, PADS - 1);
        return;
    }
    if (tk.page == FILES && G(PORT) && knob == 2) {
        song.previewGain = clamp(song.previewGain + 2 * d, 0, 100);
        tk.dirty = 1;
        return;
    }
    if (tk.page == FILES && G(PORT) && knob == 1) {
        song.quiet = d < 0;
        arm_cue();
        tk.dirty = 1;
        return;
    }
    if (tk.page == STEPS) {
        if (!knob) { G(BPM)=clamp(G(BPM)+d,40,240); tk.dirty=1; }
        if (knob==1) resize12(bank12.selected,clamp(song.bars+d,1,BARS),0);
        if (knob==2) manual_bar17(clamp(tk.bar+d,0,song.bars-1));
        return;
    }
    if (!gl && (i==TUNE || i==LEVEL)) {
        int id=ID_T, v=clamp(param_t(i)+d*step,f->lo,f->hi);
        if (param_t(i)==v) return;
        if (i==TUNE) mix15.tune[id]=v;
        else mix15.level[id]=v;
        if (id<4) P(i)=v;
        tk.dirty=1;
        return;
    }
    if (!gl && (i == BEGIN || i == END)) {
        if (i == BEGIN)
            song.start[ID_T] = clamp(song.start[ID_T] + d, 0, song.end[ID_T] - 1);
        else
            song.end[ID_T] = clamp(song.end[ID_T] + d * step, song.start[ID_T] + 1, 100);
        tk.dirty = 1;
        return;
    }
    int v = clamp(*value + clamp(d, -2048, 2048) * step, f->lo, f->hi);
    if (*value == v)
        return;
    *value = (int16_t)v;
    tk.dirty = 1;
    if (gl) {
        if (i == PORT)
            port_t();
        if (i == FULL)
            plat_usb_audio_full(v);
        if (i == MON)
            plat_usb_play_gain(v * 1350u / 100u);
        if (i == INPUT || i == RX || i == LOCAL)
            flush_t = 1;
        if (i == LENGTH) {
            tk.cursor %= v;
            tk.step %= v;
        }
    }
}
static unsigned shift_region(unsigned current, unsigned upper, int d, unsigned unit) {
    unsigned shift = clamp(d < 0 ? -d : d, 0, 1024) * unit;
    if (d < 0)
        return current < shift ? 0 : current - shift;
    return current >= upper || upper - current < shift ? upper : current + shift;
}
#include "region28.inc"
static void group_turn(int role, int d) {
    int id = tk.groupPad - 1;
    if (role == EN_PRESET || role == EN_ALGO) {
        int delta = role == EN_ALGO ? d * 4 : d;
        tk.groupPad = 1 + (id + PADS + delta % PADS) % PADS;
        return;
    }
    if (role >= EN_K1)
        id = (id & ~3) + role - EN_K1;
    tk.groupPad = id + 1;
    int next = clamp(song.group[id] + d, 0, GROUPS_T);
    if (next != song.group[id]) {
        assign_group(id, next);
        tk.dirty = 1;
    }
}
static void turn_t(int role, int d) {
    if (!d || tk.loading || lab27.saving)
        return;
    tk.notice = 0;
    tk.redraw = 1;
    tk.clearPad = tk.replace = 0;
    tk.intro = 0;
    d = clamp(d, -1024, 1024);
    tk.k29.arm=0;
    if (tk.nav30.open && menu_turn30(role,d)) return;
    if (tk.k29.open && effect_turn29(role,d)) return;
    if (tk.sound28.open) {sound_turn28(role,d);return;}
    if (tk.ram28.open) {memory_turn28(role,d);return;}
    if (chop.parts) { chop_turn(role,d); return; }
    if (pr.open) {
        project_turn(role, d);
        return;
    }
    if (tk.dj) {
        deck_turn(role, d);
        return;
    }
    if (tk.gen25) { gen_turn25(role,d);return; }
    if (tk.perf25 && (role==EN_PRESET || role==EN_ALGO)) {
        if (tk.perf25==LINK25) {app_say("White keys to link","");return;}
        if (role==EN_ALGO) {
            if (tk.perf25==SCALE25) tk.scale25=(tk.scale25+6+d%6)%6;
            else app_say("LFO for Scale","");
        } else {
            int id=(ID_T+16+d%16)%16;
            if (!ramclip[id].len || song.mode[id]==SLICE) {
                int step=d<0?-1:1;
                for (int j=0;j<16 && (!ramclip[id].len || song.mode[id]==SLICE);j++)
                    id=(id+16+step)%16;
            }
            song.pick[LANE(id)]=id/4;
            G(USER)=song.slot=LANE(id);
            tk.dirty=1;
        }
        tk.last25=0;
        range25();
        return;
    }
    if (tk.page==STEPS && seq_turn(role,d)) return;
    if (tk.page==FXPAGE && turn11(role,d))
        return;
    if (tk.groupPad) {
        group_turn(role, d);
        return;
    }
    if (tk.page==MAIN && tk.roll && IS_PADS && role==EN_SELECT) {
        mix15.roll=clamp(mix15.roll+d,0,7);
        tk.dirty=1;
        return;
    }
    if (region.active) {cut_turn28(role,d);return;}
    if (role == EN_PRESET) {
        if (tk.page == FILES) {
            tk.target = (TARGET_T + PADS + d % PADS) % PADS;
            tk.focus = 3;
            return;
        }
        if (tk.page==MAIN || (IS_PADS && tk.page <= MOD)) {
            int id = (ID_T + PADS + d % PADS) % PADS;
            song.pick[LANE(id)] = id / 4;
            song.slot = LANE(id);
            if (tk.page == TRIM || !IS_PADS)
                peaks_t();
        } else {
            int next = (song.slot + LANES + d % LANES) % LANES;
            if (next != song.slot)
                choose_t(next);
        }
        G(USER) = song.slot;
        tk.dirty = 1;
    } else if (role == EN_ALGO) {
        if (tk.page == FILES) {
            browser_move(d * 8);
            return;
        }
        if (tk.page == STEPS) {
            song.pick[song.slot] = (song.pick[song.slot] + 4 + d % 4) % 4;
            G(USER) = song.slot;
            tk.dirty = 1;
            return;
        }
        if (tk.page==MIDISET) {
            unsigned irq=plat_lock();
            int mode=clamp(remote32.mode+d,0,3);
            remote32=(__typeof__(remote32)){.mode=mode};
            plat_unlock(irq);
            return;
        }
        if (tk.page==USBSET || tk.page==PANEL) return;
        CURRENT_MODE = (CURRENT_MODE + 5 + d % 5) % 5;
        tk.dirty = 1;
        if (tk.page > TRIM)
            app_say("Mode", modes[CURRENT_MODE]);
    } else if (role == EN_SELECT) {
        if (tk.page == MAIN) {
            int bpm = clamp(G(BPM) + d, 40, 240);
            if (bpm != G(BPM)) {
                G(BPM) = bpm;
                tk.dirty = 1;
            }
            tk.tempoUntil = plat_ms() + 850;
        } else if (tk.page == FILES)
            browser_move(d);
        else if (tk.page == STEPS)
            tk.cursor = clamp(tk.cursor + d, 0, G(LENGTH) - 1);
        else
            adjust_t(tk.focus, d, 1);
    } else
        adjust_t(role - EN_K1, d, 0);
}
static void toggle_step(int j) {
    if (j >= G(LENGTH))
        return;
    tk.notice = 0;
    tk.cursor = j;
    int at=16*EDITBAR+j,id=ID_T;
    unsigned irq=plat_lock();
    int n=note12(at,id)?0:P(ROOT);
    int ok=put12(at,id,n,sq.vel,0,0);
    plat_unlock(irq);
    if (!tk.play && n && ok && !(mix15.options&SILENT17)) event_t(SEQSRC,n,sq.vel);
}
// Average the last four beat intervals. Reject bounce, restart on a long
// pause and allow for a few ms of scan jitter at 40 and 240 BPM.
static void tap27(uint32_t now) {
    unsigned ms=now-tk.lastTap27;
    if (tk.count27 && ms<240) return;
    tk.lastTap27=now;
    if (!tk.count27 || ms>1510) {
        tk.count27=1;
        app_say("PLAY on beat","");
        return;
    }
    if (tk.count27<5) tk.count27++;
    unsigned sum=ms,count=tk.count27-1;
    for (unsigned j=count-1;j>0;j--) {
        tk.beat27[j]=tk.beat27[j-1];
        sum+=tk.beat27[j];
    }
    tk.beat27[0]=ms;
    int bpm=clamp((60000*count+sum/2)/sum,40,240);
    if (G(BPM)!=bpm) {G(BPM)=bpm;tk.dirty=1;}
    char label[8];
    num_t(label,bpm);
    app_say(label,"BPM");
    tk.tempoUntil=now+850;
}
static void button_t(int b) {
    tk.k29.arm=0;
    br.pendingDir=0;
    // EDIT takes priority over overlapping folder/open contacts.
    if ((tk.btn&BIT_T(B_EDIT)) && (b==B_SEL || (tk.page==FILES &&
        (b==B_OCTUP || b==B_OCTDN || b==B_HOME)))) return;
    uint32_t now = plat_ms();
    if (tk.loading) {
        if (b == B_REC || b == B_HOME)
            capture_end_t(b == B_HOME);
        return;
    }
    int confirmed=sq.confirm && b==B_EDIT && tk.notice && (int32_t)(tk.notice-now)>0;
    if (!confirmed) sq.confirm=0;
    int confirm = tk.clearPad == ID_T + 1 && tk.notice && (int32_t)(tk.notice - now) > 0;
    int replacing = tk.replace == b + 1 && tk.notice && (int32_t)(tk.notice - now) > 0;
    tk.replace = tk.clearPad = 0;
    tk.redraw = 1;
    tk.notice = 0;
    if (pr.open) {
        project_button(b);
        return;
    }
    if (tk.sound28.open) {sound_button28(b);return;}
    if (tk.ram28.open) {memory_button28(b);return;}
    if (tk.nav30.open && menu_button30(b)) return;
    if (tk.gen25) {gen_button25(b);return;}
    if (tk.perf25 && button25(b)) return;
    if (tk.dj) {
        deck_button(b);
        return;
    }
    if (chop.parts) { chop_button(b,replacing); return; }
    if (tk.page==TRIM && (b==B_OCTDN || b==B_OCTUP)) {
        int id=ID_T;
        if (!ramclip[id].len && !(b==B_OCTDN && locked15(id))) {
            app_say("Empty pad",padname[id]); return;
        }
        if (b==B_OCTDN) {
            mix15.protect^=BIT_T(id);
            tk.dirty=1;
            app_say(locked15(id)?"Pad protected":"Unlocked",padname[id]);
        } else if (chop_width()<256) app_say("Trim too short","");
        else {
            lab27=(__typeof__(lab27)){0};
            chop.parts=chop_width()>=1024?4:chop_width()>=512?2:1;
            chop.zoom28=chop.edit=chop.edge=chop.part=tk.focus=0;
            grid16();
            chop.group=song.group[id];
            suggest_chop(id+1);
        }
        return;
    }
    if ((tk.groupPad && b==B_EDIT) || (tk.page==FILES && G(PORT) && !region.active && b==B_ENV)) {
        open_sound28();return;
    }
    if ((tk.page==FILES && b==B_LFO) || (tk.groupPad && b==B_GLO)) {
        open_memory28();return;
    }
    if (tk.page==STEPS && seq_button(b,confirmed)) return;
    if (tk.k29.open) {
        if (effect_button29(b)) return;
    } else if (tk.page==FXPAGE && !tk.bus && b==B_GLO) {
        open29();return;
    }
    if (tk.page==FXPAGE && button11(b))
        return;
    if (tk.groupPad) {
        if (b==B_PLAY) {tap27(now);return;}
        if (b==B_FX) {enter25(LINK25);return;}
        if (b==B_ENV || b==B_LFO) {enter25(b==B_ENV?LEVELS25:SCALE25);return;}
        if (b == B_HOME || b == B_OCTDN) {
            tk.groupPad = 0;
            return;
        }
        if (b != B_SAVE) {
            app_say("OCT- to exit", "");
            return;
        }
    }
    if (tk.page == MAIN && IS_PADS && b == B_OCTUP) {
        unsigned gates = 0;
        for (int i = 0; i < PADS; i++)
            if ((tk.padHeld & BIT_T(i)) && song.mode[i] == GATE && ramclip[i].len)
                gates |= BIT_T(i);
        if (gates)
            queue_pad(HOLDSRC, gates, 0, 0);
        else if (!tk.padHeld && hold_mask)
            queue_pad(HOLDSRC, 0, 0, 0);
        else
            app_say("Hold a Gate pad", "");
        return;
    }
    if (tk.bouncing) {
        if (b == B_REC || b == B_HOME)
            finish_bounce();
        else
            app_say("REC to finish", "");
        return;
    }
    if (tk.page == MAIN && IS_PADS && b == B_OCTDN) {
        if (tk.padRec || tk.roll)
            app_say("Stop REC or Roll", "");
        else {
            tk.count27=0;
            tk.groupPad = ID_T + 1;
        }
        return;
    }
    if (b == B_SAVE) {
        if (tk.play || tk.rec || tk.arp || tk.roll || tk.keys) {
            app_say("Stop before saving", "");
            return;
        }
        if (tk.page == FILES)
            page_t(MAIN);
        stop_cue();
        tk.intro = tk.tempoUntil = tk.groupPad = 0;
        pr.open = 1;
        pr.slot = G(PORT) ? (pr.last ? pr.last : 1) : 0;
        pr.result = P_IDLE;
        pr.refresh = 2;
        project_refresh();
        return;
    }
    if (tk.padRec && b != B_REC && b != B_PLAY && b != B_HOME) {
        tk.rec = tk.padRec = 0;
    }
    if (region.active) {
        if (b==B_GLO) {region.help28^=1;return;}
        region.help28=0;
        if (b==B_ENV) {region.mode28=(region.mode28+1)%3;return;}
        if (b==B_SEQ) {cut_loop28();return;}
    }
    if (region.active && (b == B_HOME || b == B_EDIT || b == B_ARP)) {
        region.active = 0;
        tk.focus = 0;
        stop_cue();
        return;
    }
    if (tk.page == FILES && G(PORT) && b == B_OCTUP && !region.active) {
        if (tk.connected) browser_mode();
        else app_say("No drive", "");
        return;
    }
    if (tk.page == FILES && (b==B_EDIT || (b==B_ARP && G(PORT)))) {
        if (!G(PORT) || !tk.connected) app_say("Connect drive","");
        else if (seeking_t()) app_say("Scanning","");
        else if (!tk.count || br.isdir[tk.file]) app_say("Select a WAV","");
        else load_t(1,0);
        return;
    }
    if (tk.page == FILES && G(PORT) && b == B_REC) {
        if (!tk.connected || !tk.count || br.isdir[tk.file] || seeking_t()) {
            app_say("Select a WAV", "");
            return;
        }
        repeat_cue28();
        return;
    }
    // Import into a vacant pad only. Stay in the browser for the next hit.
    if (tk.page==FILES && G(PORT) && b==B_OCTDN) {
        if (!tk.connected || seeking_t() || !tk.count || br.isdir[tk.file]) {
            app_say("Select a WAV",""); return;
        }
        int id=TARGET_T;
        if (locked15(id) || ramclip[id].len) { app_say("Pick empty pad",""); return; }
        load_t(0,0);
        if (tk.page!=MAIN || !ramclip[id].len) return;
        if (!br.active && tk.file==tk.count-1) return;
        for (int i=1;i<PADS;i++) {
            int p=(id+i)%PADS;
            if (ramclip[p].len || locked15(p) || room_t(p)<256) continue;
            page_t(FILES);
            tk.target=p;
            browser_move(1);
            return;
        }
        return;
    }
    if (tk.page==FILES && G(PORT) && br.folders && !region.active && b==B_FX) {
        import24(replacing);
        return;
    }
    if (region.active && b == B_FX) {
        unsigned native = room_t(TARGET_T);
        if (native < 256) {
            app_say("Track full", "");
            return;
        }
        region.length = region.length > native ? native : region_max();
        region_fit();
        return;
    }
    switch (b) {
    case B_HOME:
        if (tk.page == FILES && G(PORT) && tk.connected && br.folders && br.base[1]) {
            browser_up();
            break;
        }
        if (tk.page == MAIN) {
            int idle = !tk.play && !tk.rec && !tk.arp && !tk.keys && !voices_on;
            if (idle) {
                G(HUE) = !G(HUE);
                tk.dirty = 1;
                if (!IS_PADS)
                    peaks_t();
            }
            tk.padRec = tk.roll = 0;
            flush_t = 1;
            transport12(0,0,0);
            tk.arp=0;
            for (int k = 0; k < NKEYS; k++)
                send_key_t(k, 0);
            if (!idle)
                app_say("All stop", "");
        } else
            page_t(MAIN);
        break;
    case B_OCTDN:
    case B_OCTUP:
        G(OCT) = clamp(G(OCT) + (b == B_OCTUP ? 1 : -1), -3, 3);
        tk.dirty = 1;
        {
            char v[8];
            num_t(v, G(OCT));
            app_say("Octave", v);
        }
        break;
    case B_GLO:
        if (tk.page==MAIN && !tk.rec && !tk.roll) {
            page_t(MIDISET);
            tk.nav30.open=LAUNCH30;
            tk.nav30.pick=0;
            break;
        }
        page_t(tk.page == MIDISET ? USBSET : tk.page == USBSET ? PANEL : MIDISET);
        break;
    case B_SEL:
        if (tk.page == FILES) {
            if (G(PORT)) {
                if (tk.connected && !seeking_t() && tk.count && br.isdir[tk.file])
                    br.pendingDir=1+tk.file;
                else if (tk.connected && !tk.count && !br.active && br.base[1])
                    app_say("HOME goes up","");
                else load_t(0, replacing);
            } else {
                G(PORT) = 1;
                port_t();
            }
        } else {
            // Wait for SEL up before showing a remembered USB folder. An EDIT
            // edge in the same gesture cancels pendingDir at button entry.
            br.pendingDir=-1;
        }
        break;
    case B_EDIT:
        if (tk.page == STEPS) {
            toggle_step(tk.cursor);
            if ((mix15.options&NEXT17) && !sq.full) tk.cursor=(tk.cursor+1)%G(LENGTH);
            tk.dirty = 1;
        } else
            page_t(tk.page == TRIM ? MAIN : TRIM);
        break;
    case B_ENV:
        page_t(tk.page == ADSR ? MAIN : ADSR);
        break;
    case B_LFO:
        page_t(tk.page == MOD ? MAIN : MOD);
        break;
    case B_FX:
        if (tk.page == FXPAGE) {
            tk.dj = 1;
            tk.deckPad = ID_T;
            deck_cut = tk.focus = 0;
            deck_send(DJ_CUE, 0);
            break;
        }
        /* fall through */
    case B_SEQ: {
        int quick=tk.page==MAIN && !tk.arp && !tk.keys && !tk.rec && !tk.roll;
        page_t(b==B_FX?FXPAGE:tk.page==STEPS?MAIN:STEPS);
        if (quick && b==B_SEQ && tk.nav30.seq) enter_piano29(-1);
        else if (quick && b==B_FX && tk.nav30.fx) open29();
        else if (quick) {tk.k29.arm=b+1;tk.k29.due=now+delays30[tk.nav30.delay];}
        break;
    }
    case B_ARP:
        tk.arp = !tk.arp;
        tk.offarp = 0;
        tk.arpindex = 0;
        tk.nextarp = now;
        event_t(ARPSRC, -1, 0);
        event_t(KEYSRC, -1, 0);
        page_t(ARPSET);
        break;
    case B_PLAY: {
        transport12(!tk.play,0,0);
        if (tk.play && !(tk.page==MAIN && IS_PADS)) page_t(STEPS);
        break;
    }
    case B_REC:
        if (tk.page == TRIM) {
            int id = ID_T;
            if (locked15(id)) { app_say("Pad protected",padname[id]); break; }
            if (tk.play || tk.arp || tk.keys) {
                app_say("Stop first", "");
                break;
            }
            if (!ramclip[id].len) {
                app_say("Empty pad", padname[id]);
                break;
            }
            if (!confirm) {
                tk.clearPad = id + 1;
                app_say("REC again: clear pad", padname[id]);
                tk.notice = now + 2500;
                break;
            }
            busy_t = 1;
            silence_t();
            prepare_t(id);
            ramclip[id] = (Clip){0};
            song.start[id] = 0;
            assign_group(id, 0);
            song.end[id] = 100;
            song.mode[id] = SHOT;
            mix15.level[id]=85;
            mix15.tune[id]=0;
            changed_t[LANE(id)] = tk.dirty = 1;
            busy_t = 0;
            peaks_t();
            app_say("Cleared pad", padname[id]);
            break;
        }
        if (tk.page == MAIN && IS_PADS) {
            if (tk.padRec) {
                if (sq.pre) transport12(0,0,0);
                tk.rec = tk.padRec = 0;
                break;
            }
            if (!ramclip[ID_T].len) {
                start_bounce_to(ID_T);
                break;
            }
            if (sq.chain || sq.queued>=0) { app_say("Stop chain first",""); break; }
            tk.rec = tk.padRec = 1;
            sq.undoPass=0;
            if (!tk.play) transport12(1,0,bank12.count);
            break;
        }
        if (tk.page == FILES) {
            capture_start_t(replacing);
        } else {
            tk.rec = !tk.rec;
            page_t(STEPS);
        }
        break;
    }
}
static void takt_clock(uint32_t now) {
    if (sq.full) { sq.full=0; app_say("Layer memory full",""); }
    if (tk.clockDirty) {
        tk.clockDirty=0;
        if (tk.play && !sq.chain && sq.current!=bank12.selected) select12(sq.current);
        if (tk.play && !sq.chain && tk.page==STEPS && !part28.open && (mix15.options&FOLLOW17) &&
            (sq.view==TR12 || sq.view==DETAIL12) && sq.current==bank12.selected && tk.playingBar<song.bars)
            tk.bar=tk.playingBar;
        if (!tk.play || tk.page==STEPS || tk.page==FXPAGE || (tk.page==MAIN && IS_PADS))
            tk.redraw=1;
    }
    if (tk.offarp && (int32_t)(now - tk.offarp) >= 0) {
        event_t(ARPSRC, -1, 0);
        tk.offarp = 0;
    }
    if (tk.arp && tk.keys && G(LOCAL) && (int32_t)(now - tk.nextarp) >= 0) {
        int list[NKEYS], n = 0;
        for (int k = 0; k < NKEYS; k++)
            if ((tk.keys & ~tk.pads) & BIT_T(k))
                list[n++] = k;
        if (!n)
            return;
        int i = tk.arpindex % n;
        if (G(ORDER) == 1)
            i = n - 1 - i;
        if (G(ORDER) == 2 && n > 1) {
            i = tk.arpindex % (2 * n - 2);
            if (i >= n)
                i = 2 * n - 2 - i;
        }
        tk.arpindex = (tk.arpindex + 1) % ((G(ORDER) == 2 && n > 1) ? 2 * n - 2 : n);
        int tick = (30000 >> G(SPEED)) / G(BPM);
        tk.offarp = now + tick * 3 / 4;
        tk.nextarp = now + tick;
        event_t(ARPSRC, tk.held[list[i]], tk.volume[list[i]]);
    }
}
static void play_pad_t(int id, int vel) {
    int lane = LANE(id);
    int repeat=tk.roll && tk.page==MAIN && IS_PADS;
    if (G(LOCAL))
        queue_pad(repeat?ROLLSRC:PADSRC+id, song.p[lane][ROOT], vel, id);
    if ((tk.padRec || (tk.rec && sq.view==LIVE12)) && tk.play && ramclip[id].len) {
        unsigned irq=plat_lock();
        if (repeat) capture_roll15(id,song.p[lane][ROOT],vel);
        else record12(id,song.p[lane][ROOT],vel);
        plat_unlock(irq);
    }
}
static int live_key_t(int k, int vel) {
    const uint8_t black[11] = PLAT_BLACK_KEYS;
    for (int id = 0; id < PADS; id++)
        if (whites[id] == k) {
            tk.pads |= BIT_T(k);
            tk.redraw = 1;
            tk.notice = 0;
            int l = LANE(id);
            if (tk.page == FILES) {
                if (tk.target!=id) tk.replace=0;
                tk.target = id;
                tk.focus = 3;
                region_fit();
                return 1;
            }
            song.pick[l] = id / 4;
            G(USER) = song.slot = l;
            tk.held[k] = 36 + id;
            tk.volume[k] = vel;
            tk.outch[k] = G(PORT) ? 0 : G(TX);
            send_key_t(k, 1);
            tk.padHeld |= BIT_T(id);
            if (!ramclip[id].len) {
                app_say("Empty pad", padname[id]);
                return 1;
            }
            play_pad_t(id, vel);
            return 1;
        }
    if (tk.page == FILES) {
        tk.pads |= BIT_T(k);
        if (region.active && room_t(TARGET_T)>=256) {
            for (int j=0;j<11;j++) if (k==black[j]) {
                cut_key28(j);
                break;
            }
        }
        return 1;
    }
    for (int j = 0; j < 11; j++)
        if (black[j] == k) {
            tk.pads |= BIT_T(k);
            tk.redraw = 1;
            tk.notice = 0;
            if (j < 4) {
                const uint8_t pickMode[] = {GATE, LOOP, BACK, SHOT};
                CURRENT_MODE = pickMode[j];
                tk.dirty = 1;
            }
            if (j == 4) {
                assign_group(ID_T, song.group[ID_T] ? 0 : 1);
                tk.dirty = 1;
                app_say("Group", song.group[ID_T] ? "1" : "Off");
            }
            if (j == 5) {
                tk.fxOff = !tk.fxOff;
                app_say("FX", tk.fxOff ? "Bypass" : "On");
            }
            if (j == 6 && tk.page==MAIN) tk.roll=1;
            if (j >= 7) {
                song.mute ^= BIT_T(j - 7);
                tk.dirty = 1;
                app_say((song.mute & BIT_T(j - 7)) ? "Muted" : "Live", tracks_t[j - 7]);
            }
            return 1;
        }
    return 0;
}
#include "input.inc"
#include "lights.inc"
static int pending_turn22(void);
static void key13(int k,int velocity) {
    if (!velocity) {
        if (tk.k29.count) lift29(k);
        if (tk.pads & BIT_T(k)) {
            if (tk.dj)
                deck_key(k, 0);
            tk.pads &= ~BIT_T(k);
            if (sq.erasing)
                for (int j=0;j<16;j++) if (k==whites[j]) sq.erasing&=~BIT_T(j);
            const uint8_t black[11] = PLAT_BLACK_KEYS;
            if (k == black[6]) {
                tk.roll = tk.fxGrab = 0;
                tk.redraw = 1;
            }
            for (int id = 0; id < PADS; id++)
                if (k == whites[id] && (tk.padHeld & BIT_T(id))) {
                    send_key_t(k, 0);
                    tk.padHeld &= ~BIT_T(id);
                    queue_pad(PADSRC + id, -1, 0, id);
                    tk.redraw = 1;
                }
            return;
        }
        send_key_t(k, 0);
        event_t(KEYSRC, tk.held[k], 0);
        return;
    }
    if (!tk.loading) {
        if (pr.open) {
            tk.pads |= BIT_T(k);
            if (!pr.naming)
                for (int i = 0; i < PADS; i++)
                    if (whites[i] == k) {
                        int slot = (pr.slot > 16 ? 17 : 1) + i;
                        if (slot==pr.slot) { pr.confirm=tk.notice=0; tk.redraw=1; return; }
                        pr.slot=slot;
                        pr.confirm = tk.notice = 0;
                        if (!pr.refresh)
                            pr.refresh = 1;
                        tk.redraw = 1;
                    }
            return;
        }
        if (tk.nav30.open) {menu_key30(k);return;}
        // SEQ + pad must work on both sides of the long-press deadline.
        if (tk.page==STEPS && sq.view==PIANO26 && !part28.open &&
            (tk.btn&BIT_T(B_SEQ)) && white29(k)>=0) {
            tk.pads|=BIT_T(k);
            tk.redraw=1;
            turn26(EN_PRESET,white29(k)-ID_T);
            return;
        }
        if (tk.k29.arm) {
            int b=tk.k29.arm-1,w=white29(k);
            tk.k29.arm=0;
            if (w>=0 && b==B_SEQ && tk.page==STEPS) {
                tk.pads|=BIT_T(k);
                enter_piano29(w);
                return;
            }
            if (w>=0 && b==B_FX && tk.page==FXPAGE) open29();
        }
        if (tk.k29.open) {
            effect_key29(k,G(VEL)==1?100:G(VEL)==2?127:velocity);
            return;
        }
        if (tk.page==FILES && G(PORT) && !region.active && !tk.sound28.open && !tk.ram28.open) {
            int b=black29(k);
            if (b>=0 && b<6) {
                // File shortcuts cannot enter a folder, replace a pad or start a write.
                tk.pads|=BIT_T(k);
                br.pendingDir=tk.replace=tk.notice=0;
                tk.redraw=1;
                if (b<2) browser_move(b?1:-1);
                else if (b==2 || b==3) {
                    if (pending_turn22()) app_say("Check selection","Press again");
                    else if (!tk.connected || seeking_t() || !tk.count || br.isdir[tk.file])
                        app_say("Select a WAV","");
                    else if (b==2) repeat_cue28();
                    else load_t(1,0);
                }
                else if (b==4) open_sound28();
                else open_memory28();
                return;
            }
        }
        if (tk.sound28.open) {
            tk.pads|=BIT_T(k);
            tk.sound28.help=tk.notice=0;
            tk.redraw=1;
            for (int id=0;id<PADS;id++) if (k==whites[id]) {
                if (tk.page==MAIN)
                    live_key_t(k,G(VEL)==1?100:G(VEL)==2?127:velocity);
                else {
                    song.pick[LANE(id)]=id/4;
                    song.slot=LANE(id);
                    sound_button28(B_SEL);
                }
                break;
            }
            return;
        }
        if (tk.ram28.open) {
            tk.pads|=BIT_T(k);
            for (int i=0;i<PADS;i++) if (k==whites[i]) tk.ram28.pad=i;
            tk.ram28.help=tk.notice=0;
            tk.redraw=1;
            return;
        }
        if (chop.parts) {
            tk.pads|=BIT_T(k);
            if (lab27.saving) return; // A key queued before the SAVE edge was drained.
            tk.replace=tk.notice=0;
            for (int i=0;i<chop.parts;i++) if (k==whites[i]) {
                if (lab27.open) { slice27(i);return; }
                tk.focus=chop.edit?chop.edge:1;
                hear_chop(i,G(VEL)==1?100:G(VEL)==2?127:velocity);
            }
            return;
        }
        if (tk.dj) {
            tk.pads |= BIT_T(k);
            deck_key(k, 1);
            return;
        }
        if (tk.groupPad) {
            tk.pads |= BIT_T(k);
            for (int i = 0; i < PADS; i++)
                if (whites[i] == k)
                    tk.groupPad = i + 1;
            tk.notice = 0;
            tk.redraw = 1;
            return;
        }
        if (part28.open) {part_key28(k);return;}
        if (tk.page==STEPS && sq.view==PIANO26) {
            if (tk.k29.jump) {jump29(k);return;}
            key26(k,G(VEL)==1?100:G(VEL)==2?127:velocity);
            return;
        }
        if (tk.page==STEPS && (sq.setup || !tk.rec || sq.view==LIVE12) && seq_key(k)) return;
        tk.clearPad = tk.replace = 0;
        int note = 53 + k + 12 * G(OCT);
        int vel = G(VEL) == 1 ? 100 : G(VEL) == 2 ? 127 : velocity;
        if (tk.perf25) {perform25(k,vel);return;}
        if (tk.page==TRIM && IS_PADS && CURRENT_MODE!=SLICE) {
            int id=ID_T;
            if (live_key_t(k,vel)) {
                if (ID_T!=id) peaks_t();
                return;
            }
        }
        if (tk.page==FXPAGE && key11(k))
            return;
        if ((tk.page == FILES || (tk.page==STEPS && sq.view==LIVE12) || ((tk.page == MAIN || tk.page==FXPAGE) && IS_PADS)) && live_key_t(k, vel))
            return;
        tk.held[k] = note;
        tk.volume[k] = vel;
        tk.outch[k] = G(PORT) ? 0 : G(TX);
        send_key_t(k, 1);
        if (G(LOCAL) && !tk.arp)
            event_t(KEYSRC, note, vel);
        if (tk.rec) {
            unsigned irq=plat_lock();
            key_record16(note,vel);
            plat_unlock(irq);
        }
    }
}
static void dispatch13(int k,int v) {
    unsigned bit=BIT_T(k);
    if (v && (tk.keys&bit)) { key13(k,0); tk.keys&=~bit; }
    if (!v && !(tk.keys&bit)) return;
    if (v==128) {
        v=touch_vel_contact(k);
        if (!v) v=100;
    }
    if (v && !tk.keys) { tk.nextarp=plat_ms(); tk.arpindex=0; }
    key13(k,v);
    if (v) tk.keys|=bit;
    else tk.keys&=~bit;
    if (!v && !tk.keys && tk.page==STEPS && sq.view==PIANO26 && sq.advance26) step26(1);
#ifdef PLAT_HOST
    if (v) downs13++; else ups13++;
#endif
}
// Between LCD transfers service playable keys. Never run button,
// encoder, pattern navigation or storage code inside a draw.
static void play_strip13(void) {
#ifdef PLAT_HOST
    if (stalled13) return;
#endif
    if (tk.nav30.open || tk.k29.arm || tk.k29.open) return;
    if (tk.page==FILES || tk.page==TRIM || pr.open || tk.groupPad || tk.loading || busy_t || tk.arp || input13.over) return;
    if (tk.page==STEPS && (sq.view!=LIVE12 || sq.erase)) return;
    for (int n=0;n<8 && input13.r!=input13.w && qw-qr<56;n++) {
        unsigned i=input13.r;
        Edge13 e=input13.events[i&(EDGE_COUNT-1)];
        if (e.key>=NKEYS) break;
        if (tk.page==STEPS && e.vel) {
            int white=0;
            for (int j=0;j<PADS;j++) if (e.key==whites[j]) white=1;
            if (!white) break;
        }
        input13.r=i+1;
        dispatch13(e.key,e.vel);
    }
}
// Encoders accumulate independently of queued button edges. If both arrive
// between panel polls, the displayed selection is no longer safe to commit.
static int pending_turn22(void) {
    int moved=0;
    for (int i=0;i<NE;i++) {
        int d=plat_enc(i);
        if (!d) continue;
        turn_t(i,d);
        moved=1;
    }
    return moved;
}
static void poll_t(void) {
#ifdef PLAT_HOST
    if (stalled13 && (int32_t)(stalled13-plat_ms())>0) return;
    stalled13=0;
#endif
    // Input overrun must never leave a held gate, SHIFT or Grab active.
    if (input13.over) {
        unsigned irq=plat_lock();
        input13.r=input13.w;
        input13.over=0;
        plat_unlock(irq);
        for (int k=0;k<NKEYS;k++) if (tk.keys&BIT_T(k)) dispatch13(k,0);
        br.pendingDir=0;
        back29();
        tk.k29.arm=tk.k29.jump=0;
        tk.btn=tk.fxMute=tk.fxGrab=tk.roll=0;
        tk.notice=tk.replace=tk.clearPad=sq.confirm=pr.confirm=0;
        tk.redraw=1;
#ifdef PLAT_HOST
        overruns13++;
#endif
    }
    int ambiguous=0;
    unsigned count=0;
    while (input13.r!=input13.w && count++<32 && qw-qr<56) {
        unsigned i=input13.r;
        Edge13 e=input13.events[i&(EDGE_COUNT-1)];
        input13.r=i+1;
        if (e.key<NKEYS) dispatch13(e.key,e.vel);
        else {
            int b=e.key-NKEYS;
            if (e.vel) {
                tk.btn|=BIT_T(b);
                int project=pr.open && (b==B_SAVE || b==B_SEL || b==B_EDIT || b==B_PLAY || b==B_SEQ || b==B_FX);
                int file=!pr.open && tk.page==FILES && G(PORT) &&
                    (b==B_SEL || b==B_OCTDN || b==B_EDIT || b==B_ARP || b==B_REC || b==B_FX);
                int chopAction=chop.parts && (b==B_SEL || b==B_SEQ || b==B_SAVE || b==B_LFO);
                if ((project || file || chopAction || ((tk.ram28.open || part28.open) && b==B_SEL) || ((tk.gen25 || sq.view==PIANO26) && b==B_EDIT)) && !tk.loading) {
                    ambiguous |= pending_turn22();
                    if (ambiguous) {
                        br.pendingDir=pr.confirm=tk.replace=0;
                        app_say("Check selection","Press again");
                        continue;
                    }
                }
                button_t(b);
            }
            else {
                tk.btn&=~BIT_T(b);
                if (tk.k29.arm==b+1) tk.k29.arm=0;
                if (b==B_ARP && tk.k29.jump==2) {tk.k29.jump=0;tk.redraw=1;}
                if (b==B_ENV && tk.fxMute) { tk.fxMute=0; tk.redraw=1; }
            }
        }
    }
    pending_turn22();
    // Resolve SEL only after queued EDIT edges and accumulated encoder turns.
    if (br.pendingDir && !(tk.btn&BIT_T(B_SEL)) && input13.r==input13.w) {
        int request=br.pendingDir;
        br.pendingDir=0;
        if (!(tk.btn&BIT_T(B_EDIT)) && !pr.open && !region.active) {
            if (request<0 && tk.page!=FILES) page_t(FILES);
            else if (request==tk.file+1 && tk.page==FILES && G(PORT) &&
                     tk.connected && tk.count && !seeking_t() &&
                     br.isdir[tk.file] && plat_drive_usb()) browser_enter();
        }
    }
    if (tk.bouncing && !bounce_t) finish_bounce();
    if (tk.loading && !capture) capture_end_t(0);
    uint32_t now=plat_ms();
    if (tk.k29.arm && input13.r==input13.w && (int32_t)(now-tk.k29.due)>=0) {
        int b=tk.k29.arm-1;
        tk.k29.arm=0;
        if (tk.btn&BIT_T(b)) {
            if (b==B_SEQ && tk.page==STEPS) enter_piano29(-1);
            if (b==B_FX && tk.page==FXPAGE) open29();
        }
    }
    takt_clock(now);
    if (count || !lights13.valid || now-lights13.at>=4) update_lights13(now);
}
void app_init(void) {
    remote32=(__typeof__(remote32)){0};
    punch32.depth=morph32.valid=0;
    input13.enabled=0;
    gatePanic13=lights13.valid=0;
    for (int i=0;i<PADS;i++) attackStamp13[i]=plat_ms()-500;
    tk = (__typeof__(tk)){.page=MAIN};
    pr = (__typeof__(pr)){0};
    jobs_t = 0;
    deck_div = 2;
    deck_cut = 0;
    for (int i = 0; i < 4; i++)
        deck_ctl[i] = deck_fields[i].def;
    ahead_valid = 0;
    prev_limit = smoothed = 1.f;
#ifdef PLAT_HOST
    drop_test = getenv("TAKT_TEST_DROP") != 0;
    (void)plat_cpu2_set(!getenv("TAKT_TEST_SINGLE"));
#else
    (void)plat_cpu2_set(1);
#endif
    region=(__typeof__(region)){0};
    cached24=cue.full28=offline24=0;
    cue_level = tail_cue = 0;
    busy_t = capture = recorded = flush_t = 0;
    silence_t();
    song = (Project){0};
    cue.opened = cue.armed = cue.failed = ear.loop28 = ear.playing = reset_seq = 0;
    lab27=(__typeof__(lab27)){0};
    chop=(__typeof__(chop)){0};
    rack_init();
    bank_init();
    int size = plat_store_load(OBJ_SETTINGS, &studio, sizeof studio);
    int extended=size==(int)sizeof studio;
    int bankRead=extended || size==(int)SESSION14;
    if ((bankRead || size==SESSION11) && song.magic == MAGIC_PAD)
        size = sizeof song;
    if (!rack_ok(&rack_t))
        rack_init();
    int expected = song.magic == MAGIC_PAD    ? (int)sizeof song
                   : song.magic == MAGIC_GRID ? GRID_SIZE
                                              : LEGACY_T;
    if (song.magic != MAGIC_PAD)
        G(HUE) = 0;
    int fresh = size != expected || !valid_song();
    if (fresh) {
        rack_init();
        song = (Project){0};
        song.magic = MAGIC_FOLDERS;
        for (int i = 0; i < NG; i++)
            G(i) = globalpar[i].def;
        for (int s = 0; s < 8; s++)
            reset_patch(s);
    }
    if (song.magic == MAGIC_T) {
        for (int i = 0; i < NP; i++) {
            song.p[0][i] = song.p[6][i];
            song.p[1][i] = song.p[7][i];
        }
        song.slot = song.slot == 7 ? 1 : 0;
        song.magic = MAGIC_FOLDERS;
    }
    if (song.magic != MAGIC_GRID && song.magic != MAGIC_PAD) {
        song.bars = 1;
        song.previewGain = 60;
        song.quiet = song.mute = 0;
        for (int j = 0; j < 16; j++)
            song.grid[0][song.slot][j] = song.step[j];
        song.magic = MAGIC_GRID;
    }
    if (song.magic != MAGIC_PAD) {
        for (int i = 0; i < PADS; i++) {
            int l = LANE(i);
            song.mode[i] = (i >= 4 || fresh) ? SHOT : song.p[l][MODE];
            song.start[i] = i >= 4 ? 0 : song.p[l][BEGIN];
            song.end[i] = i >= 4 ? 100 : song.p[l][END];
        }
        for (int l = 0; l < LANES; l++) {
            if (song.p[l][HEAT] == 8)
                song.p[l][HEAT] = 0;
            if (song.p[l][ECHO] == 20)
                song.p[l][ECHO] = 0;
        }
        song.magic = MAGIC_PAD;
    }
    if (fresh || !extended || !mix_valid(&mix15)) inherit_mix();
    // Read layout preferences before placing the two flash pairs.
    restore_t(0);
    restore_t(1);
    roll_mask=roll_phase=0;
    restore_groups();
    if (fresh || !bankRead || !bank_ok(&bank12,&song)) bank_init();
    reset12();
    bounce_t = 0;
    pressure_t = 0;
    limit_t = NUMV;
    br.pendingDir=0;
    br.active = br.level = br.more = br.offset = br.skip = br.seek = 0;
    br.folders = 1;
    G(PORT) = 0;
    tk.target = PICK(G(USER));

    plat_usb_audio_full(G(FULL));
    plat_usb_play_gain(G(MON) * 1350u / 100u);
    peaks_t();
}
void app_ui_init(void) {
    restore31();
    if (tk.nav30.start && !pr.recovered) {
        page_t(MIDISET);
        tk.nav30.open=LAUNCH30;
    }
    start_input13();
    if (pr.recovered)
        app_say((pr.recovered & 2) ? "Flash audio error" : "Backup restored", "");
    tk.intro = tk.nav30.fast?0:plat_ms()+850;
    tk.redraw = 1;
}
void app_input_only(void) {
    poll_t();
    if (cue.opened || cue.armed)
        cue_poll();
}
#ifdef PLAT_HOST
int app_host_cmd(const char *cmd,const char *a,const char *b,const char *c,const char *d) {
    (void)b; (void)c; (void)d;
    if (!strcmp(cmd,"pressure14")) { app_overload(); return 1; }
    if (strcmp(cmd,"stallpanel")) return 0;
    stalled13=plat_ms()+clamp(atoi(a),1,1000);
    return 1;
}
static int consistent_t(void) {
    if ((tk.dj && (tk.page != FXPAGE || tk.deckPad < 0 || tk.deckPad >= PADS)) ||
        deck_mark < 0 || deck_mark > 999 || deck_div < 0 || deck_div > 4 ||
        deck_state < 0 || deck_state > DJ_REPEAT || (!tk.dj && deck_cut))
        return 0;
    if ((hold_mask & ~pad_mask) || tk.groupPad < 0 || tk.groupPad > PADS ||
        (tk.groupPad && (tk.page != MAIN || !IS_PADS)))
        return 0;
    for (int i = 0; i < PADS; i++)
        if (song.group[i] > GROUPS_T || song.choke[i] != (song.group[i] == 1))
            return 0;
    for (int l=0;l<LANES;l++) if (capacity28(l)<used28(l) || capacity28(l)>PAIR28) return 0;
    if (part28.preview>2 || part28.copied>16+EXTRAS || (part28.preview && !part28.open) ||
        (part28.open && (tk.page!=STEPS || sq.setup || tk.gen25 || sq.chain || tk.rec ||
         part28.repeat>4 || part28.error>SKIP28 || part28.bar!=EDITBAR ||
         (part28.preview && (!pending28() || part28.error))))) return 0;
    if (sq.first28>=HIST28 || sq.count28>HIST28 || sq.pos28>sq.count28) return 0;
    if (region.active && region.mode28>CUT_FINE28) return 0;
    if (ear.loop28 && (!ear.playing || ear.ready!=ear.limit || (!region.active && !lab27.open))) return 0;
    if (tk.sound28.open && ((tk.page!=MAIN && tk.page!=FILES) || tk.groupPad ||
        tk.ram28.open || pr.open || lab27.open || region.active)) return 0;
    if (tk.ram28.open && ((tk.page!=FILES && !tk.groupPad) || tk.ram28.pad>=PADS ||
        tk.ram28.share[0]>200 || tk.ram28.share[1]>200 || pr.open || lab27.open || ear.playing)) return 0;
    if (lab27.open && (!chop.parts || lab27.dst>=PADS || lab27.first<0 ||
        lab27.frames<256 || lab27.first+lab27.frames>ramclip[ID_T].len ||
        lab27.norm>5 || lab27.ratio<50 || lab27.ratio>200 ||
        (lab27.ready && ear.limit!=(unsigned)target27()))) return 0;
    if (chop.parts && (tk.page!=TRIM || pr.open || chop.parts<1 || chop.parts>16 ||
        chop.part<0 || chop.part>=chop.parts || chop.dst<0 || chop.dst>=16 || chop_length()<256)) return 0;
    if (chop.parts) {
        if (chop.mark[0]<origin16() || chop.mark[chop.parts]>origin16()+chop_width()) return 0;
        for (int j=0;j<chop.parts;j++) if (chop.mark[j]+256>chop.mark[j+1]) return 0;
    }
    if (!mix_valid(&mix15) || !bank_ok(&bank12,&song) || sq.current<0 || sq.current>15 || !bank12.len[sq.current] ||
        sq.view<0 || sq.view>PIANO26 || sq.queued>15 || sq.queued< -1 || sq.pos>16 ||
        (sq.chain && (!bank12.used || sq.index>=bank12.used))) return 0;
    if (!rack_ok(&rack_t) || !valid_song() || tk.page < MAIN || tk.page > FILES || tk.target < 0 || tk.target >= PADS ||
        tk.focus < 0 || tk.focus > 3 || tk.cursor < 0 || tk.cursor >= G(LENGTH) ||
        tk.bar < 0 || tk.bar >= song.bars || tk.step < 0 || tk.step >= G(LENGTH) ||
        tk.playingBar < 0 || tk.playingBar >= bank12.len[sq.current] || tk.file < 0 || tk.count > ROWS_T ||
        (tk.count ? tk.file >= tk.count : tk.file != 0) || voices_on > NUMV)
        return 0;
    if (sq.view==PIANO26 && (tk.page!=STEPS || sq.setup || tk.rec || sq.pitch26<1 ||
        sq.pitch26>127 || sq.len26>15 || sq.oct26< -3 || sq.oct26>3)) return 0;
    if ((tk.perf25 && (!IS_PADS || tk.page!=MAIN || !ramclip[ID_T].len ||
         CURRENT_MODE==SLICE || tk.scale25>=6 || pitch25(0)<1 || pitch25(15)>127)) ||
        (tk.gen25 && (tk.page!=STEPS || !sq.setup || tk.rec || tk.hits25>G(LENGTH) ||
         tk.shift25>=G(LENGTH) || tk.playingBar>=song.bars))) return 0;
    if ((tk.padRec && (!tk.play || !tk.rec || tk.page != MAIN)) ||
        (region.active && (!tk.connected || tk.page != FILES || region.length < 256 ||
                           region.first > region.total || region.length > region.total - region.first)) ||
        (ear.playing && ((!lab27.open && (!tk.connected || tk.page!=FILES)) || !ear.limit || ear.read>ear.ready || ear.ready>ear.limit)))
        return 0;
    for (int i = 0; i < PADS; i++) {
        const Clip *c = ramclip + i;
        if (!c->len)
            continue;
        int l = LANE(i);
        if (c->len < 256 || c->len > capacity28(l) || c->hz < 1000 || c->hz > 96000 ||
            c->data < lane28(l) || c->data > end28(l) - c->len)
            return 0;
        for (int j = l; j < i; j += LANES) {
            const Clip *other = ramclip + j;
            if (other->len && c->data < other->data + other->len && other->data < c->data + c->len)
                return 0;
        }
    }
    return 1;
}
int app_expect(const char *s, int *got) {
#define CHECK(n, v)                                                                                          \
    if (!strcmp(s, n)) {                                                                                     \
        *got = (v);                                                                                          \
        return 1;                                                                                            \
    }
    CHECK("consistent", consistent_t());
    CHECK("lab27",lab27.open);
    CHECK("src27",lab27.frames);
    CHECK("dst27",lab27.dst);
    CHECK("frames27",target27());
    CHECK("grid27",lab27.grid);
    CHECK("factor27",lab27.open?factor27():0);
    CHECK("ready27",lab27.ready);
    CHECK("saving27",lab27.saving==1);
    CHECK("dry27",lab27.open && !lab27.ready && ear.playing);
    int padCount=0;
    for (int i=0;i<PADS;i++) padCount+=!!ramclip[i].len;
    CHECK("pads27",padCount);
    CHECK("edges16",chop.edit);
    CHECK("zoom28",chop.zoom28);
    CHECK("left16",chop.mark[chop.part]);
    CHECK("right16",chop.mark[chop.part+1]);
    CHECK("attacks13",audible13);
    CHECK("queuefull13",queueFull13);
    CHECK("downs13",downs13);
    CHECK("ups13",ups13);
    CHECK("pending13",input13.w-input13.r);
    CHECK("overflow13",overruns13);
    CHECK("held13",tk.keys);
    CHECK("draws13",draws13);
    CHECK("ledWrites13",lightUpdates13);
    CHECK("light13",G(LIGHT));
    CHECK("bright13",lights13.bright);
    CHECK("medium13",lights13.mid);
    CHECK("dim13",lights13.dim);
    CHECK("prefs31",prefs31()&1023);
    CHECK("menu30",tk.nav30.open);
    CHECK("map29",tk.k29.open);
    CHECK("bank29",tk.k29.bank);
    CHECK("hold29",tk.k29.hold);
    CHECK("stack29",tk.k29.count);
    CHECK("jump29",tk.k29.jump);
    CHECK("fav29",rack_t.direct[0]);
    CHECK("raw29",rack_t.id);
    CHECK("mfx", number11(rack_t.id));
    CHECK("fxmask", rack_t.mask);
    CHECK("postK1",rack_t.params[0][0]);
    CHECK("postK4",rack_t.params[0][3]);
    CHECK("grab19",tk.fxGrab);
    CHECK("assign19",tk.fxAssign);
    CHECK("bus", tk.bus+1);
    CHECK("bus2", second_index(rack_t.post[0]));
    CHECK("post", rack_t.enabled);
    CHECK("parallel", rack_t.parallel);
    CHECK("mute_fx", tk.fxMute);
    CHECK("fxlive", enabled11());
    CHECK("fxon", rack_t.on);
    CHECK("fxactive", fxu.active);
    CHECK("fxlimit", rack_t.safe);
    CHECK("fxloop", fxu.locked);
    CHECK("fxtime", (int)(fxu.len+.5f));
    CHECK("fxgrid", fxu.beat);
    CHECK("motion", rack_t.steps);
    CHECK("motionrec", tk.motionRec);
    CHECK("punch32",punch32.depth);
    CHECK("remote32",remote32.mode);
    CHECK("morph32",morph32.pos);
    CHECK("decay32",P(DEC));
    CHECK("fx1", rack_t.knob[rack_t.id][0]);
    CHECK("fx2", rack_t.knob[rack_t.id][1]);
    CHECK("fx3", rack_t.knob[rack_t.id][2]);
    CHECK("fx4", rack_t.knob[rack_t.id][3]);
    CHECK("manager", pr.open);
    CHECK("project", pr.slot);
    CHECK("pvalid", pr.valid);
    CHECK("previous16",pr.previous);
    CHECK("pair16",pr.pair);
    CHECK("savedbpm16",pr.valid==1?work_t.disk[pr.active].h.info.settings.g[BPM]:0);
    CHECK("presult", pr.result);
    CHECK("pconfirm", pr.confirm);
    CHECK("pnaming", pr.naming);
    CHECK("name21", pr.name[0]);
    CHECK("ppads", pr.pads);
    CHECK("pmap", (int)pr.used);
    CHECK("backup", pr.recovered);
    CHECK("tune", param_t(TUNE));
    CHECK("lock15", locked15(ID_T));
    CHECK("roll15", mix15.roll);
    CHECK("part28",part28.open);
    CHECK("draft28",!!part28.preview);
    CHECK("fault28",part28.error);
    CHECK("mask28",part28.masks[tk.cursor]);
    CHECK("copied28",part28.copied);
    CHECK("undoN28",sq.pos28);
    CHECK("redoN28",sq.count28-sq.pos28);
    CHECK("redo15", sq.redo);
    CHECK("pre15",sq.pre);
    CHECK("parts15",chop.parts);
    CHECK("part15",chop.part);
    CHECK("dest15",chop.dst);
    CHECK("tempo_flash", tk.tempoUntil != 0);
    CHECK("dj", tk.dj);
    CHECK("deck", tk.deckPad);
    CHECK("djstate", deck_state);
    CHECK("speed", deck_rate);
    CHECK("position", deck_mark);
    CHECK("division", deck_div);
    CHECK("cut", deck_cut);
    CHECK("brake", deck_ctl[1]);
    CHECK("sensitivity", deck_ctl[0]);
    CHECK("djlevel", deck_ctl[3]);
    CHECK("djpitch", deck_ctl[2]);
    CHECK("destination", bounce_id);
    CHECK("slot", song.slot);
    CHECK("confirm", tk.replace != 0 && tk.notice != 0);
    CHECK("cursor", tk.cursor);
    CHECK("view",sq.view);
    CHECK("setup17",sq.setup);
    CHECK("row17",sq.row);
    CHECK("boost17",3*boost17(0));
    CHECK("cue17",3*boost17(1));
    CHECK("options17",mix15.options>>4);
    CHECK("length17",G(LENGTH));
    CHECK("pat",bank12.selected+1);
    CHECK("sounding",sq.current+1);
    CHECK("queued",sq.queued+1);
    CHECK("allocated",start12(16));
    CHECK("chain",sq.chain);
    CHECK("links",bank12.used);
    CHECK("pos12",sq.index);
    CHECK("first12",bank12.order[0]+1);
    CHECK("repeat12",bank12.repeat);
    CHECK("pre",sq.pre);
    CHECK("swing",bank12.swing);
    CHECK("click",bank12.click);
    CHECK("quant",bank12.grid);
    CHECK("strength",bank12.strength);
    CHECK("layers",layercount12(-1));
    CHECK("hit12",note12(16*EDITBAR+tk.cursor,ID_T));
    CHECK("vel12",vel12(16*EDITBAR+tk.cursor,ID_T));
    CHECK("tick12",tick12(16*EDITBAR+tk.cursor,ID_T));
    CHECK("used12",populated12(EDITBAR));
    CHECK("count12",bank12.count);
    CHECK("steps12",tk.step);
    CHECK("focus", tk.focus);
    CHECK("bpm", G(BPM));
    CHECK("steps", G(LENGTH));
    CHECK("seeking", seeking_t());
    CHECK("checksum", ramclip[ID_T].len ? (int)(cp_crc(0, (const uint8_t *)ramclip[ID_T].data, 2 * ramclip[ID_T].len) & 0x7fffffffu) : 0);
    CHECK("pad", ID_T);
    CHECK("targetpad", TARGET_T);
    CHECK("padmask", pad_mask);
    CHECK("piano",sq.view==PIANO26);
    CHECK("write26",sq.write26);
    CHECK("pitch26",sq.pitch26);
    CHECK("len26",length26(cell26(),ID_T));
    CHECK("velocity26",velocity_at26(sq.pitch26));
    CHECK("perf25",tk.perf25);
    CHECK("link25",tk.link25);
    CHECK("gen25",tk.gen25);
    CHECK("mask25",tk.mask25);
    CHECK("last25",tk.last25);
    CHECK("scale25",tk.scale25);
    CHECK("oct25",tk.oct25);
    CHECK("notes25",step_lights15(EDITBAR,ID_T));
    CHECK("padrec", tk.padRec);
    CHECK("bounce", tk.bouncing);
    CHECK("layout", G(HUE));
    CHECK("used", used28(LANE(ID_T)));
    CHECK("connected28",tk.connected);
    CHECK("local28",G(LOCAL));
    CHECK("loop28",ear.loop28);
    CHECK("dc28",lab27.dc28);
    CHECK("mode28",region.mode28);
    CHECK("short28",region.short28);
    CHECK("sound28",tk.sound28.open);
    CHECK("hq28",hq28());
    CHECK("hqlive28",batch.hq);
    CHECK("lim28",!!meter28.limit);
    CHECK("meter28",!!(meter28.peak[0] || meter28.peak[1]));
    CHECK("ram28",tk.ram28.open);
    CHECK("capA",capacity28(0));
    CHECK("capB",capacity28(1));
    CHECK("capC",capacity28(2));
    CHECK("capD",capacity28(3));
    CHECK("room28",room_t(TARGET_T));
    CHECK("choke", song.group[ID_T]);
    CHECK("group_pad", tk.groupPad);
    CHECK("group", song.group[tk.groupPad ? tk.groupPad - 1 : ID_T]);
    CHECK("hold", hold_mask);
    CHECK("roll", tk.roll);
    CHECK("bypass", tk.fxOff);
    CHECK("row0", song.hit[EDITBAR][song.slot][0] >> 6);
    CHECK("row1", song.hit[EDITBAR][song.slot][1] >> 6);
    CHECK("target", G(USER));
    CHECK("bar", tk.bar);
    CHECK("bars", song.bars);
    CHECK("playingBar", tk.playingBar);
    CHECK("mute", song.mute);
    CHECK("lanes", lane_mask);
    CHECK("cue", ear.playing);
    CHECK("buffered14",ear.ready);
    CHECK("stalls14",starves14);
    CHECK("depth14",br.level);
    CHECK("cue_open", cue.opened);
    CHECK("cached", ear.limit);
    CHECK("cuehz", ear.hz);
    CHECK("workers", jobs_t);
    CHECK("cpu2", plat_cpu2_on());
    CHECK("region", region.active);
    CHECK("first", region.first);
    CHECK("length", region.length);
    CHECK("root", br.base[0] == '/' && !br.base[1]);
    CHECK("previewGain", song.previewGain);
    CHECK("cue_error", cue.failed);
    CHECK("quiet", song.quiet);
    CHECK("step4", CELL(4));
    CHECK("step8", CELL(8));
    CHECK("index", br.offset + tk.file);
    CHECK("folders", br.folders);
    CHECK("folder", br.isdir[tk.file]);
    CHECK("more", br.more);
    CHECK("scanning", br.active && !br.more);
    CHECK("rate", clip_at(song.slot)->hz);

    CHECK("page", tk.page);
    CHECK("mode", CURRENT_MODE);
    CHECK("oct", G(OCT));
    CHECK("level", param_t(LEVEL));
    CHECK("rx", G(RX));
    CHECK("loaded", clip_at(song.slot)->len);
    CHECK("echo", P(ECHO));
    CHECK("voices", voices_on);
    CHECK("budget14",limit_t);
    CHECK("count", tk.count);
    CHECK("port", G(PORT));
    CHECK("capture", capture);
    CHECK("step0", CELL(0));
    CHECK("step1", CELL(1));
    CHECK("arp", tk.arp);
    CHECK("dirty", tk.dirty);
    CHECK("seq", tk.play);
    CHECK("rec", tk.rec);
    CHECK("start", song.start[ID_T]);
    CHECK("end", song.end[ID_T]);
    CHECK("tone", P(TONE));
    CHECK("depth", P(DEPTH));
    CHECK("heat", P(HEAT));
    CHECK("attack", P(ATT));
#undef CHECK
    return 0;
}
#endif
