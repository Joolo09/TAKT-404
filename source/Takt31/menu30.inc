/* SPDX-License-Identifier: MPL-2.0 */
enum { LAUNCH30=1, GUIDE30, CONFIG30, SYSTEM31, INFO31, RESET33 };
#include "prefs31.inc"
static const char *const entries30[]={
    "Piano Roll","FX Keys","Steps","Parts","Samples",
    "Sound","RAM","MIDI","Guide","Controls","System","Info","USB","Panel","Reset"
};
enum { MENU_COUNT=sizeof entries30/sizeof entries30[0] };
static void open_menu34(void) {
    page_t(MIDISET);
    tk.nav30.open=LAUNCH30;
    tk.nav30.pick=tk.nav30.tip=0;
}
static const int delays30[]={380,250,600,900};
static void launch30(int i) {
    tk.redraw=1;
    tk.notice=0;
    if (i==14) {
        tk.nav30.open=RESET33;
        tk.nav30.tip=0;
        return;
    }
    if (i>=8 && i<=11) {
        tk.nav30.open=GUIDE30+i-8;
        tk.nav30.pick=0;
        tk.nav30.tip=0;
        return;
    }
    if (tk.keys || tk.roll) {app_say("Release keys","");return;}
    if ((i==0 || i==3) && (sq.chain || sq.queued>=0 || sq.current!=bank12.selected)) {
        app_say("Stop chain first","");return;
    }
    if (i==0 || i==3) {
        if (tk.arp) {
            tk.arp=tk.offarp=tk.arpindex=0;
            event_t(ARPSRC,-1,0);
        }
        page_t(STEPS);
        if (!i) enter_piano29(-1);
        else enter_part28();
    } else if (i==1) {page_t(FXPAGE);open29();}
    else if (i==2) page_t(STEPS);
    else if (i==4) page_t(FILES);
    else if (i==5) {page_t(MAIN);open_sound28();}
    else if (i==6) {page_t(FILES);open_memory28();}
    else page_t(i==12?USBSET:i==13?PANEL:MIDISET);
}
static void option30(int i,int d) {
    if (tk.nav30.open==SYSTEM31) {
        if (i==0) {
            tk.nav30.dim=(tk.nav30.dim+4-d%4)%4;
            plat_backlight(16-4*tk.nav30.dim);
        }
        if (i==1) tk.nav30.start^=1;
        if (i==2) tk.nav30.fast^=1;
        if (i==3) tk.nav30.hold^=1;
        return;
    }
    if (i==0) tk.nav30.seq^=1;
    if (i==1) tk.nav30.fx^=1;
    if (i==2) tk.nav30.delay=(tk.nav30.delay+4+d%4)%4;
    if (i==3) tk.nav30.full^=1;
}
static void menu_key30(int k) {
    int w=white29(k),b=black29(k);
    tk.pads|=BIT_T(k);
    tk.redraw=1;
    tk.notice=0;
    if (tk.nav30.open==RESET33) {open_menu34();return;}
    if (tk.nav30.open==LAUNCH30) {
        if (w>=0 && w<MENU_COUNT) launch30(w);
        else if (b>=0 && b<3) launch30(8+(b==1)-(b==2));
        else app_say("White keys 1-15","");
    } else if (b>=0) tk.nav30.open=LAUNCH30;
    else if (tk.nav30.open==GUIDE30 && w<6) tk.nav30.tip=w;
    else if (tk.nav30.open==INFO31 && w<2) tk.nav30.tip=w;
    else if ((tk.nav30.open==CONFIG30 || tk.nav30.open==SYSTEM31) && w>=0 && w<4) {
        tk.nav30.pick=w;
        option30(w,1);
    }
}
static int menu_turn30(int role,int d) {
    if (tk.nav30.open==RESET33) {if (role==EN_SELECT) tk.nav30.tip^=d&1;return 1;}
    if (tk.nav30.open==GUIDE30) tk.nav30.tip=(tk.nav30.tip+6+d%6)%6;
    else if (tk.nav30.open==INFO31) tk.nav30.tip^=(d&1);
    else if ((tk.nav30.open==SYSTEM31 || tk.nav30.open==CONFIG30) && role>=EN_K1 && role<=EN_K4)
        option30(role-EN_K1,d>0?1:-1);
    else {
        int n=tk.nav30.open==LAUNCH30?MENU_COUNT:4;
        tk.nav30.pick=(tk.nav30.pick+n+d%n)%n;
    }
    return 1;
}
static int menu_button30(int b) {
    if (tk.nav30.open==RESET33) {
        int action=tk.nav30.tip?RESET_PREFS:RESET_DEVICE;
        open_menu34();
        if (b==B_SAVE) save31(action);
        return 1;
    }
    int settings=tk.nav30.open==CONFIG30 || tk.nav30.open==SYSTEM31;
    if (settings && b==B_SAVE) {save31(SAVE_PREFS);return 1;}
    if (b==B_SEL) {
        if (tk.nav30.open==LAUNCH30) launch30(tk.nav30.pick);
        else if (settings) option30(tk.nav30.pick,1);
        else menu_turn30(EN_SELECT,1);
        return 1;
    }
    if (b==B_GLO || b==B_HOME) {
        if (tk.nav30.open==LAUNCH30) page_t(MAIN);
        else open_menu34();
        return 1;
    }
    if (b==B_OCTDN || b==B_OCTUP) return menu_turn30(EN_SELECT,b==B_OCTUP?1:-1);
    tk.nav30.open=0;
    return 0;
}
