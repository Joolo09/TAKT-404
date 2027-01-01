/* SPDX-License-Identifier: MPL-2.0
 * Two independent generations per USB slot. No path to the original WAV
 * is needed. The payload is the exact mono PCM held by the pad bank.
 * work_t belongs to this module only while the cue engine is stopped. */
enum { D_MISSING, D_READY, D_SHORT, D_FOREIGN, D_ERROR };
enum { P_IDLE, P_LOCAL, P_WRITTEN, P_OPENED, P_OLDER, P_USB_ONLY, P_ERROR, P_REVERT };
static const char alphabet_t[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.";
static void slot_name(char *s) {
    s[0] = '0' + pr.slot / 10;
    s[1] = '0' + pr.slot % 10;
    s[2] = 0;
}
static void project_path(char *s, int copy) {
    cpy_t(s, "/TAKT404/P", 11);
    slot_name(s + 10);
    cpy_t(s + 12, copy ? "B.TKT" : "A.TKT", 6);
}
static uint32_t header_sum(DiskHead *h) {
    return cp_crc(0, h->raw + 4, sizeof(*h) - 4);
}
static int check_head(DiskHead *h) {
    DiskInfo *a = &h->h.info;
    if (a->tag != USB_TAG || a->version != 1 || a->slot != (unsigned)pr.slot || a->name[12] ||
        h->h.crc != header_sum(h) || a->settings.magic != MAGIC_PAD || !valid_project(&a->settings))
        return 0;
    if (a->bank.tag && !bank_ok(&a->bank,&a->settings)) return 0;
    if (a->mix.tag && !mix_valid(&a->mix)) return 0;
    if (a->fx.tag && !rack_ok(&a->fx))
        return 0;
    unsigned n = 0, used[2] = {0};
    for (int i = 0; i < PADS; i++) {
        PadEntry *p = a->pads + i;
        if (p->name[47] || a->settings.group[i] > GROUPS_T || p->len > PAIR28 ||
            (p->len && (p->len < 256 || p->rate < 1000 || p->rate > 96000)) ||
            (used[i&1] += p->len) > PAIR28)
            return 0;
        n += 2 * p->len;
    }
    return n == a->bytes;
}
static int project_head(int copy) {
    char path[20];
    project_path(path, copy);
    FIL f;
    FRESULT r = f_open(&f, path, FA_READ);
    if (r == FR_NO_FILE || r == FR_NO_PATH)
        return D_MISSING;
    if (r != FR_OK)
        return D_ERROR;
    DiskHead *h = work_t.disk + copy;
    int status = D_FOREIGN;
    if (f_size(&f) >= sizeof *h) {
        if (!read_t(&f, h->raw, sizeof *h))
            status = D_ERROR;
        else if (check_head(h))
            status = f_size(&f) == sizeof *h + h->h.info.bytes ? D_READY : D_SHORT;
    }
    return f_close(&f) == FR_OK ? status : D_ERROR;
}
static int project_probe(int status[2]) {
    int selected = -1;
    for (int i = 0; i < 2; i++) {
        status[i] = project_head(i);
        if (status[i] == D_READY &&
            (selected < 0 || (int32_t)(work_t.disk[i].h.info.sequence - work_t.disk[selected].h.info.sequence) > 0))
            selected = i;
    }
    return selected;
}
// First pass verifies every byte before any writes to the live bank.
// Check identity again when reopening the file for the second pass.
static int project_stream(int copy, int apply) {
    char path[20];
    project_path(path, copy);
    FIL f;
    if (f_open(&f, path, FA_READ) != FR_OK)
        return -1;
    DiskHead *h = work_t.disk + copy;
    DiskInfo *a = &h->h.info;
    int result = -1;
    uint32_t crc = 0;
    unsigned used[4] = {0};
    if (f_size(&f) != sizeof *h + a->bytes || !read_t(&f, raw_t, sizeof *h) ||
        le32_t(raw_t) != h->h.crc || cp_crc(0, raw_t + 4, sizeof *h - 4) != h->h.crc)
        goto done;
    if (apply) {
        // check_head already bounded the complete pair, including all
        // eight clips. Never change live pointers during a verification.
        unsigned need[LANES]={0};
        for (int j=0;j<PADS;j++) need[LANE(j)]+=a->pads[j].len;
        for (int pair=0;pair<2;pair++)
            split28[pair]=divider28(need[pair],need[pair+2],share28(&a->fx,pair));
    }
    for (int i = 0; i < PADS; i++) {
        PadEntry *p = a->pads + i;
        int16_t *dst = apply ? lane28(LANE(i)) + used[LANE(i)] : 0;
        for (unsigned off = 0; off < p->len * 2;) {
            unsigned n = p->len * 2 - off;
            if (n > sizeof raw_t)
                n = sizeof raw_t;
            if (!read_t(&f, raw_t, n))
                goto done;
            crc = cp_crc(crc, raw_t, n);
            if (apply)
                __builtin_memcpy((uint8_t *)dst + off, raw_t, n);
            off += n;
        }
        if (apply) {
            Clip *c = ramclip + i;
            c->hz = p->rate;
            c->len = p->len;
            c->data = p->len ? dst : 0;
            cpy_t(c->name, p->name, sizeof c->name);
        }
        used[LANE(i)] += p->len;
    }
    result = crc == a->pcm_crc;
done:
    return f_close(&f) == FR_OK ? result : -1;
}
static void make_header(DiskHead *h, uint32_t seq) {
    __builtin_memset(h, 0, sizeof *h);
    DiskInfo *a = &h->h.info;
    a->tag = USB_TAG;
    a->version = 1;
    a->slot = pr.slot;
    a->sequence = seq;
    a->settings = song;
    a->fx = rack_t;
    a->bank = bank12;
    a->mix = mix15;
    cpy_t(a->name, pr.name, sizeof a->name);
    for (int i = 0; i < PADS; i++) {
        Clip *c = ramclip + i;
        if (!c->len)
            continue;
        PadEntry *p = a->pads + i;
        p->len = c->len;
        p->rate = c->hz;
        cpy_t(p->name, c->name, sizeof p->name);
        a->bytes += 2 * c->len;
        a->pcm_crc = cp_crc(a->pcm_crc, (const uint8_t *)c->data, 2 * c->len);
    }
    h->h.crc = header_sum(h);
}
static int write_block(FIL *f, const void *buf, unsigned n) {
    UINT written = 0;
    return f_write(f, buf, n, &written) == FR_OK && written == n;
}
#include "export24.inc"
static int project_write(int current, const int status[2]) {
    int next = 0;
    unsigned seq = 1;
    if (current >= 0) {
        int ok = project_stream(current, 0);
        if (ok < 0)
            return 0;
        next = ok ? 1 - current : current;
        seq = work_t.disk[current].h.info.sequence + 1;
    } else if (status[0] == D_FOREIGN)
        next = 1;
    if (status[next] == D_FOREIGN || status[0] == D_ERROR || status[1] == D_ERROR)
        return 0;
    DiskHead *h = work_t.disk + 2;
    make_header(h, seq);
    if (!check_head(h))
        return 0;
    FRESULT r = f_mkdir("/TAKT404");
    if (r != FR_OK && r != FR_EXIST)
        return 0;
    char path[20];
    project_path(path, next);
    FIL f;
    if (f_open(&f, path, FA_WRITE | (status[next] == D_MISSING ? FA_CREATE_NEW : FA_OPEN_EXISTING)) != FR_OK)
        return 0;
    int ok = write_block(&f, h->raw, sizeof *h) && f_sync(&f) == FR_OK;
    for (int i = 0; ok && i < PADS; i++) {
        Clip *c = ramclip + i;
        unsigned bytes = 2 * c->len;
        for (unsigned off = 0; ok && off < bytes;) {
            unsigned n = bytes - off;
            if (n > sizeof raw_t)
                n = sizeof raw_t;
            __builtin_memcpy(raw_t, (const uint8_t *)c->data + off, n);
            ok = write_block(&f, raw_t, n);
            off += n;
        }
    }
    if (ok && f_tell(&f) < f_size(&f))
        ok = f_truncate(&f) == FR_OK;
    ok = ok && f_sync(&f) == FR_OK;
    if (f_close(&f) != FR_OK || !ok)
        return 0;
    activity_t("Checking USB");
    return project_head(next) == D_READY && h->h.crc == work_t.disk[next].h.crc && project_stream(next, 0) == 1;
}
static int enable_startup34(void);
static int save_startup(void) {
    if (store_t(0) || store_t(1))
        return 0;
    for (int i = 0; i < 2; i++) {
        const plat_file_t *f = stores_t + i;
        const uint8_t *p = plat_file_data(f);
        int size;
        int populated = 0;
        for (int id = i; id < PADS; id += 2)
            populated |= ramclip[id].len;
        if ((!p && populated) || (p && !flash_audio(f, p == plat_data(f->a + PLAT_FILE_HEAD) ? f->a : f->b, &size))) {
            changed_t[i] = 1;
            return 0;
        }
    }
    if (plat_store_save(OBJ_SETTINGS, &studio, sizeof studio) ||
        plat_store_load(OBJ_SETTINGS, raw_t, sizeof raw_t) != (int)sizeof studio)
        return 0;
    return cp_crc(0, raw_t, sizeof studio) == cp_crc(0, (const uint8_t *)&studio, sizeof studio) && enable_startup34();
}
static int load_startup(void) {
    if (clean34) return 0;
    Session *saved = (Session *)(void *)raw_t;
    int n = plat_store_load(OBJ_SETTINGS, raw_t, sizeof raw_t);
    if ((n != sizeof(Project) && n != SESSION11 && n != SESSION14 && n != sizeof(Session)) || saved->settings.magic != MAGIC_PAD ||
        !valid_project(&saved->settings) || (n>=(int)SESSION11 && !rack_ok(&saved->rack)) ||
        (n>=(int)SESSION14 && !bank_ok(&saved->bank,&saved->settings)) ||
        (n==sizeof(Session) && !mix_valid(&saved->mix)))
        return 0;
    punch32.depth=morph32.valid=0;
    if (n == sizeof(Session))
        studio = *saved;
    else {
        song = saved->settings;
        if (n>=(int)SESSION11) rack_t=saved->rack; else rack_init();
        if (n>=(int)SESSION14) bank12=saved->bank; else bank_init();
        inherit_mix();
    }
    pr.recovered = 0;
    restore_t(0);
    restore_t(1);
    return 1;
}
static int project_load(int current, const int status[2]) {
    if (!pr.slot)
        return load_startup() ? P_OPENED : P_ERROR;
    if (current < 0)
        return P_ERROR;
    int older = status[1-current] == D_SHORT || status[1-current] == D_FOREIGN;
    if (project_stream(current, 0) != 1) {
        // An explicitly chosen previous version must never silently open
        // another version. The first verification pass has not touched RAM.
        if (pr.previous) return P_ERROR;
        current = 1 - current;
        if (status[current] != D_READY || project_stream(current, 0) != 1)
            return P_ERROR;
        older = 1;
    }
    if (project_stream(current, 1) != 1) {
        // Media disappeared during the copy. Never expose a mixed PCM bank.
        if (!load_startup()) {
            restore_t(0);
            restore_t(1);
        }
        return P_REVERT;
    }
    punch32.depth=morph32.valid=0;
    song = work_t.disk[current].h.info.settings;
    if (work_t.disk[current].h.info.bank.tag) bank12=work_t.disk[current].h.info.bank;
    else bank_init();
    mix15=work_t.disk[current].h.info.mix;
    if (!mix15.tag) inherit_mix();
    if (work_t.disk[current].h.info.fx.tag)
        rack_t = work_t.disk[current].h.info.fx;
    else
        rack_init();
    for (int i = 0; i < LANES; i++)
        changed_t[i] = 1;
    return older || pr.previous ? P_OLDER : P_OPENED;
}
static int project_drive(void) {
    return G(PORT) && tk.connected && plat_drive_usb();
}
// Do not open all 64 files while turning SELECT. One directory scan for
// the occupancy indicators, then only two headers for the selected slot.
static void project_index(void) {
    pr.used = 0;
    DIR dir;
    if (!project_drive() || f_opendir(&dir, "/TAKT404") != FR_OK)
        return;
    FILINFO f;
    for (int i = 0; i < 256 && f_readdir(&dir, &f) == FR_OK && f.fname[0]; i++) {
        const char *n = f.fname;
        if ((f.fattrib & AM_DIR) || len_t(n) != 8 || n[0] != 'P' || n[1] < '0' || n[1] > '3' ||
            n[2] < '0' || n[2] > '9' || (n[3] != 'A' && n[3] != 'B') ||
            n[4] != '.' || n[5] != 'T' || n[6] != 'K' || n[7] != 'T')
            continue;
        int pos = 10 * (n[1] - '0') + n[2] - '0';
        if (pos >= 1 && pos <= USB_SLOTS)
            pr.used |= BIT_T(pos - 1);
    }
    f_closedir(&dir);
}
static void describe16(int i) {
    DiskInfo *a=&work_t.disk[i].h.info;
    cpy_t(pr.name,a->name,sizeof pr.name);
    pr.pads=0;
    for (int j=0;j<PADS;j++) pr.pads+=a->pads[j].len!=0;
    pr.valid=1;
    pr.active=i;
    pr.generation=work_t.disk[i].h.crc;
}
static void project_refresh(void) {
    pr.previous=pr.pair=0;
    if (pr.refresh == 2 || pr.connected != tk.connected)
        project_index();
    pr.refresh = pr.confirm = pr.naming = pr.valid = pr.pads = 0;
    pr.connected = tk.connected;
    tk.redraw = 1;
    cpy_t(pr.name, "PROJECT ", 9);
    slot_name(pr.name + 8);
    if (!pr.slot) {
        cpy_t(pr.name, clean34?"EMPTY":"STARTUP", sizeof pr.name);
        return;
    }
    if (!project_drive())
        return;
    int status[2];
    int i = project_probe(status);
    if (i < 0) {
        if (status[0] || status[1])
            pr.valid = -1;
        return;
    }
    pr.pair=status[1-i]==D_READY;
    describe16(i);
}
static void project_poll(void) {
    if (pr.refresh || tk.connected != pr.connected)
        project_refresh();
    if (pr.confirm && (int32_t)(plat_ms() - pr.until) >= 0) {
        pr.confirm = 0;
        tk.redraw = 1;
    }
}
static void project_port(int on) {
    // At the end stop, keep the edited name and the selected generation.
    if (G(PORT)==on && (!!pr.slot)==on) return;
    if (G(PORT) != on) {
        G(PORT) = on;
        port_t();
    }
    if (!on)
        pr.slot = 0;
    else if (!pr.slot)
        pr.slot = pr.last ? pr.last : 1;
    pr.refresh = 2;
}
static void project_turn(int role, int d) {
    pr.confirm = 0;
    if (pr.naming) {
        if (role == EN_PRESET || role == EN_ALGO)
            pr.cursor = clamp(pr.cursor + d, 0, 11);
        if (role == EN_SELECT) {
            int n = sizeof alphabet_t - 1, i = 0;
            while (i < n && alphabet_t[i] != pr.edit[pr.cursor])
                i++;
            pr.edit[pr.cursor] = alphabet_t[(i + n + d % n) % n];
        }
    } else if (role == EN_K1)
        project_port(d > 0);
    else if (role == EN_SELECT || role == EN_PRESET || role == EN_ALGO) {
        int next = clamp(pr.slot + d * (role == EN_SELECT ? 1 : 8), 0, USB_SLOTS);
        if (next==pr.slot) return;
        pr.slot=next;
        if (!pr.refresh)
            pr.refresh = 1;
    }
}
static void project_button(int b) {
    project_poll();
    if (pr.naming) {
        if (b == B_SEL || b == B_EDIT || b == B_SAVE) {
            int n = 12;
            while (n && pr.edit[n-1] == ' ')
                pr.edit[--n] = 0;
            if (n)
                cpy_t(pr.name, pr.edit, sizeof pr.name);
            pr.naming = 0;
        } else if (b == B_HOME)
            pr.naming = 0;
        return;
    }
    if (pr.confirm>=3 && b!=B_PLAY && b!=B_SEQ && b!=B_FX) {
        pr.confirm=0;
        return;
    }
    if (b == B_HOME) {
        pr.open = 0;
        return;
    }
    if (b==B_PLAY || b==B_SEQ || b==B_FX) {
        export24(b==B_SEQ,b==B_FX);
        return;
    }
    if (pr.slot && !project_drive()) {
        if (!G(PORT) && (b == B_SEL || b == B_SAVE))
            project_port(1);
        else
            app_say("Connect USB", "");
        return;
    }
    if ((b==B_OCTDN || b==B_OCTUP) && pr.slot) {
        pr.confirm=0;
        if (!pr.pair) { app_say("No older copy",""); return; }
        int previous=b==B_OCTDN;
        if (pr.previous!=previous) {
            pr.previous=previous;
            describe16(1-pr.active);
        }
        return;
    }
    if (pr.previous && (b==B_SAVE || b==B_EDIT)) {
        pr.confirm=0;
        app_say("Read only","OCT+ latest");
        return;
    }
    if (b == B_EDIT && pr.slot) {
        pr.confirm = pr.cursor = 0;
        pr.naming = 1;
        cpy_t(pr.edit, pr.name, sizeof pr.edit);
        for (int i = len_t(pr.edit); i < 12; i++)
            pr.edit[i] = ' ';
        pr.edit[12] = 0;
        return;
    }
    if (b != B_SAVE && b != B_SEL) {
        pr.confirm = 0;
        return;
    }
    int writing = b == B_SAVE, status[2] = {0}, current = -1;
    if (pr.slot) {
        current = project_probe(status);
        if (status[0] == D_ERROR || status[1] == D_ERROR) {
            pr.confirm = 0;
            pr.result = P_ERROR;
            pr.refresh=2;
            app_say("USB read error", "");
            return;
        }
        if (pr.previous) {
            if (current<0 || status[1-current]!=D_READY) {
                project_refresh();
                app_say("Check slot","");
                return;
            }
            current=1-current;
        }
        if ((current >= 0) != (pr.valid == 1) ||
            (current >= 0 && work_t.disk[current].h.crc != pr.generation)) {
            project_refresh();
            app_say("Check slot", "");
            return;
        }
        if (!writing && current < 0) {
            pr.result = P_ERROR;
            app_say(pr.valid ? "Bad project" : "Empty slot", "");
            return;
        }
    }
    if (!writing && !pr.slot && clean34) {app_say("Empty startup","");return;}
    int ask = writing ? (pr.slot && (status[0] || status[1]) ? 1 : 0) : (tk.dirty ? 2 : 0);
    if (ask && pr.confirm != ask) {
        pr.confirm = ask;
        pr.until = plat_ms() + 3500;
        return;
    }
    pr.confirm = 0;
    activity_t(writing ? pr.slot ? "Writing USB" : "Saving" : "Loading");
    busy_t = 1;
    silence_t();
    int port = G(PORT);
    if (writing) {
        if (pr.slot && !project_write(current, status))
            pr.result = P_ERROR;
        else if (pr.slot && clean34) pr.result=P_WRITTEN;
        else if (!save_startup())
            pr.result = pr.slot ? P_USB_ONLY : P_ERROR;
        else
            pr.result = pr.slot ? P_WRITTEN : P_LOCAL;
    } else {
        pr.result = project_load(current, status);
        if (pr.result != P_ERROR) {
            G(PORT) = port;
            second19.valid=0;
            restore_groups();
            reset12();
            tk.bar = tk.step = tk.playingBar = tk.cursor = tk.fxOff = 0;
            tk.target = PICK(G(USER));
            plat_usb_audio_full(G(FULL));
            plat_usb_play_gain(G(MON) * 1350u / 100u);
            page_t(MAIN);
            peaks_t();
        }
    }
    busy_t = 0;
    if (pr.result == P_ERROR) {
        pr.refresh = 2;
        app_say(writing ? "Save failed" : "Load failed", "");
        return;
    }
    pr.open = 0;
    if (pr.slot && pr.result != P_REVERT)
        pr.last = pr.slot;
    tk.dirty = pr.result == P_REVERT || pr.result == P_USB_ONLY;
    app_say(pr.result == P_LOCAL ? "Startup saved" : pr.result == P_WRITTEN ? "USB saved" :
            pr.result == P_USB_ONLY ? "USB OK / Flash fail" : pr.result == P_REVERT ? "Read error / reset" :
            pr.result == P_OLDER ? "Backup loaded" : !pr.slot && pr.recovered ? "Check startup" : "Loaded", "");
}
