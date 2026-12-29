/* SPDX-License-Identifier: MPL-2.0
 * One writer (1 kHz scan tick), one reader (panel). Keep edges while the
 * main loop is transferring LCD strips or servicing a USB directory.
 * Only the panel thread enters UI, MIDI and filesystem code. */
#define EDGE_COUNT 128u
typedef struct { uint8_t key, vel; } Edge13;
static struct {
    volatile Edge13 events[EDGE_COUNT];
    volatile unsigned w,r,over,enabled;
    unsigned analog,raw,waiting,backup,sensed,buttons,top;
    uint8_t age[NKEYS];
} input13;
#ifdef PLAT_HOST
static unsigned downs13,ups13,stalled13,overruns13,draws13,lightUpdates13;
#endif
static void edge13(int key,int v) {
    unsigned w=input13.w;
    if (w-input13.r>=EDGE_COUNT || input13.over) {
        input13.over=1;
        return;
    }
    // Never replay new commands entered while committing a project.
    if (v && busy_t && !capture) return;
    if (v && lab27.saving && key!=NKEYS+B_HOME) return;
    input13.events[w&(EDGE_COUNT-1)].key=key;
    input13.events[w&(EDGE_COUNT-1)].vel=v;
    input13.w=w+1;
}
void app_tick(void) {
    if (!input13.enabled) return;
    unsigned btn=plat_buttons(), raw=plat_keys();
    if (offline24 && (btn&BIT_T(B_HOME))) offline24=2; // Latch quick cancel even during USB writes.
    unsigned changed=btn^input13.buttons;
    if (changed) {
        for (int j=0;j<NB;j++)
            if (changed&BIT_T(j)) edge13(NKEYS+j,(btn>>j)&1);
        input13.buttons=btn;
    }
    unsigned top=raw&~input13.analog;
    changed=top^input13.top;
    if (changed) {
        for (int k=0;k<NKEYS;k++)
            if (changed&BIT_T(k)) edge13(k,(top&BIT_T(k))?128:0);
        input13.top=top;
    }
    raw&=input13.analog;
    unsigned rise=raw&~input13.raw;
    input13.waiting|=rise&~input13.sensed;
    touch_ev_t e;
    while (touch_take(&e)) {
        unsigned mask=BIT_T(e.key);
        if (e.type==TOUCH_PRESS) {
            input13.waiting&=~mask;
            input13.sensed|=mask;
            if (!(input13.backup&mask)) edge13(e.key,e.vel);
        } else if (input13.sensed&mask) {
            input13.sensed&=~mask;
            if (!(input13.backup&mask)) edge13(e.key,0);
        }
    }
    // A validated digital contact can be shorter than the velocity window.
    // Wait for the sensed strike first. Once handed to the digital path,
    // a late velocity event cannot trigger the same key a second time.
    // If contact debounce completed before the sensor's second lift
    // sample, this is a valid release too. Ignore a late duplicate OFF.
    unsigned lifted=input13.raw&~raw&input13.sensed;
    input13.sensed&=~lifted;
    unsigned work=input13.waiting|(input13.backup&~raw)|lifted;
    if (work) for (int k=0;k<NKEYS;k++) {
        unsigned bit=BIT_T(k);
        if (!(work&bit)) continue;
        if (rise&bit) input13.age[k]=0;
        if ((input13.waiting&bit) && (!(raw&bit) || ++input13.age[k]>=12)) {
            input13.waiting&=~bit;
            input13.backup|=bit;
            edge13(k,100);
        }
        if (!(raw&bit) && ((input13.backup|lifted)&bit)) {
            input13.backup&=~bit;
            edge13(k,0);
        }
    }
    input13.raw=raw;
}
static void start_input13(void) {
    unsigned irq=plat_lock();
    input13.enabled=0;
    plat_unlock(irq);
    touch_on(1);
    // fm1-base unity build: one driven sample between touch and strike.
    // Keep the original two-sample release debounce.
    irq=plat_lock();
    sn_cfg.wait=1;
    input13=(__typeof__(input13)){.analog=plat_analog_mask()};
    input13.enabled=1;
    plat_unlock(irq);
#ifdef PLAT_HOST
    starves14=downs13=ups13=stalled13=overruns13=audible13=queueFull13=draws13=lightUpdates13=0;
#endif
}
