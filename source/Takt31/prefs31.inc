/* SPDX-License-Identifier: MPL-2.0
 * Last unused store pair below PLAT_DATA_HI. No panel or session bytes shared.
 * Zero payload is the legacy configuration. Save only by explicit request.
 */
#define PREF_TAG31 0x5431A400u
static uint32_t prefs31(void) {
    return PREF_TAG31 | tk.nav30.seq | tk.nav30.fx<<1 | tk.nav30.delay<<2 |
        tk.nav30.full<<4 | tk.nav30.dim<<5 | tk.nav30.start<<7 |
        tk.nav30.fast<<8 | tk.nav30.hold<<9;
}
static void restore31(void) {
    uint32_t v=0;
    if (plat_store_load(OBJ_PREFS31,&v,sizeof v)==sizeof v && (v&~1023u)==PREF_TAG31) {
        tk.nav30.seq=v&1;
        tk.nav30.fx=v>>1&1;
        tk.nav30.delay=v>>2&3;
        tk.nav30.full=v>>4&1;
        tk.nav30.dim=v>>5&3;
        tk.nav30.start=v>>7&1;
        tk.nav30.fast=v>>8&1;
        tk.k29.hold=tk.nav30.hold=v>>9&1;
    }
    plat_backlight(16-4*tk.nav30.dim);
    tk.nav30.saved=prefs31();
}
// Only commit the default preferences record. Apply it to the panel after
// verification so failed writes leave even unsaved edits intact.
static void save31(int reset) {
    uint32_t v=reset?PREF_TAG31:prefs31(),test=0;
    if (tk.play || tk.rec || tk.arp || tk.keys || voices_on || busy_t) {
        app_say("Stop / release keys","");return;
    }
    if (v!=tk.nav30.saved) {
        busy_t=1;
        int ok=!plat_store_save(OBJ_PREFS31,&v,sizeof v) &&
            plat_store_load(OBJ_PREFS31,&test,sizeof test)==sizeof test && test==v;
        busy_t=0;
        if (!ok) {app_say("Save failed","");return;}
        tk.nav30.saved=v;
    } else if (!reset) {app_say("No changes","");return;}
    if (reset) {
        tk.nav30=(__typeof__(tk.nav30)){.open=SYSTEM31,.saved=v};
        tk.k29.hold=0;
        plat_backlight(16);
    }
    app_say(reset?"Settings reset":"Settings saved","");
}
