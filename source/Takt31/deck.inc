/* SPDX-License-Identifier: MPL-2.0
 * One extra transport over an immutable pad. Main sends discrete events through
 * the existing note FIFO. Only the audio task advances the platter. */
enum { DJ_IDLE, DJ_PLAY, DJ_JOG, DJ_BRAKE, DJ_SPIN, DJ_REPEAT, DJ_RELEASE, DJ_CUE };
static const Field deck_fields[4] = {
    {"Touch", 1, 10, 5}, {"Stop ms", 100, 2000, 650}, {"Pitch", -12, 12, 0}, {"Level", 0, 100, 85}};
static const char *const deck_divs[] = {"1/4","1/8","1/16","1/32","1/64"};
static volatile int deck_ctl[4], deck_div, deck_cut;
static volatile int deck_state, deck_rate, deck_mark;
static struct {
    int id, mode;
    unsigned brake, repeat;
    float pos, error, anchor, speed, target, ramp, level, last;
} djv;
static float deck_samples[APP_BLOCK] PLAT_POOL;
static void deck_reset(void) {
    djv = (__typeof__(djv)){0};
    deck_mark = deck_state = deck_rate = 0;
}
static void deck_jump(void) {
    declick[LANE(djv.id)] += djv.last;
    djv.last = djv.level = 0.f;
}
static void deck_event(int cmd, int id, int arg) {
    if (cmd == DJ_CUE || cmd == DJ_PLAY || id != djv.id) {
        deck_jump();
        deck_reset();
        djv.id = id;
    }
    if (cmd == DJ_CUE || !ramclip[id].len)
        return;
    if (cmd == DJ_RELEASE) {
        if (djv.mode != DJ_REPEAT)
            return;
        cmd = DJ_PLAY;
    }
    if (cmd == DJ_JOG) {
        // Detents transfer momentum. Reverse motion immediately cancels
        // old momentum, then the motor smooths the direction change.
        float impulse = arg * (.14f * deck_ctl[0]);
        float old = djv.mode == DJ_JOG && impulse * djv.target > 0 ? djv.target : 0;
        djv.target = 3.5f * bound_t((old + impulse) * (1.f / 3.5f));
    } else if (cmd == DJ_BRAKE || cmd == DJ_SPIN) {
        djv.brake = (441u * deck_ctl[1]) / 10u;
        djv.target = cmd == DJ_SPIN ? -2.8f : fm_fabsf(djv.speed) > .12f ? djv.speed : 1.f;
        djv.ramp = djv.target / djv.brake;
    } else {
        djv.target = 1.f;
        if (cmd == DJ_REPEAT) {
            djv.anchor = djv.pos;
            djv.repeat = 0;
        }
    }
    djv.mode = cmd;
}
// The kernel narrows as speed rises. Never reach across a trim boundary
// into the next sample in the lane, including on a reverse wrap.
static inline float platter_sample(const int16_t *src, int len, float pos, float speed) {
    int k = (int)pos;
    int bank = (speed > 1.f) + (speed > 1.25f) + (speed > 1.6f) + (speed > 2.f) +
               (speed > 2.7f) + (speed > 3.8f) + (speed > 5.5f);
    const int16_t *h = fir_deck[bank][(int)((pos - k) * 32.f + .5f)];
    int sum = 0;
    if (k >= 7 && k + 8 < len) {
        const int16_t *q = src + k - 7;
        for (int j = 0; j < 16; j++)
            sum += q[j] * h[j];
    } else {
        for (int j = 0; j < 16; j++)
            sum += src[clamp(k + j - 7, 0, len - 1)] * h[j];
    }
    return sum * (1.f / 16384.f);
}
static int deck_block(unsigned n) {
    if (!djv.mode) {
        deck_state = deck_rate = 0;
        return -1;
    }
    int id = djv.id;
    const Clip *c = ramclip + id;
    int lo = c->len * song.start[id] / 100;
    int len = c->len * song.end[id] / 100 - lo;
    if (len < 16 || djv.pos < 0 || djv.pos >= len) {
        deck_jump();
        deck_reset();
        return -1;
    }
    const int16_t *src = c->data + lo;
    float step = c->hz * (1.f / 44100.f);
    float pitch = fm_exp2f(deck_ctl[2] / 12.f);
    float volume = deck_cut ? 0.f : deck_ctl[3] * .01f * (mix15.level[id]*(1.f/85.f));
    unsigned tick = G(BPM) << deck_div;
    for (unsigned j = 0; j < n; j++) {
        if (djv.mode == DJ_REPEAT) {
            // Fixed output-time interval, independent of source rate or pitch.
            if (djv.repeat >= 60u * 44100u) {
                djv.repeat -= 60u * 44100u;
                djv.pos = djv.anchor;
                djv.error = 0;
                djv.level = 0;
            }
            djv.repeat += tick;
        }
        if (djv.mode == DJ_JOG) {
            djv.target *= .9995f;
            if (fm_fabsf(djv.target) < .008f)
                djv.target = 0;
        }
        float goal = djv.target;
        if (djv.mode == DJ_PLAY || djv.mode == DJ_REPEAT)
            goal = pitch;
        if (djv.mode == DJ_SPIN || djv.mode == DJ_BRAKE) {
            if (djv.brake) {
                djv.target -= djv.ramp;
                if (!--djv.brake)
                    djv.target = 0;
            }
        }
        if (fm_fabsf(goal - djv.speed) < .00001f)
            djv.speed = goal;
        else
            djv.speed += .015f * (goal - djv.speed);
        float rate = djv.speed * step, absrate = fm_fabsf(rate);
        float gain = volume;
        if (fm_fabsf(djv.speed) < .16f)
            gain *= fm_fabsf(djv.speed) * 6.25f;
        djv.level += .022f * (gain - djv.level);
        if (!goal && fm_fabsf(djv.speed) < .0005f && djv.level < .001f) {
            djv.mode = DJ_IDLE;
            djv.level = djv.last = djv.speed = 0;
            for (; j < n; j++)
                deck_samples[j] = 0;
            break;
        }
        float a = platter_sample(src, len, djv.pos, absrate);
        float edge = djv.pos < len - djv.pos ? djv.pos : len - djv.pos;
        float fade = 32.f * absrate;
        if (fade > len * .125f)
            fade = len * .125f;
        if (edge < fade)
            a *= edge / fade;
        if (djv.mode == DJ_REPEAT) {
            int remain = (int)(60u * 44100u) - (int)djv.repeat;
            if (remain < (int)tick * 44)
                a *= remain > 0 ? remain / (44.f * tick) : 0;
        }
        deck_samples[j] = djv.last = a * djv.level;
        float d = rate - djv.error;
        float next = djv.pos + d;
        djv.error = (next - djv.pos) - d;
        if (next < 0)
            next += len;
        if (next >= len)
            next -= len;
        djv.pos = next;
    }
    deck_mark = clamp((int)(djv.pos * (1000.f / len)), 0, 999);
    deck_rate = (int)(djv.speed * 100.f + (djv.speed < 0 ? -.5f : .5f));
    deck_state = djv.mode;
    return LANE(id);
}
