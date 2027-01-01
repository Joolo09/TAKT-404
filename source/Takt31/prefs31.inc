/* SPDX-License-Identifier: MPL-2.0
 * One verified record switches both boot policy and panel preferences.
 * The legacy tag still means "restore Startup". Never erase calibration.
 */
#define PREF_TAG31 0x5431A400u
#define EMPTY34 0x800u
static uint32_t prefs31(void) {
    return PREF_TAG31 | (clean34?EMPTY34:0) | tk.nav30.seq | tk.nav30.fx<<1 | tk.nav30.delay<<2 |
        tk.nav30.full<<4 | tk.nav30.dim<<5 | tk.nav30.start<<7 |
        tk.nav30.fast<<8 | tk.nav30.hold<<9;
}
static void read_boot34(void) {
    uint32_t v=0;
    if (plat_store_load(OBJ_PREFS31,&v,sizeof v)!=sizeof v || (v&~(1023u|EMPTY34))!=PREF_TAG31)
        v=PREF_TAG31;
    clean34=!!(v&EMPTY34);
    tk.nav30.saved=v;
}
static void restore31(void) {
    uint32_t v=tk.nav30.saved;
    tk.nav30.seq=v&1;
    tk.nav30.fx=v>>1&1;
    tk.nav30.delay=v>>2&3;
    tk.nav30.full=v>>4&1;
    tk.nav30.dim=v>>5&3;
    tk.nav30.start=v>>7&1;
    tk.nav30.fast=v>>8&1;
    tk.k29.hold=tk.nav30.hold=v>>9&1;
    plat_backlight(16-4*tk.nav30.dim);
}
// Caller holds busy_t. Never re-enable stale audio on a failed Startup save.
static int commit34(uint32_t v) {
    uint32_t test=0;
    if (v==tk.nav30.saved) return 1;
    if (plat_store_save(OBJ_PREFS31,&v,sizeof v) ||
        plat_store_load(OBJ_PREFS31,&test,sizeof test)!=sizeof test || test!=v) return 0;
    tk.nav30.saved=v;
    clean34=!!(v&EMPTY34);
    return 1;
}
static int enable_startup34(void) {
    return commit34(tk.nav30.saved & ~EMPTY34);
}
static void defaults34(void) {
    remote32=(__typeof__(remote32)){0};
    punch32.depth=morph32.valid=0;
    pr = (__typeof__(pr)){0};
    deck_div = 2;
    deck_cut = 0;
    for (int i = 0; i < 4; i++)
        deck_ctl[i] = deck_fields[i].def;
    region=(__typeof__(region)){0};
    cached24=cue.full28=offline24=0;
    cue_level = tail_cue = 0;
    cue.opened = cue.armed = cue.failed = ear.loop28 = ear.playing = reset_seq = 0;
    lab27=(__typeof__(lab27)){0};
    chop=(__typeof__(chop)){0};
}
enum { SAVE_PREFS, RESET_PREFS, RESET_DEVICE };
static void save31(int action) {
    if (tk.play || tk.rec || tk.arp || tk.keys || tk.roll || voices_on || busy_t || tk.bouncing || sq.pre) {
        app_say("Stop / release keys","");return;
    }
    uint32_t v=action==SAVE_PREFS?prefs31():PREF_TAG31 | (clean34 || action==RESET_DEVICE?EMPTY34:0);
    if (action==SAVE_PREFS && v==tk.nav30.saved) {app_say("No changes","");return;}
    busy_t=1;
    if (!commit34(v)) {busy_t=0;app_say("Save failed","");return;}
    if (action==RESET_DEVICE) {
        silence_t();
        factory_session();
        restore_t(0);
        restore_t(1);
        reset12();
        defaults34();
        roll_mask=roll_phase=0;
        port_t();
        tk=(__typeof__(tk)){.btn=tk.btn,.page=MAIN,.nav30={.saved=v}};
        plat_usb_audio_full(G(FULL));
        plat_usb_play_gain(G(MON)*1350u/100u);
        flush_t=1;
        peaks_t();
    }
    if (action!=SAVE_PREFS) restore31();
    busy_t=0;
    app_say(action==RESET_DEVICE?"Empty startup":action==RESET_PREFS?"Settings reset":"Settings saved","");
}
