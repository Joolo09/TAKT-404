/* SPDX-License-Identifier: MPL-2.0 */
static int deck_valid(int id) {
    int n = ramclip[id].len;
    if (n * song.end[id] / 100 - n * song.start[id] / 100 >= 16)
        return 1;
    app_say(n ? "Trim too short" : "Empty pad", padname[id]);
    return 0;
}
static void deck_send(int cmd, int arg) {
    queue_pad(DJSRC, cmd, arg, tk.deckPad);
}
static void deck_turn(int role, int d) {
    if (role == EN_PRESET) {
        tk.deckPad = (tk.deckPad + PADS + d % PADS) % PADS;
        deck_send(DJ_CUE, 0);
    } else if (role == EN_ALGO)
        deck_div = clamp(deck_div + d, 0, 4);
    else if (role == EN_SELECT) {
        if (deck_valid(tk.deckPad))
            deck_send(DJ_JOG, d);
    } else {
        int i = role - EN_K1;
        tk.focus = i;
        deck_ctl[i] = clamp(deck_ctl[i] + d * (i == 1 ? 50 : i == 3 ? 2 : 1),
                            deck_fields[i].lo, deck_fields[i].hi);
    }
}
static void deck_key(int k, int down) {
    const uint8_t black[11] = PLAT_BLACK_KEYS;
    tk.redraw = 1;
    if (k == black[3]) {
        deck_cut = down;
        return;
    }
    if (!down) {
        if (k == black[2])
            deck_send(DJ_RELEASE, 0);
        return;
    }
    tk.notice = 0;
    for (int id = 0; id < PADS; id++)
        if (whites[id] == k) {
            if (deck_valid(id)) {
                tk.deckPad = id;
                deck_send(DJ_PLAY, 0);
            }
            return;
        }
    if (k == black[4])
        deck_send(DJ_CUE, 0);
    else if (deck_valid(tk.deckPad)) {
        if (k == black[0])
            deck_send(DJ_BRAKE, 0);
        if (k == black[1])
            deck_send(DJ_SPIN, 0);
        if (k == black[2])
            deck_send(DJ_REPEAT, 0);
    }
}
static void deck_record(void) {
    // Find the longest available empty destination. Never overwrite a pad.
    int best = -1, max = 255;
    for (int i = 0; i < PADS; i++) {
        if (ramclip[i].len || i == tk.deckPad)
            continue;
        int n = room_t(i);
        if (n > max) {
            best = i;
            max = n;
        }
    }
    if (best < 0)
        app_say("No free pad", "");
    else
        start_bounce_to(best);
}
static void deck_button(int b) {
    if (b == B_REC) {
        if (tk.bouncing)
            finish_bounce();
        else
            deck_record();
    } else if (b == B_HOME || b == B_FX) {
        if (tk.bouncing)
            finish_bounce();
        deck_send(DJ_CUE, 0);
        tk.dj = deck_cut = 0;
        page_t(MAIN);
    } else if (b == B_PLAY) {
        transport12(!tk.play,0,0);
    } else
        app_say("FX or HOME to exit", "");
}
