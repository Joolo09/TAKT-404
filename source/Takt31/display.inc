/* SPDX-License-Identifier: MPL-2.0 */
#include "takt_art.h"
#define INK RGB(0, 0, 0)
#define PAPER RGB(255, 255, 255)
#define FAINT RGB(176, 176, 176)
#define RULE RGB(57, 57, 57)
#define SKY RGB(182, 182, 182)
#define TXT(x, y, f, s, c) cv_text((x), (y), &FONT_##f, (s), (c))
static uint16_t accent_t(void) {
    return PAPER;
}
static uint16_t gray_t(unsigned a) {
    unsigned v = a * 17;
    return RGB(v, v, v);
}
static void paint4(const unsigned char *src, int x, int y, int w, int h) {
    int lo = -cv_oy - y, hi = lo + 24;
    if (lo < 0)
        lo = 0;
    if (hi > h)
        hi = h;
    for (int j = lo; j < hi; j++)
        for (int i = 0; i < w; i += 2) {
            unsigned pair = src[(j * w + i) / 2];
            if (pair >> 4)
                cv_pset(x + i, y + j, gray_t(pair >> 4));
            if (pair & 15)
                cv_pset(x + i + 1, y + j, gray_t(pair & 15));
        }
}
void app_splash(void) {
    for (int y = 0; y < 240; y += 24) {
        cv_begin(240, 24, INK);
        cv_oy = -y;
        paint4(splash_404, 0, 0, 240, 240);
        cv_blit(0, y);
    }
    lcd_sync();
}
static uint16_t blend_t(uint16_t bg, uint16_t fg, int amount) {
    int r = ((bg >> 11) * (255 - amount) + (fg >> 11) * amount) / 255;
    int g = (((bg >> 5) & 63) * (255 - amount) + ((fg >> 5) & 63) * amount) / 255;
    int b = ((bg & 31) * (255 - amount) + (fg & 31) * amount) / 255;
    return (uint16_t)((r << 11) | (g << 5) | b);
}
static void mid_t(int x, int y, const felucca_font_t *f, const char *s, uint16_t color) {
    cv_text(x - text_w(f, s) / 2, y, f, s, color);
}
static void right_t(int x, int y, const felucca_font_t *f, const char *s, uint16_t color) {
    cv_text(x - text_w(f, s), y, f, s, color);
}
static void fit_t(int x, int y, int w, const felucca_font_t *f, const char *s, uint16_t color) {
    char t[48];
    int i = 0;
    for (; *s && i < 44; s++) {
        if ((uint8_t)*s >= 128 && ((uint8_t)*s & 0xc0) == 0x80)
            continue;
        t[i++] = (uint8_t)*s >= 128 ? '?' : *s;
        t[i] = 0;
        if (text_w(f, t) > w) {
            i--;
            break;
        }
    }
    t[i] = 0;
    cv_text(x, y, f, t, color);
}
static const char *fieldtext_t(int gl, int i, int value, char *s) {
    static const char *const orders[] = {"Up", "Down", "Bounce"}, *const speeds[] = {"1/8", "1/16", "1/32"};
    static const char *const inputs[] = {"Both", "USB", "TRS", "Off"}, *const touches[] = {"Live", "100",
                                                                                           "127"};
    static const char *const lights[] = {"Off", "Low", "High"}, *const colors[] = {"Pads", "Keys", "Keys"};
    if (gl) {
        switch (i) {
        case ORDER:
            return orders[value];
        case SPEED:
            return speeds[value];
        case INPUT:
            return inputs[value];
        case RX:
            if (!value)
                return "Omni";
            break;
        case TX:
            if (!value)
                return "Off";
            break;
        case LOCAL:
            return value ? "On" : "Off";
        case PORT:
            return value ? "Drive" : "PC";
        case FULL:
            return value ? "Full" : "Knob";
        case USER:
            return tracks_t[value];
        case VEL:
            return touches[value];
        case LIGHT:
            return lights[value];
        case HUE:
            return colors[value];
        }
    } else {
        if (i == SHAPE)
            return waves[value];
        if (i == DEST)
            return dests[value];
        if (i == RATE) {
            char *p = num_t(s, value / 10);
            *p++ = '.';
            num_t(p, value % 10);
            return s;
        }
    }
    num_t(s, value);
    return s;
}
static void seconds_t(char *s, unsigned frames) {
    char *end = num_t(s, frames / region.hz);
    unsigned fraction = (frames % region.hz) * 100 / region.hz;
    *end++ = '.';
    *end++ = '0' + fraction / 10;
    *end++ = '0' + fraction % 10;
    *end = 0;
}
static const char *const group_text[] = {"Off", "1", "2", "3", "4", "5", "6", "7", "8"};
#include "screen25.inc"
#include "roll_screen26.inc"
#include "part_screen28.inc"
#include "seq_screen.inc"
#include "lab_screen27.inc"
#include "memory_screen28.inc"
#include "region_screen28.inc"
#include "sound_screen28.inc"
#include "menu_screen30.inc"
static void dials_t(void) {
    if (tk.nav30.open==RESET33) {
        mid_t(120,198,&FONT_B,"SAVE   Reset",PAPER);
        mid_t(120,217,&FONT_XS,"HOME   Cancel",FAINT);
        return;
    }
    if (tk.nav30.open) {
        mid_t(120,198,&FONT_XS,tk.nav30.open==GUIDE30?"SELECT   Topic":"SELECT   /   SEL",PAPER);
        mid_t(120,217,&FONT_T,tk.nav30.open==LAUNCH30?"GLO   USB     HOME   Exit":
              (tk.nav30.open==SYSTEM31 || tk.nav30.open==CONFIG30)?
              (prefs31()!=tk.nav30.saved?"SAVE   Apply     HOME   Menu":"Saved     HOME   Menu"):"HOME   Menu",FAINT);
        return;
    }
    if (part28.open) {part_dials28();return;}
    if (tk.sound28.open) {sound_dials28();return;}
    if (tk.ram28.open) {memory_dials28();return;}
    if (lab27.open) {lab_dials27();return;}
    if (pr.open) {
        if (pr.confirm>=3) {
            mid_t(120,198,&FONT_XS,pr.confirm==5?"USB   /   STEMS":"USB   /   MIXDOWN",PAPER);
            mid_t(120,217,&FONT_T,"44.1 kHz    16 bit    Stereo",FAINT);
            return;
        }
        static const char *keys[] = {"SELECT", "SAVE", "SEL", "K1", "SELECT", "PRESET", "SEL", "HOME"};
        static const char *tips[] = {"Slot", "Write", "Load", "USB", "Letter", "Move", "OK", "Back"};
        for (int i = 0; i < 4; i++) {
            int x = 33 + i * 58, j = i + 4 * pr.naming;
            int hot = pr.naming ? i == 0 : (pr.confirm ? i == pr.confirm : i == 0);
            cv_rect(x - 24, 193, 48, 2, hot ? PAPER : RULE);
            mid_t(x, 201, &FONT_XS, pr.previous && i==1?"OCT+":keys[j], PAPER);
            mid_t(x, 218, &FONT_XS, pr.previous && i==1?"Latest":tips[j], hot ? PAPER : FAINT);
        }
        return;
    }
    for (int k = 0; k < 4; k++) {
        if (tk.groupPad) {
            int id = ((tk.groupPad - 1) & ~3) + k, x = 33 + 58 * k;
            int focus = tk.groupPad == id + 1;
            char label[8] = "Pad ";
            cpy_t(label + 4, padname[id], 3);
            int g = song.group[id];
            cv_rect(x - 22, 193, 44, 2, RULE);
            cv_rect(x - 22, 193, g * 44 / GROUPS_T, 2, PAPER);
            if (focus)
                cv_rect(x - 24, 199, 48, 18, PAPER);
            mid_t(x, 200, &FONT_B, group_text[g], focus ? INK : PAPER);
            mid_t(x, 219, &FONT_XS, label, focus ? PAPER : FAINT);
            continue;
        }
        int x = 33 + 58 * k, gl = tk.page >= ARPSET, i = fields[tk.page][k];
        const Field *f = gl ? globalpar + i : patch + i;
        int v = gl ? G(i) : param_t(i), pct = (v - f->lo) * 100 / (f->hi - f->lo);
        char s[16];
        const char *name = f->name, *value = fieldtext_t(gl, i, v, s);
        if (tk.page==FXPAGE && !tk.dj && (tk.bus || rack_t.id)) {
            int id=current11();
            v=knobs11()[k]; pct=v;
            name=k==3?"Mix":fxbook[id].label[k];
            num_t(s,v);
            value=id?s:"-";
            if (!id) name="-";
            if (!k && (id==X_SYNC || id==X_SPACE))
                value=sync_names[index11(v,15)];
            if ((k==0 && id==X_BPM) ||
                (k==1 && (id==X_DOWN || id==X_STOP || id==X_SLICE)))
                value=grid11[grid_index(v)];
            if (id==X_BPM && k==1) {
                int slot=index11(v,8);
                if (slot) num_t(s,slot);
                else value="Free";
            }
            if (id==X_TREM && k==2) value=v<50?"Amp":"Pan";
            if (id==X_SCATTER && k==2) value=v<50?"Slow":"Fast";
            if (id==X_SCATTER && !k) num_t(s,1+index11(v,9));
            if (id==X_DJ && k==1) num_t(s,2*v-100);
            if (id==X_DJ && !k) { num_t(s,230-(218*v+50)/100); name="Len ms"; }
            if ((id==X_DJ || id==X_BPM) && k==2) value=v<50?"Off":"On";
            if (id==X_DUAL && k<2) num_t(s,(24*v+50)/100-12);
            if (id==X_SLICE && !k) num_t(s,1+index11(v,31));
            if (id==X_SCATTER && !k) num_t(s,1+(9*v+50)/100);
        }
        if (tk.dj) {
            f = deck_fields + k;
            v = deck_ctl[k];
            pct = (v - f->lo) * 100 / (f->hi - f->lo);
            name = f->name;
            num_t(s, v);
            value = s;
        }
        if (chop.parts) {
            static const char *const labels[]={"Parts","Slice","Group","To pad"};
            int values[]={chop.parts,chop.part+1,chop.group,chop.dst+1};
            name=labels[k];
            v=values[k];
            pct=v*100/(k==1?chop.parts:k==2?GROUPS_T:16);
            num_t(s,v);
            value=k==2?group_text[v]:k==3?padname[chop.dst]:s;
            if (chop.edit && k<2) {
                name=k?"End":"Start";
                v=chop.mark[chop.part+k];
                pct=v*100/ramclip[ID_T].len;
                num_t(s,v);
                value=s;
            }
        }
        if (tk.page == FILES && G(PORT) && k == 2) {
            name = "Cue vol";
            pct = song.previewGain;
            num_t(s, pct);
            value = s;
        }
        if (tk.page == FILES && G(PORT) && k == 1) {
            name = "Preview";
            value = song.quiet ? "Off" : "On";
            pct = song.quiet ? 0 : 100;
        }
        if (tk.page==STEPS) {
            static const char *const grids[]={"Free","1/32","1/16","1/8","1/4"};
            static const char *const repeats[]={"All","Hold","Once"};
            int at=16*EDITBAR+tk.cursor,max=127;
            value=s;
            if (sq.view==PIANO26) {
                if (k==0) { name="Pitch";v=sq.pitch26; }
                if (k==1) {
                    name="Gate";v=note12(at,ID_T)?length26(at,ID_T):sq.len26;
                    max=15;
                    if (!v) value="Full";
                }
                if (k==2) { name="Vel";v=velocity_at26(sq.pitch26);if (!v) v=sq.vel; }
                if (k==3) { name="Move";v=tk.cursor+1;max=G(LENGTH); }
                pct=v*100/max;
            } else if (tk.gen25) {
                if (k==0) { name="Hits"; v=tk.hits25; max=G(LENGTH); }
                if (k==1) { name="Rotate"; v=tk.shift25; max=G(LENGTH); }
                if (k==2) { name="Accent"; v=tk.accent25; max=8; if (!v) value="Off"; }
                if (k==3) { name="Vel"; v=tk.vel25; }
                pct=v*100/max;
            } else if (sq.setup) {
                static const char *const trims[]={"0 dB","+3 dB","+6 dB","+9 dB"};
                if (k<2) { name=k?"Cue":"Pads"; v=boost17(k); value=trims[v]; max=3; }
                if (k==2) { name="Steps"; v=G(LENGTH); max=16; }
                if (k==3) { name="Click"; v=bank12.click; max=5; }
                pct=v*100/max;
            } else if (sq.view==LIVE12 || sq.view==PAT12 || sq.view==CHAIN12) {
                if (k==1) {
                    int live=sq.view==LIVE12;
                    name=live?"QTZ":"Loop"; v=live?bank12.grid:bank12.repeat;
                    value=live?grids[v]:repeats[v]; max=live?4:2;
                }
                if (k==2) { name="Swing"; v=bank12.swing; max=100; }
                if (k==3 && sq.view==LIVE12) { name="Snap"; v=bank12.strength; max=100; }
                else if (k==3) { name="Click"; v=bank12.click; max=5; }
                if (k) pct=(k==2?v+50:v)*100/max;
            } else {
                if (k==1) { name="Bars"; v=song.bars; max=16; }
                if (k==2) { name="Bar"; v=tk.bar+1; max=song.bars; }
                if (k==3) { name="Note"; v=note12(at,ID_T); if (!v) value="Rest"; }
                if (sq.view==DETAIL12 && k==0) { name="Vel"; v=vel12(at,ID_T); }
                if (sq.view==DETAIL12 && k==1) { name="Shift"; v=tick12(at,ID_T); max=15; }
                if (k || sq.view==DETAIL12) pct=v*100/max;
            }
            if (!k && sq.view==PIANO26) name26(s,v);
            else num_t(s,v);
        }
        if (tk.page == FILES && k == 3) {
            name = "Pad";
            value = padname[TARGET_T];
            pct = (TARGET_T + 1) * 100 / 16;
        }
        if (region.active && k < 2) {
            name=k?"Len s":"Start s";
            unsigned frames = k ? region.length : region.first;
            seconds_t(s, frames);
            value = s;
            if (!k && frames / region.hz >= 100) {
                char *z = num_t(s, frames / region.hz);
                *z = 0;
            }
            if (region.mode28==CUT_FINE28 && frames<region.hz*10) {
                char *z=num_t(s,frames/region.hz);
                int ms=frames%region.hz*1000/region.hz;
                *z++='.';*z++='0'+ms/100;*z++='0'+ms/10%10;*z++='0'+ms%10;*z=0;
            }
            pct = clamp((int)(frames * (100.f / (k ? (region_max() + 1) : region.total))), 0, 100);
        }
        int focus = tk.focus == k;
        cv_rect(x - 22, 193, 44, 2, RULE);
        cv_rect(x - 22, 193, pct * 44 / 100, 2, focus ? PAPER : FAINT);
        if (focus) {
            cv_rect(x - 24, 199, 48, 18, PAPER);
            cv_rect(x - 25, 201, 50, 14, PAPER);
        }
        const felucca_font_t *size = text_w(&FONT_B, value) <= 44 ? &FONT_B :
                                     text_w(&FONT_XS, value) <= 44 ? &FONT_XS : &FONT_T;
        mid_t(x, 200 + (16 - size->h) / 2, size, value, focus ? INK : PAPER);
        mid_t(x, 219, &FONT_XS, name, focus ? PAPER : FAINT);
    }
}
static void top_t(void) {
    char num[12];
    num_t(num, G(BPM));
    TXT(6, 6, XS, "TAKT-404", PAPER);
    if (tk.dirty)
        cv_rect(70, 10, 3, 3, PAPER);
    mid_t(93, 6, &FONT_XS,
          tk.bouncing            ? "DUB"
          : tk.rec || tk.loading ? "REC"
          : tk.arp               ? "ARP"
          : tk.play              ? "PLAY"
          : tk.roll              ? "ROLL"
          : hold_mask            ? "HOLD"
          : tk.fxOff             ? "DRY"
                                 : "",
          PAPER);
    if (tk.tempoUntil)
        cv_rect(113, 3, 58, 18, PAPER);
    right_t(145, 4, &FONT_B, num, tk.tempoUntil ? INK : PAPER);
    TXT(148, 7, T, "BPM", tk.tempoUntil ? INK : FAINT);
    TXT(175, 6, XS, pressure_t ? "CPU" : G(PORT) ? (tk.connected ? "USB" : "OTG") : "PC", PAPER);
    // MASTER: a speaker and percentage over a rounded, 30-pixel track.
    int pct=tk.showpct;
    char *end=num_t(num,pct);
    *end++='%';
    *end=0;
    right_t(235,2,&FONT_T,num,PAPER);
    cv_rect(202,6,3,4,PAPER);
    for (int i=0;i<4;i++) cv_rect(205+i,6-i,1,4+2*i,PAPER);
    if (!pct) {
        for (int i=0;i<5;i++) {
            cv_pset(211+i,5+i,FAINT);
            cv_pset(211+i,9-i,FAINT);
        }
    }
    int fill=pct==100?30:pct?clamp((pct*30+50)/100,1,29):0;
    for (int i=0;i<30;i++) {
        int inset=(i==0 || i==29);
        cv_rect(204+i,16+inset,1,4-2*inset,i<fill?PAPER:RULE);
    }
}
#include "map_screen29.inc"
static void title_t(void) {
    if (tk.nav30.open) {
        mid_t(120,35,&FONT_B,tk.nav30.open==LAUNCH30?"MENU   33":tk.nav30.open==GUIDE30?
              tips30[tk.nav30.tip][0]:(tk.nav30.open==SYSTEM31 || tk.nav30.open==RESET33)?"SYSTEM":tk.nav30.open==INFO31?(tk.nav30.tip?"STATUS":"FIRMWARE"):"CONTROLS",PAPER);
        return;
    }
    if (tk.k29.open) {map_title29();return;}
    if (tk.sound28.open) {
        mid_t(107,35,&FONT_B,"SOUND",PAPER);
        cv_rect(149,35,24,16,PAPER);
        mid_t(161,35,&FONT_B,padname[ID_T],INK);
        return;
    }
    if (tk.ram28.open) {
        mid_t(102,35,&FONT_B,"SAMPLE RAM",PAPER);
        cv_rect(166,35,23,16,PAPER);
        mid_t(177,35,&FONT_B,padname[tk.ram28.pad],INK);
        return;
    }
    if (pr.open) {
        mid_t(120, 35, &FONT_B, pr.confirm>=3 ? "EXPORT WAV" : pr.naming ? "EDIT NAME" : pr.previous ? "PREVIOUS" : pr.slot ? "USB PROJECTS" : "INTERNAL", PAPER);
        return;
    }
    if (tk.page==FXPAGE && !tk.dj && (tk.bus || rack_t.id)) {
        const char *const labels[]={"BUS 1","BUS 2","BUS 3","BUS 4"};
        mid_t(89,36,&FONT_B,labels[tk.bus],PAPER);
        cv_rect(122,35,54,18,PAPER);
        mid_t(149,36,&FONT_XS,tk.fxOff?"DRY":tk.fxMute?"TAIL":tk.fxGrab?"GRAB":enabled11()?"ON":"OFF",INK);
        return;
    }
    if (tk.page==STEPS) { title12(); return; }
    const char *titles[] = {"CHROMATIC",    "SAMPLE EDIT", "ENVELOPE",  "EFFECTS", "MODULATION", "ARPEGGIO",
                            "PATTERN", "MIDI",        "USB AUDIO", "SYSTEM",  "SAMPLES"};
    const char *name = titles[tk.page];
    if (lab27.open) name="SAMPLE LAB";
    else if (chop.parts) name=chop.edit?"MARKERS":chop.parts==1?"COPY":"CHOP";
    else if (tk.page==TRIM && locked15(ID_T)) name="TRIM  LOCK";
    if (tk.page == MAIN && IS_PADS)
        name = tk.perf25==LINK25?"PAD LINK":tk.perf25==LEVELS25?"16 LEVELS":tk.perf25?"SCALE":
               tk.groupPad ? "MUTE GROUPS" : "PAD BANK";
    if (tk.page == FILES && G(PORT) && tk.connected)
        name = br.folders ? "FOLDERS" : "ALL WAV";
    if (region.active)
        name=region.mode28==CUT_GRID28?"CUT GRID":region.mode28==CUT_FINE28?"CUT FINE":"WAV CUT";
    int id = tk.groupPad ? tk.groupPad - 1 : tk.bouncing ? bounce_id : tk.page == FILES ? TARGET_T : ID_T;
    if (tk.dj) {
        name = "DJ VINYL";
        id = tk.deckPad;
    }
    int x = 120 - (text_w(&FONT_B, name) + 31) / 2;
    TXT(x, 35, B, name, PAPER);
    x += text_w(&FONT_B, name) + 7;
    cv_rect(x, 35, 23, 16, PAPER);
    mid_t(x + 11, 35, &FONT_B, padname[id], INK);
}
static void pad_screen(void) {
    if (tk.perf25 && tk.perf25!=LINK25) {play_screen25();return;}
    int id = tk.groupPad ? tk.groupPad - 1 : tk.bouncing ? bounce_id : ID_T;
    const Clip *c = ramclip + id;
    int group = song.group[id];
    for (int i = 0; i < PADS; i++) {
        int x = 24 + (i & 3) * 22, y = 62 + (i / 4) * 21;
        if (y+cv_oy>=24 || y+cv_oy+18<=0) continue;
        int on = (pad_mask | tk.padHeld) & BIT_T(i), loaded = ramclip[i].len > 0;
        if (tk.perf25==LINK25) on=!!(tk.link25&BIT_T(i));
        if (tk.groupPad) {
            on = group && song.group[i] == group;
            loaded = song.group[i] != 0;
        }
        uint16_t col = on ? PAPER : loaded ? SKY : RULE;
        if (i == id)
            col = PAPER;
        cv_rect(x + 2, y, 16, 18, col);
        cv_rect(x, y + 2, 20, 14, col);
        cv_rect(x + 1, y + 1, 18, 16, col);
        if (!on && i != id) {
            cv_rect(x + 1, y + 2, 18, 14, INK);
            cv_rect(x + 2, y + 1, 16, 16, INK);
        }
        mid_t(x + 10, y + 2, &FONT_XS, padname[i], on || i == id ? INK : loaded ? PAPER : FAINT);
        if (tk.groupPad && i == id)
            cv_rect(x + 4, y + 15, 12, 2, INK);
        else if (!tk.groupPad && (hold_mask & BIT_T(i)))
            cv_rect(x + 4, y + 15, 12, 2, INK);
        else if (!tk.groupPad && loaded)
            cv_rect(x + 8, y + 15, 4, 2, on || i==id ? INK : PAPER);
    }
    if (tk.perf25==LINK25) {
        mid_t(166,62,&FONT_XS,tk.padRec?"REC PAD":"PLAY PAD",FAINT);
        mid_t(166,80,&FONT_L,padname[id],PAPER);
        char line[]="1 / 4";
        line[0]='0'+linked25();
        mid_t(166,117,&FONT_B,line,FAINT);
        mid_t(120,146,&FONT_XS,tk.padRec?"REC to finish":"White keys to link",PAPER);
        mid_t(120,157,&FONT_T,"HOME to pads",FAINT);
        return;
    }
    if (tk.groupPad) {
        mid_t(166, 62, &FONT_XS, "GROUP", FAINT);
        mid_t(166, 80, &FONT_L, group_text[group], PAPER);
        mid_t(166, 111, &FONT_T, "SELECT", FAINT);
        mid_t(166, 126, &FONT_T, "EDIT Sound", PAPER);
        mid_t(120,143,&FONT_XS,"ENV Levels   LFO Scale",PAPER);
        mid_t(120,157,&FONT_T,"FX Link   PLAY Tap   GLO RAM",FAINT);
        return;
    }
    paint4(numerals_404 + 912 * ((id + 1) / 10), 129, 59, 38, 48);
    paint4(numerals_404 + 912 * ((id + 1) % 10), 167, 59, 38, 48);
    // The white span shows the trimmed range. The playhead follows the
    // newest voice on this pad, including reverse and repeated attacks.
    if (c->len && !tk.bouncing && 101+cv_oy<24 && 108+cv_oy>0) {
        int first=76*song.start[id]/100,last=(76*song.end[id]+99)/100;
        int pos=playhead;
        cv_rect(129,104,76,1,RULE);
        cv_rect(129+first,104,last-first,1,FAINT);
        if (pos>=0 && pos<c->len) {
            int head=pos*76/c->len;
            if (head>=first) cv_rect(129+first,103,head-first+1,2,PAPER);
            cv_rect(128+head,101,3,6,PAPER);
        }
    }
    mid_t(167, 108, &FONT_B,
          tk.bouncing                     ? "RESAMPLE"
          : tk.padRec && sq.pre           ? "COUNT"
          : tk.roll                       ? rolls15[mix15.roll]
          : (song.mute & BIT_T(LANE(id))) ? "MUTED"
          : hold_mask & BIT_T(id)        ? "HOLD"
          : c->len                        ? modes[CURRENT_MODE]
                                          : "Empty",
          PAPER);
    char caption[15] = "Track A";
    caption[6] = 'A' + LANE(id);
    if (group) {
        cpy_t(caption, "Group ", sizeof caption);
        num_t(caption + 6, group);
    }
    if (sq.pre && tk.padRec) num_t(caption,(sq.pre+3)/4);
    mid_t(167, 127, &FONT_XS, tk.roll && !sq.pre?"SELECT":locked15(id) && !sq.pre?"PROTECT":caption, FAINT);
    if (tk.play && !tk.bouncing && 144+cv_oy<24 && 149+cv_oy>0) {
        int step=sq.pre?(16-sq.pre%16)%16:tk.step;
        for (int j=0;j<16;j++) {
            int hot=j==step;
            cv_rect(62+j*7+2*(j/4),hot?144:146,5,hot?5:3,
                    hot?PAPER:!sq.pre && j>=G(LENGTH)?INK:j%4?RULE:SKY);
        }
    }
    if (tk.bouncing) {
        cv_rect(69, 158, 102, 3, RULE);
        cv_rect(69, 158, 102 * bounce_n / bounce_max, 3, PAPER);
    } else if (c->len) {
        int w = text_w(&FONT_B, c->name);
        fit_t(w < 136 ? 120 - w / 2 : 52, tk.play?151:140, 136, &FONT_B, c->name, PAPER);
    } else
        mid_t(120, tk.play?151:142, &FONT_XS, "SEL   /   Load WAV", FAINT);
    if (!tk.bouncing && !tk.play && !tk.nav30.full)
        mid_t(120,156,&FONT_T,"GLO   Menu    01 Piano   02 FX",PAPER);
}
#include "zoom28.inc"
static void wave_t(int head) {
    if (cv_oy+71>=24 || cv_oy+157<=0) return;
    const Clip *c = clip_at(song.slot);
    uint16_t a = accent_t();
    if (!c->len) {
        mid_t(120, 98, &FONT_B, "SEL   /   Load a WAV", FAINT);
        return;
    }
    int start = song.start[ID_T] * 207 / 100, end = song.end[ID_T] * 207 / 100;
    int left=start,right=end;
    if (chop.parts) {
        left=chop.mark[chop.part]*207/c->len;
        right=chop.mark[chop.part+1]*207/c->len;
    }
    for (int i = 0; i < 9; i++)
        cv_rect(16 + i * 26, 74, 1, 80, RULE);
    for (int x = 0; x < 208; x++) {
        int h = tk.peaks[x] * 4 / 5, u = x + 16;
        uint16_t color = x < left || x > right ? RULE : a;
        cv_rect(u, 113 - h, 1, 2 * h + 1, color);
        if (h > 4)
            cv_rect(u, 114, 1, h, blend_t(INK, color, 184));
        if (h)
            cv_pset(u, 112 - h, blend_t(INK, color, 115));
    }
    if (chop.parts) {
        for (int j=1;j<chop.parts;j++) cv_rect(16+chop.mark[j]*207/c->len,76,1,77,INK);
        cv_rect(16+left,75,1,77,PAPER);
        cv_rect(16+right,75,1,77,PAPER);
        cv_rect(16+left,74,right-left+1,2,PAPER);
        if (chop.edit) {
            int x=16+(chop.edge?right:left);
            cv_rect(x-2,70,5,4,PAPER);
            cv_rect(x-1,74,3,5,PAPER);
        }
    } else if (CURRENT_MODE == SLICE)
        for (int j = 1; j < 16; j++)
            cv_rect(16 + start + (end - start) * j / 16, 74, 1, 80, INK);
    cv_rect(15 + start, 71, 1, 86, PAPER);
    cv_rect(15 + start, 71, 6, 2, PAPER);
    cv_rect(17 + end, 71, 1, 86, PAPER);
    cv_rect(12 + end, 155, 6, 2, PAPER);
    if (head >= 0)
        cv_rect(16 + head * 207 / c->len, 71, 2, 86, PAPER);
}
static void graph_t(void) {
    if (cv_oy+75>=24 || cv_oy+152<=0) return;
    uint16_t a = accent_t();
    cv_rect(15, 113, 210, 1, RULE);
    for (int x = 0; x < 210; x += 26)
        cv_rect(15 + x, 75, 1, 77, RULE);
    int prev = 0;
    for (int x = 0; x < 210; x++) {
        float t = x / 209.f, v;
        if (tk.page == MOD)
            v = mod_wave(P(SHAPE), t * 2 - (int)(t * 2)) * (.3f + .007f * P(DEPTH));
        else if (tk.page == FXPAGE) {
            float q = t * 6;
            int n = (int)q;
            float amp = n ? P(ECHO) * .01f : 1;
            for (int j = 1; j < n; j++)
                amp *= .01f * P(FEED);
            v = amp * fm_sinf(q * FM_TWO_PI * 2) * (1 - (q - n));
        } else {
            int l = 9 + P(ATT) / 13, d = 12 + P(DEC) / 31, r = 10 + P(REL) / 24;
            float sus = .01f * P(SUS);
            float e = x < l         ? (float)x / l
                      : x < l + d   ? 1 - (1 - sus) * (x - l) / d
                      : x < 209 - r ? sus
                                    : sus * (209 - x) / r;
            v = 2 * e - 1;
        }
        int y = 113 - (int)(v * 35);
        if (!x)
            prev = y;
        int lo = prev < y ? prev : y, hi = prev < y ? y : prev;
        cv_rect(15 + x, lo, 1, hi - lo + 2, a);
        cv_pset(15 + x, lo - 1, blend_t(INK, a, 102));
        cv_pset(15 + x, hi + 2, blend_t(INK, a, 102));
        prev = y;
    }
}
static void vinyl_screen(void) {
    static const char *const labels[] = {"READY", "PLAY", "SCRATCH", "STOP", "SPIN", "REPEAT"};
    int at = deck_mark, mode = deck_state, rate = deck_rate;
    int empty = !ramclip[tk.deckPad].len;
    paint4(platter_404, 28, 57, 84, 84);
    float phase = at * (FM_TWO_PI / 1000.f);
    float dx = fm_sinf(phase), dy = -fm_cosf(phase);
    for (int i = 16; i <= 36; i++)
        cv_rect(69 + (int)(dx * i), 98 + (int)(dy * i), 3, 3, PAPER);
    mid_t(166, 64, &FONT_B, empty ? "EMPTY" : deck_cut ? "CUT" : labels[mode], PAPER);
    char speed[16];
    int v = rate < 0 ? -rate : rate;
    char *t = speed;
    if (rate < 0)
        *t++ = '-';
    t = num_t(t, v / 100);
    *t++ = '.';
    *t++ = '0' + v / 10 % 10;
    *t++ = '0' + v % 10;
    *t++ = 'x';
    *t = 0;
    mid_t(166, 84, &FONT_M, speed, PAPER);
    char line[20] = "Roll  ";
    cpy_t(line + 6, deck_divs[deck_div], 10);
    mid_t(166, 116, &FONT_XS, line, FAINT);
    if (tk.bouncing) {
        char dest[12] = "REC  ";
        cpy_t(dest + 5, padname[bounce_id], 3);
        mid_t(120, 144, &FONT_XS, dest, PAPER);
        cv_rect(65, 162, 110, 3, RULE);
        cv_rect(65, 162, 110 * bounce_n / bounce_max, 3, PAPER);
    } else {
        const char *name = empty ? "PRESETS  /  Pad" : ramclip[tk.deckPad].name;
        int w = text_w(&FONT_XS, name);
        fit_t(w > 136 ? 52 : 120 - w / 2, 144, 136, &FONT_XS, name, PAPER);
        cv_rect(65, 162, 110, 2, RULE);
        cv_rect(65 + at * 107 / 1000, 160, 3, 6, PAPER);
    }
}
static void project_screen(void) {
    char slot[3], meta[32];
    if (pr.confirm>=3) {
        int chain=pr.confirm==4,stems=pr.confirm==5;
        char line[24]="Pattern  ";
        if (chain) cpy_t(line,"Chain",sizeof line);
        else cpy_t(line+9,padname[bank12.selected],3);
        mid_t(120,61,&FONT_M,line,PAPER);
        unsigned bars=bars24(chain);
        char *end=num_t(meta,G(BPM));
        cpy_t(end," BPM    /    ",14);
        cpy_t(num_t(meta+len_t(meta),bars),bars==1?" bar":" bars",6);
        mid_t(120,91,&FONT_XS,meta,FAINT);
        mid_t(120,110,&FONT_XS,stems?"4 solo tracks   /   1 loop":chain?"One pass + 1.5 s tail":"One loop",PAPER);
        cv_rect(39,131,162,18,PAPER);
        mid_t(120,134,&FONT_XS,stems?"FX to export stems":chain?"SEQ to export":"PLAY to export",INK);
        mid_t(120,155,&FONT_T,"HOME to cancel",FAINT);
        return;
    }
    slot_name(slot);
    cv_rect(92, 59, 56, 28, PAPER);
    mid_t(120, 59 + (28 - FONT_L.h) / 2, &FONT_L, slot, INK);
    for (int i = 0; i < USB_SLOTS; i++) {
        int h = i+1 == pr.slot ? 15 : (pr.used & BIT_T(i)) ? 9 : 4;
        cv_rect((i < 16 ? 26 : 152) + (i % 16) * 4, 74 - h/2, 2, h, h == 4 ? RULE : PAPER);
    }
    if (pr.naming) {
        for (int i = 0; i < 12; i++) {
            char a[2] = {pr.edit[i], 0};
            int x = 32 + 16 * i;
            if (i == pr.cursor)
                cv_rect(x-8, 94, 16, 20, PAPER);
            mid_t(x, 96, &FONT_B, a, i == pr.cursor ? INK : PAPER);
            cv_rect(x-6, 116, 12, 1, RULE);
        }
        mid_t(120, 130, &FONT_XS, "SEL to accept name", FAINT);
        mid_t(120, 147, &FONT_XS, "Then SAVE", PAPER);
        return;
    }
    mid_t(120, 94, text_w(&FONT_B, pr.name) > 194 ? &FONT_XS : &FONT_B, pr.name, PAPER);
    const char *line = !pr.slot ? "Power-on memory" : !tk.connected ? "USB offline" :
                       pr.valid < 0 ? "Check file" : "Empty slot";
    if (pr.slot && pr.valid == 1) {
        char *p = num_t(meta, work_t.disk[pr.active].h.info.settings.g[BPM]);
        cpy_t(p, " BPM   /   ", 12);
        p = num_t(meta + len_t(meta), pr.pads);
        cpy_t(p, pr.pads == 1 ? " pad" : " pads", 6);
        line = meta;
    }
    mid_t(120, 116, &FONT_XS, line, FAINT);
    const char *hint = pr.confirm == 1 ? "SAVE to replace" : pr.confirm == 2 ? "SEL to discard edits" :
                       !pr.slot ? "K1 right for USB" : !G(PORT) ? "SEL to connect" :
                       !tk.connected ? "Insert FAT32 drive" : pr.previous ? "SEL load backup" :
                       pr.pair ? "OCT- previous" : "EDIT to name";
    if (pr.confirm)
        cv_rect(39, 134, 162, 18, PAPER);
    mid_t(120, 137, &FONT_XS, hint, pr.confirm ? INK : PAPER);
    mid_t(120, 155, &FONT_T, G(PORT) && tk.connected ? "PLAY / SEQ   FX Stems" : "HOME to exit", FAINT);
}
static void mfx_screen(void) {
    int id=current11();
    const char *name=id ? fxbook[id].name : "ALGO to pick";
    char label[24]="MFX 00";
    int n=number11(id);
    label[4]='0'+n/10; label[5]='0'+n%10;
    mid_t(120,58,&FONT_XS,tk.bus>1?"MASTER":tk.bus?rack_t.parallel?"PARALLEL":"SERIAL":label,FAINT);
    mid_t(120,76,text_w(&FONT_M,name)>198?&FONT_B:&FONT_M,name,PAPER);
    int target=route19();
    for (int i=0;i<4;i++) {
        int x=66+36*i,on=target&BIT_T(i);
        cv_rect(x-15,106,30,17,on?PAPER:RULE);
        mid_t(x,106,&FONT_B,tracks_t[i],on?INK:FAINT);
    }
    for (int i=0;i<16;i++) {
        int h=(!tk.bus && rack_t.motion==id && (rack_t.steps&BIT_T(i)))?9:3;
        if (tk.play && i==tk.step) h=13;
        cv_rect(41+i*10,140-h,8,h,h>3?PAPER:RULE);
    }
    const char *hint=tk.fxOff?"6   /   Bypass":!route19()?"8-11   /   Route":tk.fxAssign==1?(canMorph32()?"SEL Morph  OCT A/B":"1-5 FX   OCT A/B"):tk.fxAssign==2?"REC clears motion":
        tk.motionRec?"REC   /   MOTION":tk.bus>1?"EDIT   /   On-Off":
        tk.bus?"GLO   /   Route":tk.fxMute?"Mute Bus":rack_t.safe?"GLO Keys   Limit on":"GLO Keys   Limit off";
    if (tk.fxAssign==1) mid_t(120,162,&FONT_T,"ENV   Auto Punch",FAINT);
    else if (punch32.depth && !tk.fxOff) mid_t(120,162,&FONT_T,"PUNCH",PAPER);
    mid_t(120,147,&FONT_XS,hint,FAINT);
}
static void middle_t(int head) {
    if (tk.nav30.open) {menu_body30();return;}
    if (tk.k29.open) {map_screen29();return;}
    if (tk.sound28.open) {sound_screen28();return;}
    if (tk.ram28.open) {memory_screen28();return;}
    if (lab27.open) {lab_screen27();return;}
    if (pr.open) {
        project_screen();
        return;
    }
    int pg = tk.page;
    uint16_t a = accent_t();
    if (tk.dj)
        vinyl_screen();
    else if (pg==FXPAGE && (tk.bus || rack_t.id))
        mfx_screen();
    else if (pg == MAIN && IS_PADS)
        pad_screen();
    else if (pg == MAIN || pg == TRIM) {
        if (chop.parts && chop.zoom28) {zoom_screen28();return;}
        wave_t(head);
        if (chop.parts) {
            mid_t(120,157,&FONT_T,chop.edit?"GLO zero   ARP zoom   LFO Lab":lab27.fine?"K1 +1   SEQ All   LFO Lab":"LFO Lab   SEQ All   - Fine",FAINT);
            mid_t(120,54,&FONT_XS,chop_vacant(chop.dst)?(chop.edit?"ALGO fine    PLAY hear":"ENV edit    FX snap"):
                locked15(chop.dst)?"Protected":ramclip[chop.dst].len?"Pad in use":"Track full",PAPER);
        } else if (pg==TRIM) {
            mid_t(120,54,&FONT_XS,locked15(ID_T)?"OCT- Unlock    + Chop":"OCT- Lock    + Chop",PAPER);
        } else {
            mid_t(120,54,&FONT_XS,modes[CURRENT_MODE],FAINT);
            mid_t(120,156,&FONT_T,tk.nav30.full?"PRESET Pad   HOME Pads":"GLO   Menu    01 Piano   02 FX",FAINT);
        }
    } else if (pg == ADSR || pg == MOD || pg == FXPAGE) {
        graph_t();
        if (pg == FXPAGE)
            mid_t(120, 154, &FONT_XS, "GLO Keys    FX DJ", FAINT);
    } else if (pg == STEPS) {
        screen12();
    } else if (pg == FILES) {
        if (region.active) {
            cut_screen28();
        } else if (tk.loading) {
            mid_t(120, 87, &FONT_B, "Recording USB audio", PAPER);
            cv_rect(16, 119, 208, 4, RULE);
            cv_rect(16, 119, recorded * 208 / rec_room, 4, a);
            mid_t(120, 136, &FONT_XS, "REC  Save   /   HOME  Cancel", FAINT);
        } else if (!G(PORT)) {
            mid_t(120, 84, &FONT_B, "SEL   /   Connect drive", PAPER);
            mid_t(120, 114, &FONT_S, "REC   /   Sample USB audio", FAINT);
            mid_t(120, 140, &FONT_XS, "White key Pad   LFO RAM", a);
        } else if (!tk.connected) {
            mid_t(120, 88, &FONT_B, "Waiting for drive", PAPER);
            mid_t(120, 117, &FONT_S, "Powered OTG   /   FAT32", FAINT);
        } else {
            char folder[MAXPATH_T], caption[64], number[28];
            const char *path = tk.count ? row_t(tk.file) : br.base;
            int n = tk.count ? (int)(leaf_t(path) - path) : len_t(path);
            if (n > 1 && path[n - 1] == '/')
                n--;
            cpy_t(folder, path, n + 1);
            const char *tail = folder;
            int skip = len_t(folder) - 32;
            if (skip > 0) {
                tail += skip;
                while ((*tail & 192) == 128)
                    tail++;
            }
            display_name(caption, sizeof caption, br.folders && !br.base[1] ? "/  USB ROOT" : tail);

            char *d = num_t(number, tk.count ? br.offset + tk.file + 1 : 0);
            *d++ = '/';
            d = num_t(d, br.offset + tk.count);
            if (br.active) {
                *d++ = '+';
                *d = 0;
            }
            int free_width = 209 - text_w(&FONT_XS, number) - 36;
            fit_t(28, 57, free_width < 118 ? free_width : 118, &FONT_XS, caption, SKY);
            right_t(209, 57, &FONT_XS, number, FAINT);
            if (!tk.count) {
                mid_t(120, 97, &FONT_B, br.active ? "Scanning..." : "No WAV files", PAPER);
            }
            for (int j = -1; j <= 1; j++) {
                int file = tk.file + j;
                if (file < 0 || file >= tk.count)
                    continue;
                int y = 101 + 21 * j;
                if (!j)
                    cv_rect(14, y - 2, 212, 20, a);
                int dir = br.isdir[file];
                TXT(21, y + 1, XS, dir ? "DIR" : "WAV", j ? FAINT : INK);
                char name[320];
                display_name(name, sizeof name, leaf_t(row_t(file)));
                int w = text_w(&FONT_B, name);
                const char *label = name;
                if (w > 161 && !j) {
                    int len = len_t(name);
                    int off = (int)((plat_ms() - br.moved) / 230) % (len + 4) - 4;
                    if (off > 0) {
                        while (off > 0 && text_w(&FONT_B, name + off) < 158)
                            off--;
                        label += off;
                    }
                }
                fit_t(57, y, 161, &FONT_B, label, j ? FAINT : INK);
            }
            if (ear.playing && ear.limit)
                cv_rect(62, 165, (int)(116 * ear.read / ear.limit), 2, SKY);
            mid_t(120, 144, &FONT_XS,
                  seeking_t()                      ? "Scanning..."
                  : cue.failed                     ? "Preview unavailable"
                  : cue.opened && !ear.playing     ? "Buffering..."
                  : tk.count && !br.isdir[tk.file] ? (br.folders ? "Black 1-2 List   3 Cue   4 Cut" : "EDIT Cut   OCT+ Folders")
                  : br.folders ? (br.base[1] ? "HOME Up    OCT+ All WAV" : "SEL Open    OCT+ All WAV")
                               : "OCT+ Folders",
                  FAINT);
        }
    } else {
        static const char *const hint[] = {"",
                                           "",
                                           "",
                                           "",
                                           "",
                                           "ARP toggles playback",
                                           "",
                                           "USB + TRS in   /   USB out",
                                           "PC audio or powered drive",
                                           "Keys and display"};
        int k = tk.focus, i = fields[pg][k];
        char b[16];
        mid_t(120, 75, &FONT_S, globalpar[i].name, FAINT);
        mid_t(120, 94, &FONT_L, fieldtext_t(1, i, G(i), b), a);
        if (pg == PANEL) {
            char load[40] = "CPU ";
            char *end = num_t(load + 4, plat_cpu_pct());
            *end++ = '%';
            cpy_t(end, plat_cpu2_on() ? "   2C   XR " : "   1C   XR ", 16);
            num_t(load+len_t(load),clamp((int)plat_xruns(),0,99999));
            mid_t(120, 138, &FONT_XS, load, FAINT);
        } else if (pg==MIDISET) {
            mid_t(120,131,&FONT_XS,"ALGO   /   Remote",FAINT);
            mid_t(120,149,&FONT_B,modes32[remote32.mode],PAPER);
        } else
            mid_t(120, 138, &FONT_S, hint[pg], FAINT);
    }
}
static void render_t(void) {
#ifdef PLAT_HOST
    draws13++;
#endif
    int head = playhead;
    for (int y = 0; y < 240; y += 24) {
        cv_begin(240, 24, INK);
        cv_oy = -y;
        if (y == 0)
            top_t();
        if (y >= 24 && y < 54)
            title_t();
        if (y >= 48 && y <= 160)
            middle_t(head);
        if (y >= 192)
            dials_t();
        if (tk.notice && y >= 72 && y <= 120) {
            cv_rect(12, 94, 216, 36, PAPER);
            mid_t(120, 104, text_w(&FONT_B, tk.info) <= 208 ? &FONT_B : &FONT_XS, tk.info, INK);
        }
        if (y >= 24 && y < 192)
            paint4(rim_404, 0, 25, 240, 160);
        cv_blit(0, y);
        if (input13.r!=input13.w) play_strip13();
    }
}
void app_frame(void) {
    static int prev = -1;
    poll_t();
    drive_poll_t();
    if (pr.open)
        project_poll();
    else if (lab27.saving)
        write27();
    else if (lab27.open && lab27.refresh28 && (int32_t)(plat_ms()-lab27.due28)>=0)
        hear27(0);
    else
        cue_poll();
    uint32_t now = plat_ms();
    if (tk.intro && (int32_t)(tk.intro - now) > 0 && !tk.keys && !tk.btn && !tk.dirty && tk.page == MAIN &&
        !voices_on && !tk.notice)
        return;
    tk.intro = 0;
    if (tk.notice && (int32_t)(now - tk.notice) >= 0) {
        tk.notice = 0;
        tk.redraw = 1;
    }
    if (tk.tempoUntil && (int32_t)(now - tk.tempoUntil) >= 0) {
        tk.tempoUntil = 0;
        tk.redraw = 1;
    }
    static int prevDeck;
    if (tk.dj && (prevDeck != deck_state || (deck_state && now - tk.drawn >= 40))) {
        prevDeck = deck_state;
        tk.redraw = 1;
    }
    unsigned master20=plat_master();
    int pct=master20?clamp((master20*100+2048)/4096,1,100):0;
    if (tk.showpct != pct) {
        tk.showpct = pct;
        tk.redraw = 1;
    }
    if (tk.page == FILES && tk.connected && tk.count && now - tk.drawn >= (ear.playing ? 70u : 230u))
        tk.redraw = 1;
    static int labPlaying;
    if (lab27.open && (labPlaying!=ear.playing || (ear.playing && now-tk.drawn>=66))) {
        labPlaying=ear.playing;
        tk.redraw=1;
    }
    static unsigned last_mask, last_hold;
    if (tk.sound28.open && !tk.sound28.help && now-tk.drawn>=50) tk.redraw=1;
    // Do not request extra display transfers while the DSP is recovering.
    if (tk.page==MAIN && IS_PADS && !tk.groupPad && !tk.perf25 && !tk.sound28.open &&
        !tk.ram28.open && !pressure_t && playhead!=prev && now-tk.drawn>=82)
        tk.redraw=1;
    if ((tk.page == PANEL || (tk.nav30.open==INFO31 && tk.nav30.tip)) && now - tk.drawn >= 400)
        tk.redraw = 1;
    if (last_hold != hold_mask)
        tk.redraw = 1;
    if ((((tk.page == TRIM || (tk.page == MAIN && !IS_PADS)) && playhead != prev) ||
         (tk.page == MAIN && IS_PADS && pad_mask != last_mask) || tk.loading || tk.bouncing) &&
        now - tk.drawn >= 64)
        tk.redraw = 1;
    if (tk.redraw && now - tk.drawn >= 32) {
        last_hold = hold_mask;
        last_mask = pad_mask;
        prev = playhead;
        tk.redraw = 0;
        tk.drawn = now;
        render_t();
    }
}

static void activity_t(const char *text) {
    cv_begin(222, 24, PAPER);
    mid_t(111, 4, &FONT_B, text, INK);
    cv_blit(9, 100);
    lcd_sync();
}
