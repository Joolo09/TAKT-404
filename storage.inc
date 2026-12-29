/* SPDX-License-Identifier: MPL-2.0 */
static void peaks_t(void) {
    const Clip *c = clip_at(song.slot);
    int top = 1;
    for (int x = 0; x < 208; x++) {
        int m = 0;
        for (int i = c->len * x / 208; i < c->len * (x + 1) / 208; i++) {
            int a = c->data[i];
            if (a < 0)
                a = -a;
            if (a > m)
                m = a;
        }
        m = (m + 127) / 129;
        tk.peaks[x] = (uint8_t)m;
        if (m > top)
            top = m;
    }
    for (int x = 0; x < 208; x++)
        tk.peaks[x] = (tk.peaks[x] * 38 + top / 2) / top;
}
static void choose_t(int s) {
    uint32_t irq = plat_lock();
    song.slot = (uint8_t)s;
    busy_t = 0;
    plat_unlock(irq);
    if (tk.page==TRIM || (tk.page==MAIN && !IS_PADS)) peaks_t();
    tk.redraw = 1;
}
#include "browser.inc"
static unsigned le16_t(const uint8_t *b) {
    return b[0] + 256u * b[1];
}
static uint32_t le32_t(const uint8_t *b) {
    return le16_t(b) | (le16_t(b + 2) << 16);
}
static int read_t(FIL *f, void *b, unsigned n) {
    UINT got = 0;
    return f_read(f, b, n, &got) == FR_OK && got == n;
}
static uint8_t raw_t[4096] PLAT_POOL __attribute__((aligned(4)));
#include "persist.inc"
/* RIFF chunks are word padded. Do not change the slot until the format, bounds
 * and minimum slice size are known. Group 1..8 input frames per output. */
typedef struct {
    unsigned frames, hz, ch, bytes, format, group, remain, skip, wp;
} ReaderT;
static const char *wav_open_t(FIL *f, ReaderT *r) {
    uint8_t b[40];
    if (!read_t(f, b, 12) || le32_t(b) != 0x46464952u || le32_t(b + 8) != 0x45564157u)
        return "Bad RIFF";
    uint32_t end = le32_t(b + 4);
    if (end < 4 || end > f_size(f) - 8)
        return "Truncated";
    end += 8;
    unsigned ch = 0, hz = 0, bytes = 0, start = 0, size = 0, format = 0;
    for (uint32_t p = 12, j = 0; p <= end - 8 && j < 128; j++) {
        if (f_lseek(f, p) != FR_OK || !read_t(f, b, 8))
            return "Read error";
        uint32_t n = le32_t(b + 4), tag = le32_t(b);
        p += 8;
        if (n > end - p)
            return "Broken chunk";
        if (tag == 0x20746d66u) {
            if (n < 16 || !read_t(f, b, 16))
                return "Short WAV header";
            format = le16_t(b);
            if (format == 0xfffe) {
                if (n < 40 || !read_t(f, b + 16, 24) || le16_t(b + 16) < 22 ||
                    le32_t(b + 28) != 0x00100000u || le32_t(b + 32) != 0xaa000080u ||
                    le32_t(b + 36) != 0x719b3800u)
                    return "Bad WAVE format";
                format = le32_t(b + 24);
            }
            ch = le16_t(b + 2);
            hz = le32_t(b + 4);
            unsigned bits = le16_t(b + 14);
            if (((format != 1 || (bits != 8 && bits != 16 && bits != 24 && bits != 32)) &&
                 (format != 3 || bits != 32)) ||
                ch < 1 || ch > 2 || hz < 8000 || hz > 96000)
                return "WAV format";
            bytes = ch * (bits / 8);
            if (le16_t(b + 12) != bytes)
                return "Bad align";
        } else if (tag == 0x61746164u) {
            start = p;
            size = n;
        }
        if (bytes && size)
            break;
        if (n == end - p)
            break;
        p += n + (n & 1);
    }
    if (!bytes || !size || size % bytes || size / bytes < 256)
        return "Invalid WAV";

    if (f_lseek(f, start) != FR_OK)
        return "Seek failed";
    *r = (ReaderT){.frames = size / bytes, .hz = hz, .ch = ch, .bytes = bytes, .format = format, .group = 1};
    return 0;
}
// FatFs has exactly one decoder at a time. Preserve filter history across sectors
// and cache spans. Eight output samples of group delay are trimmed and flushed.
static int16_t fir_hist[256] PLAT_SPARE;
static int select_pcm(FIL *f, ReaderT *r, unsigned start, unsigned length, unsigned group) {
    if (start >= r->frames || length > r->frames - start || group < 1 || group > 8 || length < group)
        return 0;
    if (start && f_lseek(f, f_tell(f) + start * r->bytes) != FR_OK)
        return 0;
    r->frames = r->remain = length / group;
    r->hz = (r->hz + group / 2) / group;
    r->group = group;
    r->skip = group > 1 ? 8 : 0;
    r->wp = 0;
    if (r->skip)
        for (unsigned j = 0; j < 256; j++)
            fir_hist[j] = 0;
    return 1;
}
static inline int unpack_pcm(const uint8_t *v, unsigned stride, unsigned format) {
    if (format == 3) {
        union {
            uint32_t u;
            float f;
        } x;
        x.u = le32_t(v);
        return (x.u & 0x7f800000u) == 0x7f800000u ? 0 : (int)(32767.f * bound_t(x.f));
    }
    return stride == 1 ? ((int)v[0] - 128) * 256 : (int16_t)le16_t(v + stride - 2);
}
static int read_pcm_t(FIL *f, ReaderT *r, int16_t *dst, unsigned room) {
    unsigned group = r->group, block = group * r->bytes, stride = r->bytes / r->ch;
    unsigned take = sizeof raw_t / block - r->skip;
    if (take > room)
        take = room;
    if (take > r->frames)
        take = r->frames;
    unsigned count = take + r->skip, real = count > r->remain ? r->remain : count;
    if (!f) {
        // Already decoded mono PCM. Use exactly the same decimator as a USB read.
        unsigned at=(ear.limit/group-r->remain)*group;
        for (unsigned i=0;i<real*group;i++) {
            unsigned x=(uint16_t)cue_sample(at+i);
            raw_t[2*i]=x;
            raw_t[2*i+1]=x>>8;
        }
    } else if (real && !read_t(f, raw_t, real * block))
        return -1;
    // PCM16 mono in native little-endian order needs no per-frame unpack.
    // Keep the aligned FatFs buffer for USB, including unaligned clip tails.
    if (group==1 && r->ch==1 && stride==2 && r->format==1) {
        __builtin_memcpy(dst,raw_t,2*real);
        r->remain-=real;
        r->frames-=real;
        return real;
    }
    const uint8_t *q = raw_t;
    unsigned out = 0;
    for (unsigned k = 0; k < count; k++) {
        int x = 0;
        for (unsigned j = 0; j < group; j++) {
            if (k < real) {
                x = unpack_pcm(q, stride, r->format);
                if (r->ch == 2)
                    x = (x + unpack_pcm(q + stride, stride, r->format)) / 2;
                q += r->bytes;
            }
            if (group > 1)
                fir_hist[r->wp++ & 255] = (int16_t)x;
        }
        if (r->skip) {
            r->skip--;
            continue;
        }
        if (group > 1) {
            const int16_t *coef = fir_down[group - 2];
            int sum = 0;
            for (unsigned j = 0; j <= 16 * group; j++)
                sum += fir_hist[(r->wp - 1 - j) & 255] * coef[j];
            x = clamp((sum + 8192) >> 14, -32768, 32767);
        }
        dst[out++] = (int16_t)x;
    }
    r->remain -= real;
    r->frames -= out;
    return (int)out;
}
static struct {
    FIL file;
    ReaderT r;
    int opened, armed, failed, force;
    uint32_t due,started;
    int launched, full28;
    unsigned span, written, first;
} cue;
// Peak envelope of the actual cue cache, including across lane boundaries.
// TRIM/KEYS and the file browser are mutually exclusive.
#define wave18 tk.peaks
static int cached24;
static void stop_cue(void) {
    cached24=cue.full28=0;
    if (tk.page==FILES) __builtin_memset(wave18,0,160);
    unsigned irq = plat_lock();
    ear.playing=ear.loop28=0;
    plat_unlock(irq);
    if (cue.opened)
        f_close(&cue.file);
    cue.opened = cue.armed = cue.failed = cue.force = 0;
}
static void arm_cue(void) {
    stop_cue();
    int loop=region.active && region.loop28;
    if (tk.page == FILES && tk.connected && G(PORT) && (!song.quiet || loop) && !tk.ram28.open) {
        cue.force=loop;
        cue.armed = 1;
        cue.due = plat_ms() + (region.active ? 160 : 56);
    }
}
// REC on the current selection can rewind the decoded PCM. stop_cue()
// invalidates both the complete cache and any published prefix on navigation,
// a region/drive change, or before reusing its RAM. No extra sample storage.
enum { REPLAY28=2 };
static void repeat_cue28(void) {
    cue.force=1;
    if (cue.armed==REPLAY28 || (cue.opened && !cue.launched)) return;
    if (cue.full28 || (cue.opened && cue.launched)) {
        unsigned irq=plat_lock();
        int sounding=ear.playing;
        ear.playing=ear.loop28=0;
        plat_unlock(irq);
        // Let the existing output tail decay before restarting a loud hit.
        cue.due=plat_ms()+(sounding?7:0);
        cue.armed=REPLAY28;
    } else {
        // Retry after a read error with a fresh file and waveform.
        stop_cue();
        cue.armed=cue.force=1;
        cue.due=plat_ms();
    }
}
static void cue_fail(void) {
    stop_cue();
    cue.failed = tk.redraw = 1;
}
static unsigned cache_space(int exclude) {
    unsigned cap = PREBUF;
    ear.spans = 1;
    ear.buf[0] = audition;
    ear.end[0] = cap;
    for (int l = 0; l < LANES; l++) {
        if (l == exclude)
            continue;
        int16_t *dst = lane28(l);
        for (int p = l; p < PADS; p += 4) {
            const Clip *c = ramclip + p;
            if (c->len && c->data + c->len > dst)
                dst = (int16_t *)c->data + c->len;
        }
        unsigned room = end28(l) - dst;
        if (!room)
            continue;
        cap += room;
        ear.buf[ear.spans] = dst;
        ear.end[ear.spans++] = cap;
    }
    return cap;
}
static unsigned groups_t(unsigned hz) {
    unsigned g = hz / 4000;
    return g > 8 ? 8 : g;
}
static unsigned region_max(void) {
    unsigned max = room_t(TARGET_T) * groups_t(region.hz);
    return max > region.total ? region.total : max;
}
static void region_fit(void) {
    if (!region.active)
        return;
    unsigned n = region_max();
    region.short28=0;
    if (room_t(TARGET_T) < 256) {
        stop_cue();
        app_say("Track full", "LFO for RAM");
        return;
    }
    if (region.length > n)
        region.length = n;
    if (region.length < 256)
        region.length = 256;
    if (region.length>region.hz*2) {
        region.short28=1;
        region.loop28=0;
    }
    if (region.first > region.total - region.length)
        region.first = region.total - region.length;
    arm_cue();
}
static int16_t *pad_tail(int id);
// Make one excluded lane the first span. Its native PCM can then be
// published directly or filtered in place, even when the cache wraps.
static void prepend27(int16_t *tail, unsigned frames) {
    for (int j=ear.spans;j>0;j--) {
        ear.buf[j]=ear.buf[j-1];
        ear.end[j]=ear.end[j-1]+frames;
    }
    ear.buf[0]=tail;
    ear.end[0]=frames;
    ear.spans++;
}
static void cue_poll(void) {
    if (lab27.open || tk.ram28.open) return;
    if (tk.page != FILES || !tk.connected || !G(PORT) || (song.quiet && !cue.force) || tk.loading ||
        tk.bouncing) {
        if (cue.armed || cue.opened || ear.playing)
            stop_cue();
        return;
    }
    if (cue.armed) {
        if (!tk.count || seeking_t() || (int32_t)(plat_ms() - cue.due) < 0)
            return;
        if (cue.armed==REPLAY28) {
            cue.armed=0;
            unsigned irq=plat_lock();
            ear.read=ear.phase=0;
            ear.loop28=region.active && region.loop28 && cue.full28;
            ear.playing=1;
            plat_unlock(irq);
            tk.redraw=1;
            return;
        }
        cue.armed = 0;
        if (br.isdir[tk.file])
            return;
        if (f_open(&cue.file, row_t(tk.file), FA_READ) != FR_OK) {
            cue_fail();
            return;
        }
        cue.opened = 1;
        ReaderT *r = &cue.r;
        if (wav_open_t(&cue.file, r)) {
            cue_fail();
            return;
        }
        unsigned start = region.active ? region.first : 0;
        unsigned length = region.active ? region.length : r->frames;
        // Keep native PCM outside the destination lane for an immediate import.
        int reuse=region.active && !ramclip[TARGET_T].len && r->hz<=48000 &&
            r->frames==region.total && r->hz==region.hz && length<=2*r->hz;
        unsigned space=reuse?cache_space(LANE(TARGET_T)):0;
        if (space<length) {
            // If packed, the empty pad starts exactly at its lane tail.
            // Read native PCM there first. Downsampling in place is safe:
            // each source chunk is copied into raw_t before writing output.
            int id=TARGET_T;
            int16_t *tail=pad_tail(id);
            unsigned free24=end28(LANE(id))-tail;
            if (reuse && free24 && free24==(unsigned)room_t(id) && space+free24>=length) {
                prepend27(tail,free24);
                space+=free24;
            } else { reuse=0;space=cache_space(-1); }
        }
        cached24=reuse?TARGET_T+1:0;
        if (length > 2 * r->hz)
            length = 2 * r->hz;
        unsigned group = (r->hz + 47999) / 48000;
        // Prefer original rate. Reduce only for high-rate sources or a nearly full bank.
        while (length / group > space && r->hz / (group + 1) >= 16000 && group < 8)
            group++;
        if (length > space * group)
            length = space * group;
        if (region.active) {
            region.short28=length!=region.length;
            if (region.short28) region.loop28=0;
        }
        if (!select_pcm(&cue.file, r, start, length, group)) {
            cue_fail();
            return;
        }
        ear.ready = ear.read = ear.phase = 0;
        cue.first=0;
        cue.launched=0;
        ear.limit = r->frames;
        ear.hz = r->hz;
        cue.written = cue.span = 0;
        tk.redraw = 1;
    }
    if (!cue.opened)
        return;
    // Poll controls between 4 KiB reads, including in the passes between screen frames.
    {
        unsigned off = cue.span ? ear.end[cue.span - 1] : 0;
        int n = read_pcm_t(&cue.file, &cue.r, ear.buf[cue.span] + (cue.written - off),
                           ear.end[cue.span] - cue.written);
        if (n <= 0) {
            cue_fail();
            return;
        }
        if (region.active && ear.limit) {
            const int16_t *src=ear.buf[cue.span]+(cue.written-off);
            unsigned bin=cue.written*160u/ear.limit;
            unsigned phase=cue.written*160u-bin*ear.limit;
            for (int j=0;j<n && bin<160;j++) {
                int x=src[j], mag=(x<0?-x:x)>>7;
                if (mag>wave18[bin]) wave18[bin]=mag>255?255:mag;
                phase+=160;
                while (phase>=ear.limit) { phase-=ear.limit; bin++; }
            }
        }
        cue.written += n;
        // A short prefix is sufficient for fast media. Keep 17 percent
        // reserve plus 45 ms. Relax to 12.5 percent once half is cached.
        unsigned remaining=cue.r.frames;
        int launch=!remaining;
        if (!cue.first) {
            // Timestamp the first completed chunk. Weight this initial
            // burst at 1/4 since the first sector can come from the FAT cache.
            cue.first=cue.written;
            cue.started=plat_ms();
        } else if (!cue.launched && remaining && cue.written>=ear.hz/12) {
            float ms=(float)(plat_ms()-cue.started);
            float need=ms*remaining/(cue.written-.75f*cue.first);
            float margin=cue.written>=ear.limit/2 ? 875.f : 830.f;
            launch=need+45.f<margin*ear.limit/ear.hz;
        }
        unsigned irq=plat_lock();
        ear.ready=cue.written;
        int loop=region.active && region.loop28;
        if (loop && !remaining) {
            ear.read=ear.phase=0;
            ear.loop28=1;
            ear.playing=cue.launched=tk.redraw=1;
        } else if (launch && !ear.playing && !loop) {
            ear.playing=cue.launched=tk.redraw=1;
        }
        plat_unlock(irq);
        if (!remaining) {
            f_close(&cue.file);
            cue.full28=1;
            cue.opened=0;
            tk.redraw=1;
            return;
        }
        if (cue.written == ear.end[cue.span])
            cue.span++;
    }
}
// Four clips in one lane share its arena. Compact in address order
// only while the renderer is suspended. Never shrink another pad on import.
static int16_t *prepare_t(int id) {
    int lane = LANE(id), used = 0;
    unsigned done = BIT_T(id);
    for (;;) {
        int next = -1;
        for (int p = lane; p < PADS; p += 4)
            if (!(done & BIT_T(p)) && ramclip[p].len && (next < 0 || ramclip[p].data < ramclip[next].data))
                next = p;
        if (next < 0)
            break;
        done |= BIT_T(next);
        Clip *c = ramclip + next;
        int16_t *dst = lane28(lane) + used;
        if (dst != c->data)
            for (int j = 0; j < c->len; j++)
                dst[j] = c->data[j];
        c->data = dst;
        used += c->len;
    }
    ramclip[id].len = 0;
    return lane28(lane) + used;
}
// Only used with cue stopped and the mixer suspended. Reuse free preview
// spans outside the lane being compacted. No flash writes on import or cancel.
static Clip previous_t;
static void copy_previous(int16_t *dest) {
    unsigned used = 0;
    for (unsigned b = 0; used < (unsigned)previous_t.len && b < ear.spans; b++) {
        unsigned n = ear.end[b] - used;
        if (n > (unsigned)previous_t.len - used)
            n = previous_t.len - used;
        for (unsigned j = 0; j < n; j++) {
            if (dest)
                dest[used + j] = ear.buf[b][j];
            else
                ear.buf[b][j] = previous_t.data[used + j];
        }
        used += n;
    }
}
static int allow_replace(int id, int button, int confirmed) {
    if (locked15(id)) { app_say("Pad protected",padname[id]); return 0; }
    previous_t = ramclip[id];
    if (!previous_t.len)
        return 1;
    if ((unsigned)previous_t.len > cache_space(LANE(id))) {
        app_say("Clear pad in EDIT", padname[id]);
        return 0;
    }
    if (!confirmed) {
        tk.replace = button + 1;
        app_say(button == B_SEL ? "SEL again: replace" : "REC again: replace", padname[id]);
        tk.notice = plat_ms() + 2500;
        return 0;
    }
    return 1;
}
static void rollback_t(int id) {
    int16_t *dst = prepare_t(id);
    copy_previous(dst);
    ramclip[id] = previous_t;
    ramclip[id].data = dst;
}
static void commit_pad(int id) {
    song.start[id] = 0;
    song.end[id] = 100;
    song.pick[LANE(id)] = id / 4;
    G(USER) = LANE(id);
    changed_t[LANE(id)] = 1;
    tk.page = MAIN;
    choose_t(LANE(id));
    tk.focus = tk.notice = 0;
    tk.dirty = tk.redraw = 1;
}
static int16_t *pad_tail(int id) {
    int l=LANE(id);
    int16_t *dst=lane28(l);
    for (int i=l;i<PADS;i+=LANES) {
        const Clip *c=ramclip+i;
        if (c->len && c->data+c->len>dst) dst=(int16_t *)c->data+c->len;
    }
    return dst;
}
static const char *decode_t(FIL *f, int slot, ReaderT r, int live) {
    unsigned room = room_t(slot);
    unsigned start = f && region.active ? region.first : 0;
    unsigned length = region.active ? region.length : r.frames;
    if (room < 256)
        return "Track full";
    unsigned group = 1 + (length - 1) / room;
    if (group > groups_t(r.hz))
        return "Track full";
    if (!select_pcm(f, &r, start, length, group))
        return "Seek error";
    // Never compact a lane in use by the audio callback. Only write
    // unpublished storage beyond the last clip, as in CHOP.
    int16_t *dest=live?pad_tail(slot):prepare_t(slot);
    if (live && (unsigned)(end28(LANE(slot))-dest)<room)
        return "Stop to compact";
    unsigned written = 0;
    while (r.frames) {
#ifdef PLAT_HOST
        if (written && (previous_t.len || live) && getenv("TAKT_TEST_READ_ERROR"))
            return "Drive error";
#endif
        int n = read_pcm_t(f, &r, dest + written, room - written);
        if (n <= 0)
            return "Drive error";
        written += n;
    }
    // A very small gap can force a 257-frame file into 128 decimated
    // samples. Persisted clips must have at least 256 frames.
    while (written < 256)
        dest[written++] = 0;
    Clip *c = ramclip + slot;
    c->data = dest;
    c->hz = r.hz;
    display_name(c->name, 48, leaf_t(row_t(tk.file)));
    for (int i = 0; c->name[i]; i++) {
        if (c->name[i] == '.' && c->name[i + 1] && c->name[i + 2] && c->name[i + 3] && !c->name[i + 4]) {
            c->name[i] = 0;
            break;
        }
        if (c->name[i] == '_')
            c->name[i] = ' ';
    }
    unsigned irq=plat_lock();
    song.start[slot]=0;
    song.end[slot]=100;
    c->len=written;
    plat_unlock(irq);
    return 0;
}
static void load_t(int manual, int confirmed) {
    if (seeking_t()) {
        app_say("Scanning", "");
        return;
    }
    if (!manual && region.active && cached24==TARGET_T+1 && !tk.play && !tk.arp &&
        !ramclip[TARGET_T].len && !locked15(TARGET_T) && ear.limit==region.length &&
        tk.connected && plat_drive_usb() && !cue.failed && !cue.armed) {
        int id=TARGET_T;
        activity_t("Loading WAV");
        busy_t=1;
        silence_t();
        while (cue.opened && tk.connected && plat_drive_usb()) cue_poll();
        int ok=cached24 && !cue.failed && cue.written==ear.limit && plat_drive_usb();
        stop_cue();
        ReaderT pcm={.frames=ear.limit,.hz=ear.hz,.ch=1,.bytes=2,.format=1,.group=1};
        const char *why=ok?decode_t(0,id,pcm,0):"Drive error";
        if (why) { busy_t=0; app_say(why,""); return; }
        region.active=0;
        commit_pad(id);
        return;
    }
    stop_cue();
    if (!tk.count) {
        if (tk.connected && !br.active)
            scan_t();
        else if (tk.connected)
            app_say("Scanning", "");
        else
            app_say("No drive", "");
        return;
    }
    if (!plat_drive_usb()) {
        app_say("Drive removed", "");
        return;
    }
    // Loading and trimming are file-only. No directory traversal from here.
    if (br.isdir[tk.file]) {
        app_say("SEL opens folder","");
        return;
    }
    FIL f;
    int s = TARGET_T;
    if (f_open(&f, row_t(tk.file), FA_READ) != FR_OK) {
        app_say("Open failed", "");
        return;
    }
    ReaderT r;
    const char *why = wav_open_t(&f, &r);
    if (why || room_t(s) < 256) {
        f_close(&f);
        app_say(why ? why : "Track full", "");
        return;
    }
    if (!region.active && (manual || r.frames > (unsigned)room_t(s) * groups_t(r.hz))) {
        f_close(&f);
        region=(__typeof__(region)){.active=1};
        region.hz = r.hz;
        region.total = r.frames;
        region.length = region_max();
        region.short28=region.length>2*region.hz;
        tk.focus = 0;
        tk.redraw = 1;
        arm_cue();
        return;
    }
    if (region.active && (r.frames != region.total || r.hz != region.hz)) {
        f_close(&f);
        region.active = 0;
        app_say("File changed", "");
        return;
    }
    if (tk.play && ramclip[s].len) {
        f_close(&f);
        app_say("Stop to replace",padname[s]);
        return;
    }
    if (!allow_replace(s, B_SEL, confirmed)) {
        f_close(&f);
        return;
    }
    activity_t("Loading WAV");
    int live=tk.play && !ramclip[s].len;
    if (!live) {
        busy_t=1;
        silence_t();
        transport12(0,0,0);
        tk.arp=0;
        copy_previous(0);
    }
    const char *err=decode_t(&f,s,r,live);
    f_close(&f);
    if (err) {
        if (!live) rollback_t(s);
        busy_t = 0;
        peaks_t();
        app_say(err, "");
        return;
    }
    region.active = 0;
    commit_pad(s);
}
static void capture_start_t(int confirmed) {
    if (room_t(TARGET_T) < 256) {
        app_say("Track full", "");
        return;
    }
    stop_cue();
    if (!allow_replace(TARGET_T, B_REC, confirmed))
        return;
    busy_t = 1;
    silence_t();
    copy_previous(0);
    tk.capSlot = TARGET_T;
    rec_room = room_t(tk.capSlot);
    rec_dest = prepare_t(tk.capSlot);
    tk.loading = 1;
    recorded = 0;
    tk.notice = 0;
    transport12(0,0,0);
    tk.arp=0;
    plat_usb_audio_route(1);
    capture = 1;
    tk.redraw = 1;
}
static void capture_end_t(int cancel) {
    capture = 0;
    plat_usb_audio_route(0);
    int s = tk.capSlot;
    tk.loading = 0;
    if (cancel || recorded < 256) {
        rollback_t(s);
        busy_t = 0;
        app_say(cancel ? "Cancelled" : "Too short", "");
        return;
    }
    Clip *c = ramclip + s;
    c->len = recorded;
    c->hz = 22050;
    c->data = rec_dest;
    cpy_t(c->name, "Take A", 48);
    c->name[5] = (char)(65 + LANE(s));
    commit_pad(s);
}

// Resample the limited internal stereo bus into an unused pad. Only the free tail
// is written, so existing sample pointers remain valid while the beat runs.
static void finish_bounce(void) {
    if (!tk.bouncing)
        return;
    bounce_t = 0;
    tk.bouncing = 0;
    if (bounce_n < 256) {
        app_say("Too short", "");
        return;
    }
    Clip *c = ramclip + bounce_id;
    c->data = rec_dest;
    c->hz = 22050;
    cpy_t(c->name, "Resample 00", 48);
    cpy_t(c->name + 9, padname[bounce_id], 3);
    unsigned irq = plat_lock();
    c->len = bounce_n;
    plat_unlock(irq);
    changed_t[LANE(bounce_id)] = tk.dirty = 1;
    peaks_t();
    app_say("Resampled", padname[bounce_id]);
}
static void start_bounce_to(int id) {
    int l = LANE(id);
    if (locked15(id)) { app_say("Pad protected",padname[id]); return; }
    if (ramclip[id].len) {
        app_say("Pick empty pad", "");
        return;
    }
    int16_t *dst = lane28(l);
    for (int i = l; i < PADS; i += 4)
        if (ramclip[i].len && ramclip[i].data + ramclip[i].len > dst)
            dst = (int16_t *)ramclip[i].data + ramclip[i].len;
    bounce_max = (int)(end28(l) - dst);
    if (bounce_max < 256) {
        app_say("Track full", "");
        return;
    }
    rec_dest = dst;
    bounce_n = 0;
    bounce_id = id;
    tk.bouncing = bounce_t = 1;
    tk.redraw = 1;
}
